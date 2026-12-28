#!/usr/bin/env python3
"""DreamSynth-5: 27 VST controls mapped to four exact native LLFX micro records.
Templates must come from the matching native modules. No firmware/scene writes."""
import argparse, json, pathlib
MODULES=[('pad',0x42575044,14),('chorus',0x42574348,4),('reverb',0x42575256,4),('delay',0x4257444c,4)]
HARMONIC=('harmonic',0x42574853,14)
MAXIMA=[100]*9+[1,100,100,100]*2+[1]+[1,100,100,100]+[100,100,100,1,100]
DEFAULTS=[0,28,52,43,50,70,50,1,50]
def values(obj):
    v=obj.get('values')
    if not isinstance(v,list):raise ValueError('Missing values')
    fmt=obj.get('format')
    if fmt=='DreamBowed-3' and len(v)==17:v=v+[0]+DEFAULTS
    elif fmt=='DreamSynth-4' and len(v)==18:v=v+DEFAULTS
    elif fmt!='DreamSynth-5':raise ValueError('Unknown VST preset format')
    if obj.get('module')!='42575044' or len(v)!=27 or any(type(x) is not int or not 0<=x<=m for x,m in zip(v,MAXIMA)):
        raise ValueError('Invalid Dream Synth VST preset')
    return v
def modules(mode):
    return [HARMONIC if mode else MODULES[0],*MODULES[1:]]
def indices(key):
    if key in ('pad','harmonic'):return [*range(9),*range(22,27)]
    if key=='chorus':return list(range(9,13))
    if key=='reverb':return list(range(13,17))
    if key=='delay':return list(range(18,22))
    raise ValueError('Unknown module')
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
    result={}
    for key,module,count in modules(v[17]):
        idx=indices(key);r=record(templates[key],module,count,[MAXIMA[i] for i in idx])
        r[16:32]=name.encode('ascii').ljust(16,b'\0');r[32:32+count]=bytes(v[i] for i in idx)
        result[key]={'format':'LLFX-Micro-1','record':list(r)}
    return result
def from_native(records):
    if ('pad' in records)==('harmonic' in records):raise ValueError('Exactly one synth module required')
    mode=int('harmonic' in records);v=[0]*27;v[17]=mode
    for key,module,count in modules(mode):
        idx=indices(key);r=record(records[key],module,count,[MAXIMA[i] for i in idx])
        for i,x in zip(idx,r[32:32+count]):v[i]=x
    return {'format':'DreamSynth-5','module':'42575044','values':v}
def load(path):return json.loads(pathlib.Path(path).read_text(encoding='utf-8'))
def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='mode',required=True)
    a=sub.add_parser('to-pedal');a.add_argument('preset');a.add_argument('templates');a.add_argument('output');a.add_argument('--name',default='BOWED')
    a=sub.add_parser('to-vst');a.add_argument('records');a.add_argument('output')
    a=p.parse_args()
    o=to_native(load(a.preset),load(a.templates),a.name) if a.mode=='to-pedal' else from_native(load(a.records))
    pathlib.Path(a.output).write_text(json.dumps(o,indent=2)+'\n',encoding='utf-8')
if __name__=='__main__':main()
