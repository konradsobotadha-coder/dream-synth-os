// SPDX-License-Identifier: GPL-3.0-only
// Restore only verified Dream factory content. Never replace user presets or modules.
import {installedEffects,resourceReader,presetBank,readPreset,writePreset,upload,validatePreset,editorState,editorEdit,edit} from './llfx.js?v=editor-081';
import {readBanks} from './preset-banks.js';
import {presetFile} from './lib6.js';
import {checkModule} from './module-library.js?v=ui-081';
const same=(a,b)=>a?.length===b?.length && a.every((v,i)=>v===b[i]);
const need=(ok,text)=>{if(!ok)throw Error('Factory presets: '+text);};
async function readModule(link,row){
  const read=resourceReader(link,row);let file;
  for(let off=0;!file||off<file.length;off+=128){
    const b=await read(off),size=b[0]+256*b[1];
    if(!file){need(size>=68&&size<=65534,'invalid module length');file=new Uint8Array(size);}
    need(size===file.length&&b.length===2+Math.min(128,size-off),'incomplete module read-back');file.set(b.subarray(2),off);
  }
  return file;
}
const deviceAPI=link=>({banks:()=>readBanks(link),directory:()=>presetBank(link),modules:()=>installedEffects(link),readModule:r=>readModule(link,r),install:b=>upload(link,b,1,false,true),read:(s,g)=>readPreset(link,s,g),write:(s,g,b)=>writePreset(link,s,g,b),validate:b=>validatePreset(link,b),state:()=>editorState(link),recall:rev=>editorEdit(link,rev,edit.load,[0])});
// auto=true means an ordinary firmware update; existing banks are never touched.
export async function provisionDreamFactory(link,kit,status=()=>{}, {auto=false,api=deviceAPI(link)}={}){
  need(kit?.images?.size&&kit.positions?.[0],'missing authenticated factory kit');
  const desired=kit.positions.map(p=>p&&presetFile(p));
  const banks=await api.banks();
  need(banks[0]?.uid===1&&banks[0].wide,'first bank unavailable');
  if(auto&&banks.some(b=>b.count))return {skipped:true};
  need(banks[0].active===0&&!banks.slice(1).some(b=>b.count),'select an empty first bank; user banks were not modified');
  const state=await api.state();
  need(!banks[0].dirty && !(state.active===255&&state.ids.some(Boolean)),'unsaved working sound; save it first');
  let dir=await api.directory();
  // Preflight every occupied slot and conflicting module before making any change.
  for(const s of dir.occupied){need(desired[s-1]&&same(await api.read(s,dir.generation),desired[s-1]),'user preset in slot '+s+'; no data overwritten');}
  const entries=await api.modules(),missing=[];
  for(const [id,file] of kit.images){
    const meta=checkModule(file),row=entries.find(e=>e.id===id);
    if(!row){missing.push([id,file]);continue;}
    need(row.version===meta.version&&!row.damaged&&!row.incompatible&&same(await api.readModule(row),file),'existing module differs: '+row.name+'; no data overwritten');
  }
  for(const [i,[id,file]] of missing.entries()){
    status('Installing factory module '+(i+1)+' / '+missing.length);
    await api.install(file);
    const row=(await api.modules()).find(e=>e.id===id);
    need(row&&!row.damaged&&!row.incompatible&&same(await api.readModule(row),file),'module read-back failed');
  }
  for(let i=0;i<desired.length;i++)if(desired[i]){
    const s=i+1;dir=await api.directory();
    if(dir.occupied.includes(s)){need(same(await api.read(s,dir.generation),desired[i]),'slot changed; stopped without overwriting');continue;}
    status('Saving factory preset '+s+' / '+desired.filter(Boolean).length);
    await api.validate(desired[i]);
    // validation may park/restart audio; recheck the selected bank and generation.
    const b=await api.banks();need(b[0].active===0&&b[0].uid===1,'bank changed; stopped');
    const fresh=await api.directory();need(fresh.generation===dir.generation&&!fresh.occupied.includes(s),'preset bank changed; stopped');
    await api.write(s,fresh.generation,desired[i]);
    dir=await api.directory();need(dir.occupied.includes(s)&&same(await api.read(s,dir.generation),desired[i]),'preset read-back failed: '+s);
  }
  dir=await api.directory();const expected=desired.flatMap((p,i)=>p?[i+1]:[]);
  need(same(dir.occupied,expected),'factory bank incomplete');
  for(const s of expected)need(same(await api.read(s,dir.generation),desired[s-1]),'final preset verification failed: '+s);
  status('Loading the first factory preset');
  await api.recall((await api.state()).rev);
  const after=await api.state(),final=await api.directory();
  need(after.active===0&&final.active===1&&after.dma>0&&!after.missing&&after.ids.some(Boolean),'preset saved but could not be activated; reconnect and retry');
  status('Factory presets installed and first preset loaded.');
  return {installed:missing.length,presets:expected.length,active:0};
}
