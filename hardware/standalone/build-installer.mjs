// SPDX-License-Identifier: GPL-3.0-only
// Bundle only artifacts qualified by the direct stock -> Dream OS test.
import assert from "node:assert/strict";
import {readFileSync as read,writeFileSync as write,copyFileSync as copy,readdirSync as ls,mkdirSync as mkdir} from "node:fs";
import {join,resolve} from "node:path";
import {verifyPackage,sha256hex} from "../../web/pxpkg.js";
import {lib6Factory,currentService,revisionPaths,serviceImage} from "../../web/stock-plan.js";
const [reports,scratch,destination,sourceCommit]=process.argv.slice(2);
const diag=n=>JSON.parse(read(join(reports,n)));
const factory=diag("factory-report.json"),dma=diag("dma-report.json"),runtime=diag("runtime-report.json");
assert(factory.passed&&factory.source==="BlackBox_020"&&factory.product==="DREAMOS"&&factory.modules===6&&factory.presets===9);
assert(dma.length===11&&dma.every(v=>v.passed)&&runtime.length===2&&runtime.every(v=>v.passed));
const base="build/m12-unified",manifest=JSON.parse(read(join(base,"manifest.json")));
const entry=manifest.packages.find(p=>p.profile==="Legacy");
assert(manifest.product==="DREAMOS"&&manifest.version==="0.5.1"&&manifest.build===factory.build);
assert(entry.firmware==="DREAMOS"&&entry.protocolId==="BlackBox_976"&&entry.loader==="UFS7"&&entry.appStart===16384);
const bytes=new Uint8Array(read(join(base,entry.file))),seed=new Uint8Array(read(join(scratch,"factory-seed.bin")));
await verifyPackage(bytes,entry);assert.equal(await sha256hex(seed),factory.seedHash);
const sid=currentService(lib6Factory),serviceFile=revisionPaths[sid];
await serviceImage(new Uint8Array(read(join("web",serviceFile))),sid);
const dest=resolve(destination);mkdir(dest,{recursive:true});
for(const f of ls("web"))if(f.endsWith(".js")||["package.json","LICENSE.txt","NOTICE.txt"].includes(f))copy(join("web",f),join(dest,f));
write(join(dest,"telemetry.js"),"// SPDX-License-Identifier: GPL-3.0-only\nexport function bindTelemetryPreference(){}\nexport function firmwareInstalled(){}\nexport function moduleInstalled(){}\n");
for(const f of ["index.html","style.css","core.mjs"])copy(join("hardware/legacy/installer",f),join(dest,f));
copy("hardware/standalone/install.mjs",join(dest,"install.mjs"));
write(join(dest,"factory-image.mjs"),read("hardware/standalone/factory-image.mjs","utf8").replace("../../web/lib6.js","./lib6.js"));
copy(join("web",serviceFile),join(dest,serviceFile));
write(join(dest,"firmware.fwsc"),bytes);write(join(dest,"factory-seed.bin"),seed);
write(join(dest,"release.json"),JSON.stringify({name:"Dream Synth OS Alpha 0.5.1",qualified:true,physicalTested:false,firmwareBrand:"DREAMOS",version:manifest.version,build:manifest.build,profile:"Legacy",abi:"1.6",package:entry,seedHash:factory.seedHash,serviceId:sid,serviceFile,sourceCommit},null,2)+"\n");
const page=read(join(dest,"index.html"),"utf8")
.replace("Wersja testowa dla M-Vave BlackBox Legacy z COMPUTE 0.9.6 / LIB6 / ABI 1.6. Instalator zapisze pełną kopię NOR, zaktualizuje firmware oraz doda bank DREAM SYNTH z dziewięcioma presetami.","Instalacja bezpośrednio z fabrycznego BlackBox Legacy V20. Dream Synth OS zastąpi dotychczasowe firmware, ustawienia i fabryczne brzmienia. Przed zapisem aplikacji instalator zachowa i zweryfikuje pełną kopię pamięci po wejściu w tryb aktualizacji.")
.replace("np. USB-Midi lub COMPUTE","np. USB-Midi")
.replace("Brak automatycznego kasowania banków użytkownika.","Czysta instalacja usuwa dotychczasowe brzmienia i ustawienia. Zachowaj kopię na potrzeby odzyskiwania.");
write(join(dest,"index.html"),page);
write(join(dest,"SOURCE.txt"),"Dream Synth OS: https://github.com/konradsobotadha-coder/dream-synth-os/tree/"+sourceCommit+"\nGPL-3.0-only; upstream source: https://github.com/alexknip-volgastimme/compute-blackbox/tree/3e565ae0a852a60b1b897d3ced0fadf62e566c7e\n");
console.log("PASS direct-stock standalone installer bundle");
