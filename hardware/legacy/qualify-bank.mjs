// SPDX-License-Identifier: GPL-3.0-only
// Run inside the exact upstream checkout. Synthetic NOR only; never reads USB,
// a real backup, or writes an installable firmware image.
import assert from "node:assert/strict";
import {readFileSync as read, writeFileSync as write, mkdirSync} from "node:fs";
import {resolve} from "node:path";
import {seedFactory} from "../../desktop/glassynth/factory-seed.mjs";
import {checkModule} from "../../web/module-library.js";
import {compileDevPreset} from "../../web/dev-preset.js";
import {readLibrary,upgradeLLP,pages6} from "../../web/lib6.js";
import {makeLLB,parseLLB} from "../../web/preset-banks.js";
import {inspect,makePack,parsePack} from "../../web/sound-pack.js";
import {sha256hex} from "../../web/pxpkg.js";
import {overlayFixture} from "./overlay-fixture.mjs";

const [presetFile,out,physicalInput,physicalOutput,packOutput]=process.argv.slice(2);
assert(presetFile && out,"Usage: node qualify-bank.mjs presets.json diagnostics");
mkdirSync(out,{recursive:true});
const rows=JSON.parse(read(presetFile));
const names=["DP LEAD","DP RHYTHM","CANDY LEAD","HARMONIC SYNTH","BOWED SWELL PAD","BODY STRINGS","GLASS STRINGS","REED SYNTH","VELVET PAD"];
assert.equal(rows.length,names.length);
const ranges={
  pad:[0,1,2,3,4,5,6,7,8,22,23,24,25,26,27,28,29],
  harmonic:[0,1,2,3,4,5,6,7,8,22,23,24,25,26,27,28,29],
  freeze:[31,32], chorus:[9,10,11,12,30], delay:[18,19,20,21], reverb:[13,14,15,16]
};
const images=new Map(), meta={};
for(const key of Object.keys(ranges)){
  const manifest=JSON.parse(read("modules/pedal-effects/bowed-"+key+".json"));
  const file=resolve("build/modules/pedal-effects/bowed-"+key+".llfx");
  const bytes=new Uint8Array(read(file)),checked=checkModule(bytes);
  const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
  const state=v.getUint16(26,true)+65536*v.getUint16(38,true);
  assert.equal(checked.id,Number(manifest.id)); assert.equal(checked.version,manifest.version);
  assert.equal(bytes[32],ranges[key].length); assert.equal(state,manifest.state_bytes);
  assert(!images.has(checked.id)); images.set(checked.id,bytes);
  meta[key]={manifest,file,id:checked.id,version:checked.version,state,bytes:bytes.length};
}
const specs=[], scenarios=[], reports=[];
for(const [i,row] of rows.entries()){
  assert.equal(row.length,33); assert([0,1].includes(row[17]));
  const keys=[row[17]?"harmonic":"pad","freeze","chorus","delay","reverb"];
  const used=keys.flatMap(k=>ranges[k]).sort((a,b)=>a-b);
  assert.deepEqual(used,Array.from({length:33},(_,n)=>n).filter(n=>n!==17));
  const spec={format:1,name:names[i],dma:32,chain:keys.map(key=>{
    const m=meta[key],values=ranges[key].map(n=>row[n]);
    const reference=m.manifest.micro_presets?.find(x=>x.name===names[i]);
    if(key!=="freeze")assert.deepEqual(values,reference?.values,"Desktop/native preset drift: "+names[i]+"/"+key);
    return {id:m.id,version:m.version,values:Object.fromEntries(values.map((v,n)=>[n,v]))};
  })};
  specs.push(spec);
  reports.push({name:names[i],mode:keys[0],stateBytes:keys.reduce((s,k)=>s+meta[k].state,0),
    noFreezeStateBytes:keys.filter(k=>k!=="freeze").reduce((s,k)=>s+meta[k].state,0)});
  // Strict simulator scenarios use the same raw coordinates, not default micro presets.
  for(const full of [true,false]){
    const selected=keys.filter(k=>full||k!=="freeze");
    const params=Object.fromEntries(selected.map((key,idx)=>[idx,Object.fromEntries(
      ranges[key].map((n,j)=>[meta[key].manifest.parameters[j].name,row[n]]))]));
    scenarios.push({name:"p"+i+(full?"-full":"-no-freeze"),preset:names[i],full,
      scenario:{dma:32,modules:selected.map(k=>meta[k].file),parameters:params,
        require_execution:selected.map(k=>"bowed-"+k+".llfx"),
        events:[{frame:128,expect:{"fx_live.enabled":(1<<selected.length)-1,"llp_missing":0}}]}});
  }
}
const raw=new Uint8Array(1048576).fill(255);
// Mark known protected sectors, using only synthetic bytes.
const protectedSectors=[0,1,2,3,163,165,186,187,188,189,190,223,230,238,239,253,254,255];
for(const s of protectedSectors)raw[s*4096+47]=s;
console.log("Qualifying blank synthetic LIB6 library");
const result=seedFactory(raw,images,specs);
const readback=readLibrary(result.target,"LIB6"), bank=readback.banks[1];
assert.equal(bank.name,"DREAM SYNTH");assert.equal(readback.active,2);
assert.equal(readback.files.size,6);assert.equal(bank.positions.filter(Boolean).length,9);
for(const [i,spec] of specs.entries())
  assert.deepEqual(bank.positions[i],upgradeLLP(compileDevPreset(spec,images)).slice(8,-4));
