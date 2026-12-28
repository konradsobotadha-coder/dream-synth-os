#!/usr/bin/env python3
"""Convert DreamSynth-2 (and alpha-1) settings to/from native LLFX Micro Presets."""
import argparse, json, pathlib
MODULE=0x4753594e
MANIFEST=json.loads((pathlib.Path(__file__).resolve().parents[2]/'modules/pedal-effects/glassynth.json').read_text())
COUNT=len(MANIFEST['parameters'])
DEFAULT_RESONANCE=MANIFEST['parameters'][-1]['default']
def load(path):return json.loads(pathlib.Path(path).read_text(encoding="utf-8"))
def values(obj):
    v=obj.get("values");legacy=obj.get("format")=="Glassynth-1"
    if (obj.get("format") not in ("Glassynth-1","DreamSynth-2") or obj.get("module")!="4753594e"
        or not isinstance(v,list) or len(v)!=(8 if legacy else COUNT) or any(type(x) is not int or not 0<=x<=100 for x in v)):
        raise ValueError("Invalid Dream Synth preset")
    return v+[DEFAULT_RESONANCE] if legacy else v
def micro(obj):
    r=obj.get("record")
    if obj.get("format")!="LLFX-Micro-1" or not isinstance(r,list) or len(r)!=56 or any(type(x) is not int or not 0<=x<=255 for x in r):
        raise ValueError("Export a native 56-byte Dream Synth factory Micro Preset")
    r=bytearray(r);count=r[12]
    if (int.from_bytes(r[:4],"little")!=MODULE or not int.from_bytes(r[4:8],"little")
        or r[8:12]!=bytes(4) or count not in (8,COUNT) or r[13:16]!=bytes(3)
        or any(r[32+count:]) or any(v>100 for v in r[32:32+count])):
        raise ValueError("Incorrect module or native schema")
    return r
def to_micro(src,template,name):
    v=values(src);r=micro(template)
    if r[12]!=COUNT:raise ValueError("Update the pedal to Dream Synth v2 and export its factory preset")
    if not 1<=len(name)<=15 or not all(32<=ord(c)<=126 for c in name):raise ValueError("Use 1–15 ASCII characters")
    r[16:32]=name.encode("ascii").ljust(16,b"\0");r[32:32+COUNT]=bytes(v)
    return {"format":"LLFX-Micro-1","record":list(r)}
def from_micro(src):
    r=micro(src);v=list(r[32:32+r[12]])
    if r[12]==8:v.append(DEFAULT_RESONANCE)
    return {"format":"DreamSynth-2","module":"4753594e","values":v}
def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest="mode",required=True)
    a=sub.add_parser("to-pedal");a.add_argument("preset");a.add_argument("template");a.add_argument("output");a.add_argument("--name",default="DREAM SYNTH")
    a=sub.add_parser("to-vst");a.add_argument("preset");a.add_argument("output")
    a=p.parse_args()
    o=to_micro(load(a.preset),load(a.template),a.name) if a.mode=="to-pedal" else from_micro(load(a.preset))
    pathlib.Path(a.output).write_text(json.dumps(o,indent=2)+"\n",encoding="utf-8")
if __name__=="__main__":main()
