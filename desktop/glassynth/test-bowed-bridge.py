from bowed_bridge import *
v=[96,72,48,57,45,63,72,76,45,1,58,25,62,1,33,73,53,0,1,28,52,43,70,95,55,1,65,84,4,62,1,1,67]
src={'format':'DreamSynth-6','module':'42575044','values':v}
def templates(mods):
    t={}
    for k,m,c in mods:
        r=bytearray(56);r[:4]=m.to_bytes(4,'little');r[4:8]=(42).to_bytes(4,'little');r[12]=c
        t[k]={'format':'LLFX-Micro-1','record':list(r)}
    return t
t=templates([*MODULES,HARMONIC,FREEZE])
n=to_native(src,t,'BOWED SWELL PAD')
assert from_native(n)==src
for k in n:assert n[k]['record'][:16]==t[k]['record'][:16]
def reject(fn):
    try:fn()
    except ValueError:return
    raise AssertionError('Invalid values accepted')
reject(lambda:to_native(dict(src,values=v[:9]+[2]+v[10:]),t,'BOWED'))
reject(lambda:to_native(src,{k:x for k,x in t.items() if k!='freeze'},'BOWED'))
src['values'][17]=1
n=to_native(src,t,'HARMONIC')
assert 'harmonic' in n and 'pad' not in n and from_native(n)==src
old=dict(src,format='DreamSynth-4',values=v[:18])
assert from_native(to_native(old,t,'OLD'))['values']==v[:18]+DEFAULTS+NEW_DEFAULTS
old5=dict(src,format='DreamSynth-5',values=v[:27])
assert from_native(to_native(old5,t,'OLD'))['values']==v[:27]+NEW_DEFAULTS
old_t=templates([(k,m,14 if c==17 else 4 if k=='chorus' else c) for k,m,c in [*MODULES,HARMONIC]])
reject(lambda:to_native(src,old_t,'OLD'))
# Simulated genuine legacy records may be read, not used as new export templates.
r={k:dict(x,record=list(x['record'])) for k,x in old_t.items() if k!='pad'}
for k,x in r.items():
    c=x['record'][12];x['record'][32:32+c]=[v[i] for i in indices(k)[:c]]
assert from_native(r)['values']==v[:27]+NEW_DEFAULTS
bad=dict(n);bad['harmonic']=dict(n['harmonic'],record=list(n['harmonic']['record']))
bad['harmonic']['record'][46]=127 # invalid focus
reject(lambda:from_native(bad))
for body in range(5):
    for shape in range(64):
        w=[0]*14+[100,body,shape]
        assert unpack(pack(w),17)==w
print('PASS: 33 values, both engines, optional freeze, packed fields, migration and schema rejection; synthetic LLFX template fixtures')

for m in range(2,6):
    vv=list(v);vv[17]=m
    ob=dict(src,format="DreamSynth-7",values=vv)
    assert from_native(to_native(ob,templates([*MODULES,*SYNTHS,FREEZE]),"NEW MODEL"))==ob
print("PASS: four new mode IDs, DreamSynth-7 roundtrip")
