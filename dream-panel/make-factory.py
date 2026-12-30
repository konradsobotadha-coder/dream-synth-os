#!/usr/bin/env python3
"""Produce a deterministic factory kit from the shared desktop preset table."""
import base64, hashlib, json, re, sys
from pathlib import Path
project=Path(__file__).resolve().parents[1]; root=Path(sys.argv[1]); out=Path(sys.argv[2])
mods=project/'modules/pedal-effects'; bin=root/'build/modules/pedal-effects'
files={};meta={}
for key in ('glassynth','bowed-pad','bowed-harmonic','bowed-freeze','bowed-chorus','bowed-delay','bowed-reverb','velvet-reed','broken-glass','deep-resonance','vintage-poly'):
 m=json.loads((mods/(key+'.json')).read_text()); b=(bin/(key+'.llfx')).read_bytes(); id=int(m['id'],0)
 assert int.from_bytes(b[12:16],'little')==id and int.from_bytes(b[16:20],'little')==m['version']
 meta[key]=(id,m['version']); files[str(id)]={'id':id,'version':m['version'],'name':m['name'],'file':key+'.llfx','sha256':hashlib.sha256(b).hexdigest(),'bytes':base64.b64encode(b).decode()}
params=(mods/'bowed-params.h').read_text().split('bp_presets[BP_PROGRAMS][BP_COUNT]=')[1].split('};')[0]
rows=[list(map(int,re.findall(r'\d+',s.replace('BP_BOWED','0').replace('BP_HARMONIC','1')))) for s in re.findall(r'\{([^{}]+)\}',params)]
names=['Dream Police Lead','Dream Police Rhythm','Candy Lead','Harmonic Synth','Bowed Swell Pad','Body Strings','Glass Strings','Reed Synth','Velvet Pad','Velvet Reed','Broken Glass','Deep Resonance','Vintage Poly']
params=(mods/'bowed-params.h').read_text().split('bp_hybrid_presets[4][BP_COUNT]=')[1].split('};')[0]
rows.extend(list(map(int,re.findall(r'\d+',s))) for s in re.findall(r'\{([^{}]+)\}',params))
assert len(rows)==len(names)==13 and all(len(r)==33 for r in rows)
def entry(key, values):
 return dict(id=meta[key][0],version=meta[key][1],values={str(i):v for i,v in enumerate(values)})
# Name field on pedal is 16 ASCII bytes; only these two need abbreviated labels.
short={'Dream Police Lead':'DP LEAD','Dream Police Rhythm':'DP RHYTHM'}
specs=[]
for name,v in zip(names,rows):
 specs.append(dict(format=1,name=short.get(name,name.upper()),limit=90,chain=[entry(('bowed-pad','bowed-harmonic','velvet-reed','broken-glass','deep-resonance','vintage-poly')[v[17]],v[:9]+v[22:30]),entry('bowed-freeze',v[31:33]),entry('bowed-chorus',v[9:13]+v[30:31]),entry('bowed-delay',v[18:22]),entry('bowed-reverb',v[13:17])]))
for row in json.loads((mods/'glassynth.json').read_text())['micro_presets']:
 specs.append(dict(format=1,name='GS '+row['name'],chain=[entry('glassynth',row['values'])]))
assert all(len(p['name'])<=16 for p in specs)
out.write_text(json.dumps({'format':1,'modules':list(files.values()),'presets':specs},separators=(',',':'))+'\n')
