import assert from "node:assert/strict";
import {readFileSync as read} from "node:fs";
import {loadBuild,defaultVersion} from "../web/catalog.js";
import {presetFile} from "../web/lib6.js";
import {decodeDreamPreset} from "../web/dream-preset.js";
import {syncRequest} from "../web/dream-sync.js";
globalThis.fetch=async p=>new Response(read(new URL(p,new URL("../web/",import.meta.url))));
const {factoryKit}=await loadBuild(defaultVersion,null), {images,positions}=factoryKit;
const source=JSON.parse(read(new URL("../web/firmware/"+defaultVersion+"/factory.json",import.meta.url)));
const installed=source.modules.map(({id,version})=>({id,version}));
let bank=100,writes=0,files=Array(40).fill(null),names=Array(40).fill(null);
let changed=false,corrupt=false,expireRequest=null;
const api={
 session:"test-session",firmware:defaultVersion,
 snapshot:async()=>({bank,names:names.slice()}),
 context:async()=>({images,installed}),
 resource:e=>async off=>{
  const b=images.get(e.id),part=new Uint8Array(2+Math.min(128,b.length-off));
  part.set([b.length&255,b.length>>8]);part.set(b.subarray(off,off+128),2);return part;
 },
 read:async(slot,rev)=>{assert.equal(rev,bank);return files[slot];},
 validate:async()=>{if(changed)++bank;if(expireRequest)expireRequest.expiresAt=Date.now()-1;},
 write:async(slot,rev,bytes)=>{assert.equal(rev,bank);writes++;files[slot]=corrupt?presetFile(positions[0]):bytes;names[slot]="TEST";bank++;}
};
const list=await syncRequest({op:"list",expiresAt:Date.now()+45000},api);assert.equal(list.names.length,40);
for(let i=0;i<13;i++){
 const preset=decodeDreamPreset(presetFile(positions[i]),images,installed);
 const req={op:"write",expiresAt:Date.now()+45000,session:api.session,bank,slot:i,expectedName:null,name:"TEST",preset,confirm:true};
 const saved=await syncRequest(req,api);assert.equal(saved.verified,true);
 const got=await syncRequest({op:"read",expiresAt:Date.now()+45000,session:api.session,bank,slot:i,expectedName:"TEST"},api);
 assert.deepEqual(got.preset,preset);
}
assert.equal(writes,13);
const req={op:"write",expiresAt:Date.now()+45000,session:api.session,bank,slot:0,expectedName:"TEST",name:"TEST",preset:decodeDreamPreset(presetFile(positions[4]),images,installed),confirm:true};
for(const [patch,re] of [
 [{session:"other"},/changed/],[{bank:bank-1},/changed/],[{slot:40},/Invalid slot/],[{expectedName:null},/Slot changed/],
 [{expiresAt:Date.now()-1},/expired/],[{confirm:false},/confirmation/],[{name:"too long preset name"},/Name must/],[{preset:{format:"unknown"}},/unsupported/]
]) await assert.rejects(syncRequest({...req,...patch},api),re);
assert.equal(writes,13);
changed=true;await assert.rejects(syncRequest(req,api),/Bank changed during verification/);changed=false;
assert.equal(writes,13);
expireRequest={...req,bank};await assert.rejects(syncRequest(expireRequest,api),/expired/);expireRequest=null;assert.equal(writes,13);
corrupt=true;await assert.rejects(syncRequest({...req,bank},api),/read-back differs/);assert.equal(writes,14);
console.log("PASS: thirteen real Dream presets both directions, explicit overwrite, stale bank/device, invalid data, race, post-write mismatch.");
