import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
import {pathToFileURL} from 'node:url';
import {resolve} from 'node:path';
import {createHash} from 'node:crypto';
const root=resolve(process.argv[2]??'.','web');
const {moduleCatalog,isDreamModule,DREAM_MODULE_IDS}=await import(pathToFileURL(root+'/module-library.js'));
const kit=JSON.parse(await readFile(root+'/firmware/0.9.6-dream.0.9.2-beta/factory.json'));
const catalog=JSON.parse(await readFile(root+'/modules/catalog.json'));
assert.equal(catalog.modules.length,9);
assert.deepEqual([...DREAM_MODULE_IDS].sort((a,b)=>a-b),kit.modules.map(m=>m.id).sort((a,b)=>a-b));
for(const m of catalog.modules){
 assert.equal(m.origin,'DREAM');assert.ok(isDreamModule(m));
 assert.equal(createHash('sha256').update(await readFile(root+'/modules/'+m.file)).digest('hex'),m.sha256);
 assert.equal(m.sha256,kit.modules.find(k=>k.id===m.id).sha256);
}
const old=JSON.parse(JSON.stringify(catalog.modules[0]));old.id=0x43414231;old.origin='COMPUTE';old.name='CAB IR';
const previousFetch=globalThis.fetch; globalThis.fetch=async()=>new Response(JSON.stringify({...catalog,modules:[...catalog.modules,old]}));
try {for(const legacy of [false,true]) assert.deepEqual((await moduleCatalog(undefined,legacy)).map(m=>m.id).sort((a,b)=>a-b),[...DREAM_MODULE_IDS].sort((a,b)=>a-b));} finally {globalThis.fetch=previousFetch;}
console.log('PASS: 9 authenticated Dream modules, no inherited modules in normal or legacy catalog path');
