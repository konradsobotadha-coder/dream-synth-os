#!/usr/bin/env python3
"""DreamSynth-6: 33 controls mapped to native LLFX micro records.
Templates must come from matching native modules. No device or firmware writes."""
import argparse, json, pathlib
MODULES=[('pad',0x42575044,17),('chorus',0x42574348,5),('reverb',0x42575256,4),('delay',0x4257444c,4)]
HARMONIC=('harmonic',0x42574853,17)
SYNTHS=[MODULES[0],HARMONIC,('velvet-reed',0x44530001,17),('broken-glass',0x44530002,17),('deep-resonance',0x44530003,17),('vintage-poly',0x44530004,17)]
FREEZE=('freeze',0x4257465a,2)
MAXIMA=[100]*9+[1,100,100,100]*2+[1]+[1,100,100,100]+[100,100,100,1,100]+[100,4,63,1,1,100]
DEFAULTS=[0,28,52,43,50,70,50,1,50]
NEW_DEFAULTS=[0,0,0,0,0,100]
def values(obj):
    v=obj.get('values')
    if not isinstance(v,list):raise ValueError('Missing values')
    fmt=obj.get('format')
    if fmt=='DreamBowed-3' and len(v)==17:v=v+[0]+DEFAULTS+NEW_DEFAULTS
    elif fmt=='DreamSynth-4' and len(v)==18:v=v+DEFAULTS+NEW_DEFAULTS
    elif fmt=='DreamSynth-5' and len(v)==27:v=v+NEW_DEFAULTS
    elif fmt not in ('DreamSynth-6','DreamSynth-7'):raise ValueError('Unknown VST preset format')
    if obj.get('module')!='42575044' or len(v)!=33 or any(type(x) is not int or not 0<=x<=(5 if i==17 and fmt=="DreamSynth-7" else m) for i,(x,m) in enumerate(zip(v,MAXIMA))):
        raise ValueError('Invalid Dream Synth VST preset')
    return v
def modules(mode):
    return [SYNTHS[mode],*MODULES[1:]]
def indices(key):
    if key in [x[0] for x in SYNTHS]:return [*range(9),*range(22,30)]
    if key=='chorus':return [*range(9,13),30]
    if key=='reverb':return list(range(13,17))
    if key=='delay':return list(range(18,22))
    if key=='freeze':return [31,32]
    raise ValueError('Unknown module')
def pack(v):
    if len(v)==17:
        return bytes(v[:14]+[v[14]|((v[15]&1)<<7),(v[15]>>1)|(v[16]<<2)])
    return bytes(v)
def unpack(b,count):
    if count==17:return list(b[:14])+[b[14]&127, (b[14]>>7)|((b[15]&3)<<1),b[15]>>2]
    return list(b[:count])
def record(obj,module,count,limits):
    r=obj.get('record')
    if obj.get('format')!='LLFX-Micro-1' or not isinstance(r,list) or len(r)!=56 or any(type(x) is not int or not 0<=x<=255 for x in r):
        raise ValueError('Invalid template')
    r=bytearray(r);width=16 if count==17 else count
    if int.from_bytes(r[:4],'little')!=module or not int.from_bytes(r[4:8],'little') or r[8:12]!=bytes(4) or r[12]!=count or r[13:16]!=bytes(3) or any(r[32+width:]) or any(x>m for x,m in zip(unpack(r[32:],count),limits)):
        raise ValueError('Wrong native module/schema or invalid parameter')
    return r
def to_native(obj,templates,name):
    v=values(obj)
    if not 1<=len(name)<=15 or not all(32<=ord(c)<=126 for c in name):raise ValueError('Use 1–15 ASCII characters')
    result={};mods=modules(v[17])
    if 'freeze' in templates:mods.append(FREEZE)
    elif v[31:]!=NEW_DEFAULTS[-2:]:raise ValueError('Freeze requires matching native module')
    for key,module,count in mods:
        idx=indices(key);r=record(templates[key],module,count,[MAXIMA[i] for i in idx])
        payload=pack([v[i] for i in idx])
        r[16:32]=name.encode('ascii').ljust(16,b'\0');r[32:32+len(payload)]=payload
        result[key]={'format':'LLFX-Micro-1','record':list(r)}
    return result
def from_native(records):
    modes=[i for i,(key,_,_) in enumerate(SYNTHS) if key in records]
    if len(modes)!=1:raise ValueError('Exactly one synth module required')
    mode=modes[0];v=[0]*27+NEW_DEFAULTS;v[17]=mode
    mods=modules(mode)
    if 'freeze' in records:mods.append(FREEZE)
    for key,module,count in mods:
        idx=indices(key);obj=records[key]
        raw=obj.get('record')
        if isinstance(raw,list) and len(raw)==56 and ((count==17 and raw[12]==14) or (key=='chorus' and raw[12]==4)):
            count=raw[12];idx=idx[:count]
        r=record(obj,module,count,[MAXIMA[i] for i in idx])
        for i,x in zip(idx,unpack(r[32:],count)):v[i]=x
    return {'format':'DreamSynth-7' if mode>1 else 'DreamSynth-6','module':'42575044','values':v}
def load(path):return json.loads(pathlib.Path(path).read_text(encoding='utf-8'))
def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='mode',required=True)
    a=sub.add_parser('to-pedal');a.add_argument('preset');a.add_argument('templates');a.add_argument('output');a.add_argument('--name',default='BOWED')
    a=sub.add_parser('to-vst');a.add_argument('records');a.add_argument('output')
    a=p.parse_args()
    o=to_native(load(a.preset),load(a.templates),a.name) if a.mode=='to-pedal' else from_native(load(a.records))
    pathlib.Path(a.output).write_text(json.dumps(o,indent=2)+'\n',encoding='utf-8')
if __name__=='__main__':main()
