#!/usr/bin/env python3
"""Stage a standalone Dream release with a pinned factory kit and upstream recovery."""
from pathlib import Path
import hashlib,json,shutil,subprocess,sys
root=Path(sys.argv[1]).resolve();project=Path(__file__).resolve().parents[1];web=root/'web'; version='0.9.6-dream.0.6.1'; dest=web/'firmware'/version;dest.mkdir(exist_ok=True)
def edit(path,old,new):
 p=web/path;s=p.read_text();assert s.count(old)==1,(path,old);p.write_text(s.replace(old,new,1))
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
packages=[];common=None
for target,profile in [('m12-unified','Legacy'),('m12-modern','Modern')]:
 src=root/'build'/target;meta=json.loads((src/'manifest.json').read_text());entry,=meta.pop('packages');assert entry['profile']==profile and meta['version']==version and (common is None or meta==common);common=meta
 name=f'Dream-Synth-OS-0.6.1-alpha-{profile}-BlackBox.fwsc';shutil.copyfile(src/entry['file'],dest/name);entry['file']=name;assert sha(dest/name)==entry['sha256'];packages.append(entry)
subprocess.run([sys.executable,str(project/'dream-panel/make-factory.py'),str(root),str(dest/'factory.json')],check=True)
manifest=dict(common,packages=packages,dreamFactory={'file':'factory.json','sha256':sha(dest/'factory.json')},displayLabel='Dream Synth OS 0.6.1-alpha');(dest/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
shutil.copyfile(project/'dream-panel/dream-factory.js',web/'dream-factory.js')
# Keep old releases available only through the inherited recovery / resume archive.
edit('catalog.js','const builds = [\n  release("0.9.6", "47b80ffae7ecd2a8a0ed5df4bd576064f4622ae30963dfbedc43c8f9702c6254"),',f'const builds = [\n  {{...release("{version}", "{sha(dest/"manifest.json")}"), displayLabel:"Dream Synth OS 0.6.1-alpha"}},')
edit('firmware-archive.js','=> [\n','=> [\n  release("0.9.6", "47b80ffae7ecd2a8a0ed5df4bd576064f4622ae30963dfbedc43c8f9702c6254"),\n')
edit('catalog.js','import { sha256hex, verifyPackage } from "./pxpkg.js";','import { sha256hex, verifyPackage } from "./pxpkg.js";\nimport {prepareDreamFactory} from "./dream-factory.js";')
edit('catalog.js','const { packages, label } = meta;','''const { packages, label } = meta;
  const dream=version===defaultVersion;
  if(dream && (meta.dreamFactory?.file!=="factory.json" || !/^[a-f0-9]{64}$/.test(meta.dreamFactory.sha256))) throw Error("Missing Dream factory kit");
  const factoryKit=dream ? await prepareDreamFactory(await getBytes(dir+meta.dreamFactory.file),meta.dreamFactory.sha256) : null;''')
edit('catalog.js','return {version,selection:version,build:meta.build,label,layout:"LIB6",llfxAbi:meta.llfxAbi,packageFor:modern=>load(modern)};','return {version,selection:version,build:meta.build,label,displayLabel:meta.displayLabel??label,layout:"LIB6",llfxAbi:meta.llfxAbi,factoryKit,packageFor:modern=>load(modern)};')
edit('catalog.js','version, selection:version, file:entry.file, profile:entry.profile, llfxAbi:meta.llfxAbi, build:meta.build };','version, selection:version, file:entry.file, profile:entry.profile, llfxAbi:meta.llfxAbi, build:meta.build, factoryKit };')
edit('stock-plan.js','import {readLibrary,convertLibrary,encodeLibrary,checkMigrationResources,upgradePanel,factoryLibrary} from "./lib6.js";','import {readLibrary,convertLibrary,encodeLibrary,checkMigrationResources,upgradePanel,factoryLibrary} from "./lib6.js";\nimport {seedDreamFactory} from "./dream-factory.js";')
edit('stock-plan.js','const target=factoryLibrary(clean,build.llfxAbi==="1.6");','''const dream=build.version==="0.9.6-dream.0.6.1";
    require(!dream || build.factoryKit,"Missing verified Dream factory kit.");
    const target=dream ? seedDreamFactory(clean,build.factoryKit) : factoryLibrary(clean,build.llfxAbi==="1.6");''')
# Never replace the freshly seeded Dream library with the optional upstream pack on stock.
edit('installer.js','if (legacyLink || crossing || relocating) $("basic-modules").checked=false;','if (legacyLink || crossing || relocating || clean) $("basic-modules").checked=false;')
edit('installer.js','$("basic-modules").disabled=legacyLink || crossing || relocating || writing || probing || !build || !id;','$("basic-modules").disabled=legacyLink || crossing || relocating || clean || writing || probing || !build || !id;')
edit('installer.js','const withBasic=!relocate && !legacyLink && $("basic-modules").checked;','const withBasic=!factory6(selected,build) && !relocate && !legacyLink && $("basic-modules").checked;')
# Display identity without changing upstream USB wire tokens, backup formats or OTA protocol.
edit('firmware-info.js','if (info) return info.product+" "+info.version;','if (info) return info.version==="0.9.6-dream.0.6.1" ? "Dream Synth OS 0.6.1-alpha" : info.version==="0.9.6-dream.0.6.0" ? "Dream Synth OS 0.6.0-alpha" : info.product+" "+info.version;')
edit('stock.js','"Install COMPUTE "+build.version+"? This will erase factory sounds and settings.','"Install "+(build.displayLabel??build.label)+"? This will erase factory sounds and settings.')
edit('installer.js','"COMPUTE "+targetVersion;','"Dream Synth OS 0.6.1-alpha";')
for name in ['installer.js','index.html']:
 p=web/name;s=p.read_text().replace('Install COMPUTE','Install Dream Synth OS').replace('COMPUTE — Modular Firmware for Black Box','Dream Synth OS — BlackBox installer');p.write_text(s)
p=web/'index.html';s=p.read_text().replace('<strong id="pkgver" role="status">COMPUTE</strong>','<strong id="pkgver" role="status">Dream Synth OS 0.6.1-alpha</strong>').replace('<label class="chk"><input type="checkbox" id="basic-modules" disabled><span>Install Basic Pack <small>(48 native effects, replaces installed effects)</small></span></label>','<label class="chk" hidden><input type="checkbox" id="basic-modules" disabled><span>Install Basic Pack</span></label><p class="note">Stock installation includes 7 Dream DSP modules and 12 factory presets. Experimental firmware: physical hardware validation pending. Keep the verified stock backup.</p>').replace('COMPUTE is independent low-latency modular firmware','Dream Synth OS is independent low-latency modular firmware').replace('type="checkbox" checked><span>Share anonymous installation statistics','type="checkbox" disabled><span>Installation statistics disabled');p.write_text(s)
# No upstream analytics calls in this standalone distribution.
(web/'telemetry.js').write_text('// SPDX-License-Identifier: GPL-3.0-only\nexport function bindTelemetryPreference(c){if(c){c.checked=false;c.disabled=true;}}\nexport function firmwareInstalled(){}\nexport function moduleInstalled(){}\n')
# Retain compatible local effect library plus the seven original Dream packages.
kit=json.loads((dest/'factory.json').read_text());catalog=web/'modules/catalog.json';data=json.loads(catalog.read_text());ids={m['id'] for m in kit['modules']};assert not any(m['id'] in ids for m in data['modules']);folder=web/'modules/dream';folder.mkdir(exist_ok=True)
for row in kit['modules']:
 path=folder/row['file'];shutil.copyfile(root/'build/modules/pedal-effects'/row['file'],path);assert sha(path)==row['sha256'];m=json.loads((project/'modules/pedal-effects'/row['file'].replace('.llfx','.json')).read_text());data['modules'].append(dict(id=row['id'],version=row['version'],name=row['name'],category=m['category'],file='dream/'+row['file'],sha256=row['sha256'],packageBytes=path.stat().st_size,stateBytes=m['state_bytes'],minFirmware='0.9.6',origin='COMPUTE'))
catalog.write_text(json.dumps(data,indent=2)+'\n')
# Distinct visual identity, native inherited transport remains intact.
mark='<svg xmlns="http://www.w3.org/2000/svg" width="230" height="42" viewBox="0 0 230 42"><rect width="230" height="42" rx="3" fill="#202222"/><text x="115" y="17" font-family="monospace" font-size="16" font-weight="bold" text-anchor="middle" fill="#cbd43c">DREAM SYNTH OS</text><text x="115" y="32" font-family="monospace" font-size="10" text-anchor="middle" fill="#f2e7c2">SATURDAY AUDIO SOLUTIONS</text></svg>'
(web/'icons/dream-wordmark.svg').write_text(mark)
for page in ('index.html','editor.html'):
 p=web/page; s=p.read_text().replace('icons/compute-wordmark.svg','icons/dream-wordmark.svg').replace('alt="COMPUTE"','alt="Dream Synth OS"').replace('width="108" height="24"','width="230" height="42"').replace('width="81" height="18"','width="150" height="28"').replace('COMPUTE — Sound Editor','Dream Synth OS — Sound Editor');p.write_text(s)
p=web/'installer.webmanifest';s=json.loads(p.read_text());s['name']='Dream Synth OS Firmware Installer';s['short_name']='Dream Synth OS';p.write_text(json.dumps(s,indent=2)+'\n')
print('Staged',version,'manifest',sha(dest/'manifest.json'),'factory',manifest['dreamFactory']['sha256'])
subprocess.run([sys.executable,str(project/'dream-panel/install-preset-bridge.py'),str(web)],check=True)
