// SPDX-License-Identifier: GPL-3.0-only
// Direct vendor V20 -> Dream Synth OS in the native USB/OTA emulator.
// No real pedal or real device backup is accessed.
import assert from "node:assert/strict";
import {mkdirSync,readFileSync,writeFileSync} from "node:fs";
import {resolve,join} from "node:path";
import {guest} from "../../tests/ota_guest.mjs";
import {sha256hex,verifyPackage,productOf} from "../../web/pxpkg.js";
import {deviceArchive,verifiedArchive} from "../../web/recovery.js";
import {lib6Factory,currentService,revisionPaths,serviceImage,migrationPlan,officialImage} from "../../web/stock-plan.js";

import {verifyTransition} from "../../web/transition.js";
import {packFactorySeed,applyFactorySeed,checkBank} from "./factory-image.mjs";
const [emu,stock,seedPath,scratch,diagnostics]=process.argv.slice(2);
assert(emu&&stock&&seedPath&&scratch&&diagnostics);
const dir=resolve(scratch)+"/";
mkdirSync(dir,{recursive:true});mkdirSync(diagnostics,{recursive:true});
const load=p=>new Uint8Array(readFileSync(p));
const read=n=>load(dir+n);
const save=(n,bytes)=>writeFileSync(dir+n,bytes);
const archive=async bytes=>deviceArchive({bytes,jedec:0x856014,sha256:await sha256hex(bytes)});
await officialImage(load(stock),20);assert.equal(productOf(load(stock)),"BlackBox_020");
const root="build/m12-unified",manifest=JSON.parse(readFileSync(join(root,"manifest.json")));
const entry=manifest.packages.find(p=>p.profile==="Legacy");
assert.equal(manifest.product,"DREAMOS");assert.equal(manifest.version,"0.5.1");
const final=resolve(root,entry.file);
const pkg=await verifyPackage(load(final),entry);
const seed=packFactorySeed(load(seedPath));
save("factory-seed.bin",seed);
const build={...pkg,profile:"Legacy",llfxAbi:"1.6",version:manifest.version,build:manifest.build,firmwareBrand:"DREAMOS",factorySeed:raw=>applyFactorySeed(raw,seed)};
const id=currentService(lib6Factory),service=await serviceImage(load("web/"+revisionPaths[id]),id);
const {stage,handoff}=guest(emu,stock,dir,true,0x856014);
await stage("BlackBox_020",{firmware:stock,stock_probe:dir+"stock"});
await stage("BlackBox_020",{firmware:stock,flash_in:dir+"stock",stock_probe:dir+"staged"},service,0xe0000000);
const before=await archive(read("staged"));
const plan=await migrationPlan(before,before,service,build,true);
checkBank(plan.target);
const partial=read("staged");partial.set(plan.transfer.subarray(0x100420,0x100440),0xbcd00);
assert((await migrationPlan(before,await archive(partial),service,build,true)).resume);
await stage(id,{firmware:stock,flash_in:dir+"staged",stock_probe:dir+"installed",ram_service:handoff("staged",0xbcf00,service)},plan.transfer,0xf0000000);
assert.deepEqual(read("installed"),plan.target);
await stage("BlackBox_976",{firmware:final,flash_in:dir+"installed",stock_probe:dir+"boot"});
const boot=read("boot");verifyTransition(boot,plan,"LIB6");checkBank(boot);
writeFileSync(join(diagnostics,"factory-report.json"),JSON.stringify({passed:true,source:"BlackBox_020",product:"DREAMOS",version:manifest.version,build:manifest.build,seedHash:await sha256hex(seed),modules:6,presets:9,physicalTested:false},null,2)+"\n");
console.log("PASS direct stock V20 -> DREAMOS with factory bank and independent USB identity");