for(const [id,file] of images)assert.deepEqual(readback.files.get("0/"+id).file,file);
for(const s of protectedSectors)
  assert.deepEqual(result.target.slice(s*4096,(s+1)*4096),raw.slice(s*4096,(s+1)*4096));
assert(result.free>0);
const llb=await makeLLB(bank.name,bank.positions);
assert.deepEqual((await parseLLB(llb)).positions,bank.positions);
const items=[];
for(const bytes of images.values())items.push(await inspect("llfx",bytes));
items.push(await inspect("bank",new TextEncoder().encode(JSON.stringify(llb))));
const pack=new Uint8Array(await (await makePack(items)).arrayBuffer());
const parsed=await parsePack(pack);
assert.equal(parsed.length,7);
assert.equal(parsed.filter(x=>x.kind==="bank").length,1);
let physicalFixtureSeeded=false;
assert.equal(Boolean(physicalInput),Boolean(physicalOutput));
if(physicalInput){
  // Inputs and outputs are emulator-generated fixtures only, in runner temp.
  console.log("Overlaying qualified LIB6 sectors and synthetic journal onto emulator NOR");
  const base=new Uint8Array(read(physicalInput));
  // Do not call factoryLibrary(base): its migration encoder erases LIB5
  // pages, including sectors occupied by the Legacy application.
  const seeded=overlayFixture(base,result.target,pages6,protectedSectors);
  const physicalBank=readLibrary(seeded,"LIB6");
  assert.equal(physicalBank.active,2);
  assert.deepEqual(physicalBank.banks[1].positions,bank.positions);
  for(const [id,file] of images)assert.deepEqual(physicalBank.files.get("0/"+id).file,file);
  write(physicalOutput,seeded);
  console.log("Emulator NOR library readback verified; application and non-LIB6 sectors preserved");
  physicalFixtureSeeded=true;
}
const report={physicalFixtureSeeded,dmaFrames:32,qualification:"synthetic-library-only",moduleCount:images.size,presetCount:specs.length,
  libraryPages:pages6.length,requiredPages:result.required,freePages:result.free,
  packBytes:pack.length,packSHA256:await sha256hex(pack),protectedSectors:protectedSectors.length,
  modules:Object.entries(meta).map(([name,m])=>({name,id:m.id,version:m.version,stateBytes:m.state,fileBytes:m.bytes})),
  presets:reports,flashAuthorized:false};
write(out+"/bank-report.json",JSON.stringify(report,null,2)+"\n");
write(out+"/scenarios.json",JSON.stringify(scenarios,null,2)+"\n");
// Retain the verified pack only in CI scratch for the gated installer build.
if(packOutput)write(packOutput,pack);
// Do not publish the synthetic NOR or stand-alone raw native images.
console.log(JSON.stringify(report,null,2));
