import assert from 'node:assert/strict';
import {readFileSync as read} from 'node:fs';
import {loadBuild,defaultVersion} from '../web/catalog.js';
import {seedDreamFactory} from '../web/dream-factory.js';
import {readLibrary} from '../web/lib6.js';
globalThis.fetch=async path=>new Response(read(new URL(path,new URL('../web/',import.meta.url))));
assert.equal(defaultVersion,'0.9.6-dream.0.6.0');
const deferred=await loadBuild(defaultVersion,null);
const raw=new Uint8Array(1048576).fill(255);
const protectedSectors=[0,1,2,3,163,165,186,187,188,189,190,223,230,238,239,253,254,255];
for(const s of protectedSectors)raw[s*4096+47]=s;
for(const modern of [false,true]){
  const b=await deferred.packageFor(modern);
  assert.equal(b.profile,modern?'Modern':'Legacy');
  assert.equal(b.product,modern?'BlackBox_977':'BlackBox_976');
  assert.equal(b.displayLabel,'Dream Synth OS 0.6.0-alpha');
  const target=seedDreamFactory(raw,b.factoryKit);const lib=readLibrary(target,'LIB6');
  assert.equal(lib.files.size,7);assert.equal(lib.banks[1].positions.filter(Boolean).length,12);assert.equal(lib.active,2);
  for(const s of protectedSectors)assert.deepEqual(target.slice(s*4096,(s+1)*4096),raw.slice(s*4096,(s+1)*4096));
}
const fetchGood=globalThis.fetch;globalThis.fetch=async path=>{
 const res=await fetchGood(path);if(String(path).endsWith('/factory.json')){const b=new Uint8Array(await res.arrayBuffer());b[0]^=1;return new Response(b);}return res;
};await assert.rejects(loadBuild(defaultVersion,null),/SHA-256 mismatch/);
console.log('PASS: both OTA profiles, deferred profile selection, authenticated 7-module/12-preset factory library, protected sectors and corrupt-kit rejection');
