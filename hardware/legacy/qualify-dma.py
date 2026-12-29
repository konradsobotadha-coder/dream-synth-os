#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Strict COMPUMULATOR screening, no hardware or real user data."""
import json
import math
import struct
import subprocess
import sys
import wave
from pathlib import Path

fw, folder = map(Path, sys.argv[1:3])
folder = folder.resolve()
source = folder / "test-input.wav"
# Synthetic electrical test stimulus: sub-bass and midband, with gentle onset.
with wave.open(str(source), "wb") as w:
    w.setparams((1, 2, 48000, 0, "NONE", "not compressed"))
    w.writeframes(b"".join(struct.pack("<h", round(
        min(1, n/1000) * (3600*math.sin(2*math.pi*24*n/48000)
                         + 2100*math.sin(2*math.pi*200*n/48000))))
        for n in range(24000)))
rows = json.loads((folder/"scenarios.json").read_text())
# First screen one representative preset per engine with and without Freeze.
rows = [r for r in rows if r["name"] in ("p0-full","p0-no-freeze","p2-full","p2-no-freeze")]
assert len(rows) == 4
summary = []
for r in rows:
    dest = folder / r["name"]
    spec = dest.with_suffix(".json")
    spec.write_text(json.dumps(r["scenario"]))
    cmd = ["sh","tools/compumulator.sh","run","--mode","strict","--mhz","360",
           "--firmware",str(fw.resolve()),"--scenario",str(spec),
           "--input",str(source),"--out",str(dest)]
    try:
        proc=subprocess.run(cmd, check=False, timeout=240, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True)
        status=proc.returncode
        # The full binary/WAV is never uploaded; keep the engine diagnostics only.
        if (dest/"report.json").is_file():
            rep=json.loads((dest/"report.json").read_text())
        else:
            rep={}
    except subprocess.TimeoutExpired:
        status=124
        rep={}
    after=rep.get("after",{})
    expected_mask=(1<<len(r["scenario"]["modules"]))-1
    passed=(status==0 and rep.get("mode")=="strict" and not rep.get("failure")
            and not rep.get("diagnostics") and rep.get("late_blocks")==0
            and rep.get("overwritten_blocks")==0
            and rep.get("minimum_slack_us",0)>0 and rep.get("peak_pcm24",0)>1000
            and after.get("fx_live.enabled")==expected_mask and after.get("llp_missing")==0)
    item={"name":r["name"],"preset":r["preset"],"freezeModule":r["full"],
          "passed":passed,"exit":status,"reportPresent":bool(rep),
          "lateBlocks":rep.get("late_blocks"),"overwrittenBlocks":rep.get("overwritten_blocks"),
          "minimumSlackUs":rep.get("minimum_slack_us"),
          "cpu0IrqPercent":rep.get("cpu0_irq_percent"),
          "dmaFrames":rep.get("last_dma_frames"),
          "enabledMask":after.get("fx_live.enabled"),"missing":after.get("llp_missing"),
          "diagnostics":rep.get("diagnostics"),
          "failure":rep.get("failure")}
    summary.append(item)
    print(json.dumps(item),flush=True)
    (folder/"dma-report.json").write_text(json.dumps(summary,indent=2)+"\n")
    # Keep an emulator bootstrap/launch failure visible without exposing any
    # device data; the scenario uses only synthetic input and the public build.
    if not rep and status != 124:
        print(proc.stdout[-3000:],flush=True)
    if not rep and status==124:
        print("Simulator timed out",flush=True)
sys.exit(0 if all(r["passed"] for r in summary) else 1)
