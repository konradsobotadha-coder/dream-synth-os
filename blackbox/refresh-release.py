#!/usr/bin/env python3
"""Regenerate the authenticated 0.9.2-beta manifest/factory kit from a fresh native build."""
from pathlib import Path
import hashlib,json,shutil,subprocess,sys
project=Path(__file__).resolve().parents[1]
root=Path(sys.argv[1]).resolve();web=root/'web';version='0.9.6-dream.0.9.2-beta';dest=web/'firmware'/version
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def dump(p,obj):p.write_text(json.dumps(obj,indent=2)+'\n')
previous=sha(dest/'manifest.json') if (dest/'manifest.json').exists() else None
dest.mkdir(parents=True,exist_ok=True)
common=None;entries=[]
for target,profile in [('m12-unified','Legacy'),('m12-modern','Modern')]:
    src=root/'build'/target;meta=json.loads((src/'manifest.json').read_text());entry,=meta.pop('packages')
    app=(src/'text.bin').read_bytes()
    assert all(text in app for text in (b'DREAM SYNTH OS',b'FIRMWARE UPDATE',b'STAGING UPDATE',b'KEEP USB CONNECTED')), f'{profile}: missing branded OTA screen'
    assert b'UPDATING\0' not in app, f'{profile}: obsolete OTA screen'
    loader=(src/'loader.bin').read_bytes()
    assert b'Dream Synth OS Update' in loader and b'Saturday Audio Solutions' in loader and b'OpenPocket Update' not in loader, f'{profile}: wrong USB loader descriptors'
    assert meta['version']==version and entry['profile']==profile and (common is None or common==meta)
    common=meta
    name=f'Dream-Synth-OS-0.9.2-beta-{profile}-BlackBox.fwsc'
    shutil.copyfile(src/entry['file'],dest/name)
    entry['file']=name;assert sha(dest/name)==entry['sha256'];entries.append(entry)
subprocess.run([sys.executable,str(project/'dream-panel/make-factory.py'),str(root),str(dest/'factory.json')],check=True)
dump(dest/'manifest.json',dict(common,packages=entries,dreamFactory={'file':'factory.json','sha256':sha(dest/'factory.json')},displayLabel='Dream Synth OS 0.9.2-beta'))
p=web/'catalog.js';s=p.read_text()
if previous is not None:
    assert previous in s
    s=s.replace(previous,sha(dest/'manifest.json'),1)
else:
    old=next(line for line in s.splitlines() if 'release("0.9.6-dream.0.9.0-beta.2"' in line)
    new='  {...release("'+version+'", "'+sha(dest/'manifest.json')+'"), displayLabel:"Dream Synth OS 0.9.2-beta"},'
    s=s.replace(old,new,1).replace("const testing = [","const testing = [\n"+old,1)
p.write_text(s)
kit=json.loads((dest/'factory.json').read_text());catalog=web/'modules/catalog.json';data=json.loads(catalog.read_text());ids={m['id'] for m in kit['modules']}
data['modules']=[];folder=web/'modules/dream';folder.mkdir(exist_ok=True)
for row in kit['modules']:
    path=folder/row['file'];shutil.copyfile(root/'build/modules/pedal-effects'/row['file'],path);assert sha(path)==row['sha256']
    m=json.loads((project/'modules/pedal-effects'/row['file'].replace('.llfx','.json')).read_text())
    data['modules'].append(dict(id=row['id'],version=row['version'],name=row['name'],category=m['category'],file='dream/'+row['file'],sha256=row['sha256'],packageBytes=path.stat().st_size,stateBytes=m['state_bytes'],splitStateBytes=0,minFirmware='0.9.6',origin='DREAM'))
dump(catalog,data)
assert len(kit['modules'])==9 and len(kit['presets'])==13
print('Dream release verified:',sha(dest/'manifest.json'),len(kit['modules']),'modules',len(kit['presets']),'presets')
