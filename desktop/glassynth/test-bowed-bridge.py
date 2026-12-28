from bowed_bridge import *
v=[96,72,48,57,45,63,72,76,45,1,58,25,62,1,33,73,53,0,1,28,52,43,70,95,55,1,65]
src={'format':'DreamSynth-5','module':'42575044','values':v}
t={}
for k,m,c in [*MODULES,HARMONIC]:
    r=bytearray(56);r[:4]=m.to_bytes(4,'little');r[4:8]=(42).to_bytes(4,'little');r[12]=c
    t[k]={'format':'LLFX-Micro-1','record':list(r)}
n=to_native(src,t,'BOWED SWELL PAD')
assert from_native(n)==src
for k in n:assert n[k]['record'][:16]==t[k]['record'][:16]
bad=dict(src,values=v[:9]+[2]+v[10:])
try:to_native(bad,t,'BOWED')
except ValueError:pass
else:raise AssertionError('ON > 1 accepted')
src["values"][17]=1
n=to_native(src,t,"HARMONIC")
assert "harmonic" in n and "pad" not in n and from_native(n)==src
old=dict(src,format='DreamSynth-4',values=v[:18])
assert from_native(to_native(old,t,'OLD'))['values']==v[:18]+DEFAULTS
# An earlier 9-control native template is not accepted as a matching schema.
bad_t=dict(t);r=list(t['harmonic']['record']);r[12]=9;bad_t['harmonic']={'format':'LLFX-Micro-1','record':r}
try:to_native(src,bad_t,'OLD')
except ValueError:pass
else:raise AssertionError('old native template accepted')
print('PASS: 27 values, both engine modes, delay, migration and schema rejection; synthetic LLFX template fixtures')
