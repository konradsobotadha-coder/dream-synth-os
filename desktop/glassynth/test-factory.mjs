// SPDX-License-Identifier: GPL-3.0-only
// Test with real upstream LLFX fixture if Dream Synth cross-build is unavailable.
import assert from "node:assert/strict";
import {readFileSync as read} from "node:fs";
import {seedFactory,dreamFactorySpec} from "./factory-seed.mjs";
import {checkModule} from "../../web/module-library.js";
import {readLibrary,pages6} from "../../web/lib6.js";
const argv=process.argv.slice(2);
const manifest=JSON.parse(read("modules/pedal-effects/glassynth.json"));
const raw=new Uint8Array(1048576).fill(255);
for(const s of [0,1,2,3,163,165,186,187,188,189,190,223,230,238,239,253,254,255])raw[s*4096+47]=s;
let images,specs;
if(argv.length){({images,specs}=dreamFactorySpec(manifest,new Uint8Array(read(argv[0]))));}
else{
 const m=JSON.parse(read("web/basic/manifest.json")).modules[0];
 const file=new Uint8Array(read("web/basic/"+m.file)),meta=checkModule(file);
 images=new Map([[meta.id,file]]);
 specs=["TEST LEAD","TEST RHYTHM","TEST CANDY"].map(name=>({format:1,name,chain:[{id:meta.id,version:meta.version}]}));
}
const result=seedFactory(raw,images,specs);
const readback=readLibrary(result.target,"LIB6");
assert.equal(readback.files.size,images.size);
assert.equal(readback.banks[1].name,"DREAM SYNTH");
assert.equal(readback.banks[1].selected,0);
assert.equal(readback.banks[1].positions.filter(Boolean).length,3);
for(const s of [0,1,2,3,163,165,186,187,188,189,190,223,230,238,239,253,254,255]){
 assert.deepEqual(result.target.slice(s*4096,(s+1)*4096),raw.slice(s*4096,(s+1)*4096));
}
assert.throws(()=>seedFactory(raw,new Map([[1,new Uint8Array(80)]]),specs));
console.log("PASS: offline stock library seed, 3 presets, readback, protected regions; "+(argv.length?"native Dream Synth package":"upstream LLFX fixture only")+"; free pages "+result.free);
