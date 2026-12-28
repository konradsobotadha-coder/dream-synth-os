#!/usr/bin/env python3
"""Transfer BOWED alpha-0.4 VST values to three COMPUTE micro preset records.
Requires three native templates exported from the matching built modules.
Does not alter firmware, chain routing or device storage."""
import argparse, json, pathlib
MODULES = [('pad',0x42575044,9),('chorus',0x42574348,4),('reverb',0x42575256,4)]
HARMONIC = ('harmonic',0x42574853,9)
MAXIMA = [100]*9+[1,100,100,100]*2+[1]
def values(obj):
    v=obj.get('values')
    if obj.get('format')=='DreamBowed-3' and isinstance(v,list) and len(v)==17:v=v+[0]
    elif obj.get('format')!='DreamSynth-4':raise ValueError('Unknown VST preset format')
    if obj.get('module')!='42575044' or not isinstance(v,list) or len(v)!=18 or any(type(x) is not int or not 0<=x<=m for x,m in zip(v,MAXIMA)):
        raise ValueError('Invalid Dream Synth VST preset')
    return v
def modules(mode):
    return [HARMONIC if mode else MODULES[0],*MODULES[1:]]
def record(obj,module,count,limits):
    r=obj.get('record')
    if obj.get('format')!='LLFX-Micro-1' or not isinstance(r,list) or len(r)!=56 or any(type(x) is not int or not 0<=x<=255 for x in r):
        raise ValueError('Invalid template')
    r=bytearray(r)
    if int.from_bytes(r[:4],'little')!=module or not int.from_bytes(r[4:8],'little') or r[8:12]!=bytes(4) or r[12]!=count or r[13:16]!=bytes(3) or any(r[32+count:]) or any(x>m for x,m in zip(r[32:32+count],limits)):
        raise ValueError('Wrong native module/schema or invalid parameter')
    return r
def to_native(obj,templates,name):
    v=values(obj)
    if not 1<=len(name)<=15 or not all(32<=ord(c)<=126 for c in name):raise ValueError('Use 1–15 ASCII characters')
    result={};offset=0
    for key,module,count in modules(v[-1]):
        r=record(templates[key],module,count,MAXIMA[offset:offset+count])
        r[16:32]=name.encode('ascii').ljust(16,b'\0');r[32:32+count]=bytes(v[offset:offset+count])
        result[key]={'format':'LLFX-Micro-1','record':list(r)}
        offset+=count
    return result
def from_native(records):
    v=[];offset=0
    if ("pad" in records)==("harmonic" in records):raise ValueError("Exactly one synth module required")
    mode=int("harmonic" in records)
    for key,module,count in modules(mode):
        r=record(records[key],module,count,MAXIMA[offset:offset+count]);v.extend(r[32:32+count]);offset+=count
    return {'format':'DreamSynth-4','module':'42575044','values':v+[mode]}
def load(path):return json.loads(pathlib.Path(path).read_text(encoding='utf-8'))
def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='mode',required=True)
    a=sub.add_parser('to-pedal');a.add_argument('preset');a.add_argument('templates');a.add_argument('output');a.add_argument('--name',default='BOWED')
    a=sub.add_parser('to-vst');a.add_argument('records');a.add_argument('output')
    a=p.parse_args()
    o=to_native(load(a.preset),load(a.templates),a.name) if a.mode=='to-pedal' else from_native(load(a.records))
    pathlib.Path(a.output).write_text(json.dumps(o,indent=2)+'\n',encoding='utf-8')
if __name__=='__main__':main()
