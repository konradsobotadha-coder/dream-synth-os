#!/usr/bin/env python3
"""Stage isolated Dream 0.7.0 release with authenticated modules and 0.6.2 fallback."""
import hashlib,json,shutil,sys,subprocess,re
from pathlib import Path
root=Path(sys.argv[1]).resolve();project=Path(__file__).resolve().parents[1];web=root/'web'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def write(p,obj):p.write_text(json.dumps(obj,indent=2)+'\n')
def edit(path,old,new):
 p=web/path;s=p.read_text();assert old in s,(path,old);p.write_text(s.replace(old,new))
old=web/'firmware/0.9.6-dream.0.6.1'
previous=web/'firmware/0.9.6-dream.0.6.2';previous.mkdir(exist_ok=True)
manifest=json.loads((old/'manifest.json').read_text())
manifest['version']='0.9.6-dream.0.6.2';manifest['label']='COMPUTE '+manifest['version'];manifest['displayLabel']='Dream Synth OS 0.6.2-alpha'
for entry in manifest['packages']:
 profile=entry['profile'];source=root.parent/'tmp/retro-062-snapshot'/f'COMPUTE-0.9.6-dream.0.6.2-{profile}-BlackBox.fwsc'
 dest=previous/f'Dream-Synth-OS-0.6.2-alpha-{profile}-BlackBox.fwsc';shutil.copyfile(source,dest)
 entry.update(file=dest.name,size=dest.stat().st_size,sha256=sha(dest))
shutil.copyfile(old/'factory.json',previous/'factory.json');write(previous/'manifest.json',manifest)
version='0.9.6-dream.0.7.0';dest=web/'firmware'/version;dest.mkdir(exist_ok=True)
common=None;entries=[]
for target,profile in [('m12-unified','Legacy'),('m12-modern','Modern')]:
 src=root/'build'/target;meta=json.loads((src/'manifest.json').read_text());entry,=meta.pop('packages')
 assert meta['version']==version and entry['profile']==profile and (common is None or common==meta);common=meta
 name=f'Dream-Synth-OS-0.7.0-alpha-{profile}-BlackBox.fwsc';shutil.copyfile(src/entry['file'],dest/name)
 entry['file']=name;assert sha(dest/name)==entry['sha256'];entries.append(entry)
subprocess.run([sys.executable,str(project/'dream-panel/make-factory.py'),str(root),str(dest/'factory.json')],check=True)
write(dest/'manifest.json',dict(common,packages=entries,dreamFactory={'file':'factory.json','sha256':sha(dest/'factory.json')},displayLabel='Dream Synth OS 0.7.0-alpha'))
for n in ('dream-factory.js','dream-preset.js'):shutil.copyfile(project/'dream-panel'/n,web/n)
p=web/'catalog.js';s=p.read_text();oldentry=re.search(r'  \{\.\.\.release\("0\.9\.6-dream\.0\.6\.1".*?\},',s).group()
s=s.replace(oldentry,f'  {{...release("{version}", "{sha(dest/"manifest.json")}"), displayLabel:"Dream Synth OS 0.7.0-alpha"}},')
s=s.replace('const testing = [\n];',f'const testing = [\n  {{...release("0.9.6-dream.0.6.2", "{sha(previous/"manifest.json")}"), displayLabel:"Dream Synth OS 0.6.2-alpha"}},\n];')
s=s.replace('const dream=version===defaultVersion;','const dream=version.startsWith("0.9.6-dream.");');p.write_text(s)
p=web/'firmware-archive.js';s=p.read_text();archive=''
for v in ('0.9.6-dream.0.6.1','0.9.6-dream.0.6.0'):
 archive+=f'  {{...release("{v}", "{sha(web/"firmware"/v/"manifest.json")}"), displayLabel:"Dream Synth OS {v.split("dream.")[1]}-alpha"}},\n'
p.write_text(s.replace('=> [\n','=> [\n'+archive,1))
edit('stock-plan.js','build.version==="0.9.6-dream.0.6.1"','build.version.startsWith("0.9.6-dream.")')
edit('firmware-info.js','if (info) return info.version==="0.9.6-dream.0.6.1" ? "Dream Synth OS 0.6.1-alpha" : info.version==="0.9.6-dream.0.6.0" ? "Dream Synth OS 0.6.0-alpha" : info.product+" "+info.version;','if (info) return info.version.startsWith("0.9.6-dream.") ? "Dream Synth OS "+info.version.split("dream.")[1]+"-alpha" : info.product+" "+info.version;')
edit('editor.js','["0.9.6-dream.0.6.0","0.9.6-dream.0.6.1"].includes(selectedDevice.firmwareInfo?.version)','["0.9.6-dream.0.6.0","0.9.6-dream.0.6.1","0.9.6-dream.0.6.2","0.9.6-dream.0.7.0"].includes(selectedDevice.firmwareInfo?.version)')
edit('editor.js','Dream Synth OS 0.6.x over USB','Dream Synth OS over USB')
edit('editor.js','const {factoryKit}=await loadBuild(defaultVersion,null);','const version=selectedDevice.firmwareInfo.version;\n    const {factoryKit}=await loadBuild(version,version===defaultVersion?null:false);')
# Permit existing-device upgrades without replacing old effect binaries until explicitly updated.
edit('editor.js','return {images:factoryKit.images,installed:await installedEffects(link)};','''const installed=await installedEffects(link);
    const images=new Map(factoryKit.images);
    if(version==="0.9.6-dream.0.7.0"){
      const old=(await loadBuild("0.9.6-dream.0.6.2",false)).factoryKit.images;
      for(const [id,b] of old){
        const ver=new DataView(b.buffer,b.byteOffset,b.byteLength).getUint32(16,true);
        if(installed.some(e=>e.id===id&&e.version===ver&&!e.damaged&&!e.incompatible))images.set(id,b);
      }
    }
    return {images,installed};''')
edit('editor.js','$("live-overclock").value=s.overclock;','$("live-overclock").value="0";$("live-overclock").disabled=true;')
edit('editor.html','<label>Overclock on recall','<label hidden>Overclock on recall')
edit('editor.html','<small>Save and reload this preset to apply the clock setting.</small>','<small>Dream Live uses the nominal clock.</small>')
edit('installer.js','"Dream Synth OS 0.6.1-alpha"','(build?.displayLabel??"Dream Synth OS 0.7.0-alpha")')
edit('index.html','Dream Synth OS 0.6.1-alpha','Dream Synth OS 0.7.0-alpha')
edit('index.html','7 Dream DSP modules and 12 factory presets','11 Dream DSP modules and 16 factory presets')
kit=json.loads((dest/'factory.json').read_text());catalog=web/'modules/catalog.json';data=json.loads(catalog.read_text());ids={m['id'] for m in kit['modules']}
data['modules']=[m for m in data['modules'] if m['id'] not in ids];folder=web/'modules/dream';folder.mkdir(exist_ok=True)
for row in kit['modules']:
 path=folder/row['file'];shutil.copyfile(root/'build/modules/pedal-effects'/row['file'],path);assert sha(path)==row['sha256']
 m=json.loads((project/'modules/pedal-effects'/row['file'].replace('.llfx','.json')).read_text())
 data['modules'].append(dict(id=row['id'],version=row['version'],name=row['name'],category=m['category'],file='dream/'+row['file'],sha256=row['sha256'],packageBytes=path.stat().st_size,stateBytes=m['state_bytes'],minFirmware='0.9.6',origin='COMPUTE'))
write(catalog,data)
print('0.7 manifest',sha(dest/'manifest.json'),'modules',len(kit['modules']),'presets',len(kit['presets']))
