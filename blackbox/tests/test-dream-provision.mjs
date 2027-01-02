import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
import {pathToFileURL} from 'node:url';
import {resolve} from 'node:path';
import {createHash} from 'node:crypto';
const root=resolve(process.argv[2]??'.','web');
const imp=n=>import(pathToFileURL(root+'/'+n));
const {prepareDreamFactory}=await imp('dream-factory.js');
const {provisionDreamFactory}=await imp('dream-provision.js');
const {checkModule}=await imp('module-library.js');
const {presetFile}=await imp('lib6.js');
const raw=await readFile(root+'/firmware/0.9.6-dream.0.9.2-beta/factory.json');
const kit=await prepareDreamFactory(raw,createHash('sha256').update(raw).digest('hex'));
function model({partial=false,foreign=false,badModule=false,changed=false,stopped=false,otherBank=false}={}){
 const modules=new Map(),positions=new Map();let g=11,active=255,writes=0,loads=0,installs=0;
 if(partial) {positions.set(1,presetFile(kit.positions[0]));for(const [id,b] of kit.images)modules.set(id,b);}
 if(foreign) positions.set(1,Uint8Array.of(42));
 if(badModule) {const [id,b]=[...kit.images][0];modules.set(id,b.map((v,i)=>i===70?v^1:v));}
 const api={banks:async()=>[{uid:1,wide:true,active:0,dirty:0,count:positions.size},{uid:otherBank?2:0,count:otherBank?1:0}],directory:async()=>({generation:g,occupied:[...positions.keys()].sort((a,b)=>a-b),active:active===255?null:active+1}),state:async()=>({rev:g,active,missing:0,dma:stopped?0:16,ids:[active===255?0:[...kit.images][0][0]]}),modules:async()=>[...modules].map(([id,b])=>({id,version:kit.images.has(id)?checkModule(kit.images.get(id)).version:1,name:String(id)})),readModule:async row=>modules.get(row.id),install:async b=>{installs++;modules.set(checkModule(b).id,b);},read:async(s,gen)=>{assert.equal(gen,g);return positions.get(s);},validate:async()=>{if(changed)g++;},write:async(s,gen,b)=>{assert.equal(gen,g);assert.ok(!positions.has(s));writes++;positions.set(s,b);g++;},recall:async rev=>{assert.equal(rev,g);loads++;active=0;}};
 return {api,stats:()=>({writes,loads,installs}),positions};
}
for(const partial of [false,true]){const m=model({partial});const result=await provisionDreamFactory(null,kit,()=>{},{api:m.api});assert.equal(result.presets,13);assert.equal(result.active,0);assert.equal(m.stats().writes,partial?12:13);assert.equal(m.stats().installs,partial?0:9);assert.equal(m.stats().loads,1);}
for(const options of [{foreign:true},{badModule:true},{otherBank:true}]){const m=model(options);await assert.rejects(provisionDreamFactory(null,kit,()=>{},{api:m.api}));assert.deepEqual(m.stats(),{writes:0,loads:0,installs:0});}
const old=model({foreign:true});assert.deepEqual(await provisionDreamFactory(null,kit,()=>{},{api:old.api,auto:true}),{skipped:true});assert.equal(old.stats().writes,0);
const changed=model({changed:true});await assert.rejects(provisionDreamFactory(null,kit,()=>{},{api:changed.api}),/bank changed/);assert.equal(changed.stats().writes,0);
const stopped=model({stopped:true});await assert.rejects(provisionDreamFactory(null,kit,()=>{},{api:stopped.api}),/could not be activated/);assert.equal(stopped.stats().writes,13);
console.log('PASS: clean factory install, interrupted repair, user preset/module protection, stale revision, 13 preset readbacks, DSP activation check');
