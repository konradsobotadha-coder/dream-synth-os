#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Boot the integrated bank in the strict simulator; no USB or device backup."""
import json
import math
import struct
import subprocess
import sys
import wave
from pathlib import Path

fw, physical, folder = (Path(x).resolve() for x in sys.argv[1:4])
scratch = physical.parent / "dream-runtime"
scratch.mkdir(exist_ok=True)
sys.path.insert(0, str(Path("tools/compumulator").resolve()))
import pcm

modules = [str(p.resolve()) for p in sorted(Path("build/modules/pedal-effects").glob("bowed-*.llfx"))
           if p.stem in {"bowed-pad","bowed-harmonic","bowed-freeze","bowed-chorus","bowed-delay","bowed-reverb"}]
assert len(modules)==6

def expect(frame, index, **checks):
    return {"frame":frame,"expect":{"llp_active":index,"fx_live.enabled":31,"llp_missing":0,**checks}}

def transition(frame):
    return {"start":frame,"end":frame+6000,"allow":["masked","amp"]}

def chord(frame):
    return [{"frame":frame,"button":key,"action":"hold","duration":20000} for key in ("up","down")]

def input_wave(path, frames, stop):
    with wave.open(str(path),"wb") as w:
        w.setparams((1,2,48000,0,"NONE","not compressed"))
        w.writeframes(b"".join(struct.pack("<h",round(
            max(0,min(1,n/1000,(stop-n)/1000))*
            (3600*math.sin(2*math.pi*24*n/48000)+2100*math.sin(2*math.pi*200*n/48000))))
            for n in range(frames)))

def rms(samples,a,b):
    return math.sqrt(sum(x*x for x in samples[2*a:2*b])/(2*(b-a)))

def run(name,frames,stop,events,transitions,executions):
    source=scratch/(name+".wav")
    input_wave(source,frames,stop)
    # Initial executable ranges only contain the boot preset's Pad engine.
    # Harmonic is in the resident library and must be sampled after a recall.
    boot_modules=[p for p in modules if not p.endswith("bowed-harmonic.llfx")]
    alternates=[p for p in modules if p.endswith("bowed-harmonic.llfx")]
    script={"dma":32,"modules":boot_modules,"library_modules":alternates,
            "events":events,"transitions":transitions,
            "allow_dma_gap_frames":500,"require_execution":executions}
    scenario=scratch/(name+".json")
    scenario.write_text(json.dumps(script))
    dest=scratch/name
    try:
        proc=subprocess.run(["sh","tools/compumulator.sh","run","--mode","strict",
            "--firmware",str(fw),"--flash-in",str(physical),"--scenario",str(scenario),
            "--input",str(source),"--out",str(dest)],timeout=420,
            stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
        status=proc.returncode
        if status: print(proc.stdout[-4000:],flush=True)
    except subprocess.TimeoutExpired:
        status=124
    rep=json.loads((dest/"report.json").read_text()) if (dest/"report.json").is_file() else {}
    checks=[{"frame":e["frame"],"expected":e["event"]["check"],
             "actual":{k:e["state"].get(k) for k in e["event"]["check"]}}
            for e in rep.get("events",[]) if "check" in e["event"]]
    result={"name":name,"exit":status,"passed":status==0 and rep.get("mode")=="strict"
            and not rep.get("failure") and not rep.get("diagnostics")
            and rep.get("minimum_slack_us",0)>0 and rep.get("peak_pcm24",0)>1000
            and rep.get("last_dma_frames")==32 and rep.get("late_blocks")==0
            and rep.get("overwritten_blocks")==0 and len(checks)==sum("expect" in e for e in events),
            "checks":checks,"diagnostics":rep.get("diagnostics"),"failure":rep.get("failure"),
            "minimumSlackUs":rep.get("minimum_slack_us"),"cpu0IrqPercent":rep.get("cpu0_irq_percent"),
            "lateBlocks":rep.get("late_blocks"),"overwrittenBlocks":rep.get("overwritten_blocks")}
    return result, dest

# A real boot from an in-memory-provisioned synthetic physical NOR, not the
# simulator's initial fixture-settings convenience path.
events=[expect(2000,0)]
transitions=[]
for index in range(1,9):
    t=4000+(index-1)*10000
    events.extend([{"frame":t,"preset":index},expect(t+8000,index)])
    transitions.append(transition(t))
switch,_=run("bank-switch",88000,88000,events,transitions,[Path(p).name for p in modules])
print(json.dumps(switch),flush=True)

# Choose the dry swell preset on the default GRAPH/CHAIN page, then use
# the real two-foot GPIO gestures. The page must remain unchanged.
# Its external FX are bypassed, so sustain cannot be credited to a long reverb.
hold_key="slot1.param_byte0"
events=[{"frame":1000,"preset":4},expect(12000,4,**{hold_key:0,"page":8}),
        *chord(48000),expect(72000,4,**{hold_key:1,"page":8}),
        *chord(108000),expect(132000,4,**{hold_key:0,"page":8})]
freeze,dest=run("freeze-active",176000,80000,events,[transition(1000)],["bowed-pad.llfx","bowed-freeze.llfx"])
if (dest/"output.wav").is_file():
    samples=pcm.read(dest/"output.wav")
    if len(samples)>=352000:
        sustained=rms(samples,96000,105000)
        released=rms(samples,166000,175000)
        freeze["sustainedRmsPCM24"]=sustained
        freeze["releasedRmsPCM24"]=released
        freeze["passed"]=freeze["passed"] and sustained>1000 and released<sustained*0.1
    else:
        freeze["passed"]=False
else:
    freeze["passed"]=False
print(json.dumps(freeze),flush=True)
(folder/"runtime-report.json").write_text(json.dumps([switch,freeze],indent=2)+"\n")
sys.exit(0 if switch["passed"] and freeze["passed"] else 1)
