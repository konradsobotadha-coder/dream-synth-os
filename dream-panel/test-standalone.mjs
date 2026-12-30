import assert from 'node:assert/strict';
import {readFileSync as read} from 'node:fs';
import {loadBuild,defaultVersion} from '../web/catalog.js';
import {seedDreamFactory} from '../web/dream-factory.js';
import {readLibrary,presetFile} from '../web/lib6.js';
import {encodeDreamPreset,decodeDreamPreset,dreamValues,verifyDreamModules} from '../web/dream-preset.js';
import {llpCRC} from '../web/dev-preset.js';
globalThis.fetch=async path=>new Response(read(new URL(path,new URL('../web/',import.meta.url))));
assert.equal(defaultVersion,'0.9.6-dream.0.7.0');
const deferred=await loadBuild(defaultVersion,null);
const raw=new Uint8Array(1048576).fill(255);
const protectedSectors=[0,1,2,3,163,165,186,187,188,189,190,223,230,238,239,253,254,255];
for(const s of protectedSectors)raw[s*4096+47]=s;
for(const modern of [false,true]){
  const b=await deferred.packageFor(modern);
  assert.equal(b.profile,modern?'Modern':'Legacy');
  assert.equal(b.product,modern?'BlackBox_977':'BlackBox_976');
  assert.equal(b.displayLabel,'Dream Synth OS 0.7.0-alpha');
  const target=seedDreamFactory(raw,b.factoryKit);const lib=readLibrary(target,'LIB6');
  assert.equal(lib.files.size,11);assert.equal(lib.banks[1].positions.filter(Boolean).length,16);assert.equal(lib.active,2);
  for(const s of protectedSectors)assert.deepEqual(target.slice(s*4096,(s+1)*4096),raw.slice(s*4096,(s+1)*4096));
}
// Verify actual authenticated LLFX layout, all thirteen factory DSP presets and malformed input.
const {images,positions}=deferred.factoryKit;
const source=JSON.parse(read(new URL('../web/firmware/'+defaultVersion+'/factory.json',import.meta.url)));
const installed=source.modules.map(({id,version})=>({id,version}));
for(let i=0;i<13;i++){
 const file=presetFile(positions[i]),obj=decodeDreamPreset(file,images,installed);
 const saved=encodeDreamPreset(obj,source.presets[i].name,images,installed);
 assert.deepEqual(saved,file);
}
const obj=decodeDreamPreset(presetFile(positions[0]),images,installed);
const values=obj.values.slice();
values[17]=1;values[27]=100;values[28]=4;values[29]=63;values[30]=1;values[31]=1;values[32]=67;
const custom={...obj,values};
const compiled=encodeDreamPreset(custom,'CUSTOM',images,installed);
assert.deepEqual(decodeDreamPreset(compiled,images,installed),custom);
assert.throws(()=>encodeDreamPreset(custom,'CUSTOM',images,installed.filter(e=>e.id!==0x4257465a)),/module missing/);
assert.throws(()=>encodeDreamPreset({...custom,values:values.map((v,i)=>i===28?5:v)},'CUSTOM',images,installed),/invalid DSP/);
assert.throws(()=>decodeDreamPreset(presetFile(positions[13]),images,installed),/not a Dream synth/);
const reader=(mutate=false)=>e=>async offset=>{
 const b=images.get(e.id),part=new Uint8Array(2+Math.min(128,b.length-offset));
 part.set([b.length&255,b.length>>8]);part.set(b.subarray(offset,offset+128),2);
 if(mutate&&offset===0)part[2]^=1;
 return part;
};
await verifyDreamModules(custom,images,installed,reader());
await assert.rejects(verifyDreamModules(custom,images,installed,reader(true)),/differs from verified/);
const corrupt=compiled.slice();corrupt[45]^=1;assert.throws(()=>decodeDreamPreset(corrupt,images,installed));
const bypass=compiled.slice();bypass[424]&=~1;new DataView(bypass.buffer).setUint32(bypass.length-4,llpCRC(bypass),true);
assert.throws(()=>decodeDreamPreset(bypass,images,installed),/scene bypass/);
assert.deepEqual(dreamValues({...obj,format:'DreamSynth-5',values:obj.values.slice(0,27)}),obj.values);
console.log('PASS: real LLFX/full preset parity for all thirteen factory presets, extreme custom values, schema, CRC, dependencies and scene rejection');
const fetchGood=globalThis.fetch;globalThis.fetch=async path=>{
 const res=await fetchGood(path);if(String(path).endsWith('/factory.json')){const b=new Uint8Array(await res.arrayBuffer());b[0]^=1;return new Response(b);}return res;
};await assert.rejects(loadBuild(defaultVersion,null),/SHA-256 mismatch/);
console.log('PASS: both OTA profiles, deferred profile selection, authenticated 11-module/16-preset factory library, protected sectors and corrupt-kit rejection');
