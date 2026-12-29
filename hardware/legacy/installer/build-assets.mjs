// SPDX-License-Identifier: GPL-3.0-only
// Build the only allowed installer payload from the same qualification run.
import assert from "node:assert/strict";
import {readFileSync as read,writeFileSync as write,copyFileSync as copy,readdirSync as ls,mkdirSync as mkdir} from "node:fs";
import {join,resolve} from "node:path";
import {verifyPackage,sha256hex} from "../../../web/pxpkg.js";
import {parsePack} from "../../../web/sound-pack.js";
const [diagnostics,packFile,destination,sourceCommit]=process.argv.slice(2);
assert(diagnostics&&packFile&&destination&&/^[a-f0-9]{40}$/.test(sourceCommit));
const diag=name=>JSON.parse(read(join(diagnostics,name)));
const dma=diag("dma-report.json"),runtime=diag("runtime-report.json"),ota=diag("ota-report.json"),bank=diag("bank-report.json");
assert(dma.length===11&&dma.every(v=>v.passed)&&runtime.length===2&&runtime.every(v=>v.passed)&&ota.passed===true&&bank.physicalFixtureSeeded===true);
assert.equal(bank.presetCount,9);assert.equal(bank.moduleCount,6);
const base="build/m12-unified",manifest=JSON.parse(read(join(base,"manifest.json")));
const entry=manifest.packages.find(p=>p.profile==="Legacy");
assert(entry&&entry.protocolId==="BlackBox_976"&&entry.loader==="UFS7"&&entry.appStart===16384&&manifest.llfxAbi==="1.6"&&manifest.version==="0.9.6");
const bytes=new Uint8Array(read(join(base,entry.file))),pack=new Uint8Array(read(packFile));
await verifyPackage(bytes,entry);
assert.equal(await sha256hex(pack),bank.packSHA256);
const items=await parsePack(pack);assert.equal(items.length,7);
assert.equal(items.find(e=>e.kind==="bank").positions.filter(Boolean).length,9);
const dest=resolve(destination);mkdir(dest,{recursive:true});
for(const f of ls("web"))if(f.endsWith(".js")||["package.json","LICENSE.txt","NOTICE.txt"].includes(f))copy(join("web",f),join(dest,f));
// No telemetry from the local installer, even if the browser has existing preferences.
write(join(dest,"telemetry.js"),"// SPDX-License-Identifier: GPL-3.0-only\nexport function bindTelemetryPreference(){}\nexport function firmwareInstalled(){}\nexport function moduleInstalled(){}\n");
for(const f of ["index.html","style.css","core.mjs","install.mjs"])copy(join("hardware/legacy/installer",f),join(dest,f));
write(join(dest,"firmware.fwsc"),bytes);write(join(dest,"dream.compute-pack"),pack);
write(join(dest,"release.json"),JSON.stringify({name:"Dream Synth OS Alpha 0.5.1 Legacy",qualified:true,
  physicalTested:false,profile:"Legacy",abi:"1.6",build:manifest.build,sourceCommit,
  package:entry,packSHA256:bank.packSHA256},null,2)+"\n");
write(join(dest,"SOURCE.txt"),"GPL-3.0-only / COMPUTE upstream notice applies.\nDream Synth source: https://github.com/konradsobotadha-coder/dream-synth-os/tree/"+sourceCommit+"\nCOMPUTE pinned source: https://github.com/alexknip-volgastimme/compute-blackbox/tree/3e565ae0a852a60b1b897d3ced0fadf62e566c7e\nBuild: .github/workflows/dream-legacy-lib6.yml and dream-panel/apply-vintage.py.\n");
console.log("PASS gated installer payload: exact package, bank, OTA, DSP and runtime reports");
