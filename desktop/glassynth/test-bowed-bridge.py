from bowed_bridge import *
v=[96,72,48,57,45,63,72,76,45,1,58,25,62,1,33,73,53]
src={'format':'DreamBowed-3','module':'42575044','values':v}
t={}
for k,m,c in MODULES:
    r=bytearray(56);r[:4]=m.to_bytes(4,'little');r[4:8]=(42).to_bytes(4,'little');r[12]=c
    t[k]={'format':'LLFX-Micro-1','record':list(r)}
n=to_native(src,t,'BOWED')
assert from_native(n)==src
for k in t:assert n[k]['record'][:16]==t[k]['record'][:16]
bad=dict(src,values=v[:9]+[2]+v[10:])
try:to_native(bad,t,'BOWED')
except ValueError:pass
else:raise AssertionError('ON > 1 accepted')
print('PASS: 17 values round trip using synthetic native template fixtures; actual device schema not tested')
