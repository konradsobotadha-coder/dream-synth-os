// SPDX-License-Identifier: GPL-3.0-only
// Factory kit is authenticated by the standalone release manifest before the USB session.
import {checkModule} from './module-library.js';
import {compileDevPreset} from './dev-preset.js';
import {factoryLibrary,readLibrary,encodeLibrary,upgradeLLP,checkMigrationResources} from './lib6.js';
import {sha256hex} from './pxpkg.js';
const require=(ok,msg)=>{if(!ok)throw Error('Dream factory: '+msg);};
export async function prepareDreamFactory(bytes,digest){
  require(await sha256hex(bytes)===digest,'kit SHA-256 mismatch');
  const kit=JSON.parse(new TextDecoder().decode(bytes));
  require(kit.format===1&&((kit.modules.length===7&&kit.presets.length===12)||(kit.modules.length===11&&kit.presets.length===16)||([9,10].includes(kit.modules.length)&&kit.presets.length===13)),'invalid kit');
  const images=new Map();
  for(const row of kit.modules){
    const file=Uint8Array.from(atob(row.bytes),c=>c.charCodeAt(0)), meta=checkModule(file);
    require(meta.id===row.id&&meta.version===row.version&&!images.has(meta.id)&&await sha256hex(file)===row.sha256,'invalid module');
    images.set(meta.id,file);
  }
  const positions=Array(40).fill(null);
  kit.presets.forEach((s,i)=>{positions[i]=upgradeLLP(compileDevPreset(s,images)).slice(8,-4);});
  return {images,positions};
}
export function seedDreamFactory(raw,kit){
  const clean=factoryLibrary(raw,true),files=new Map();
  for(const [id,file] of kit.images){
    const entry=new Uint8Array(20);
    entry.set(file.slice(12,20));entry.set(file.slice(-4),12);
    entry[16]=file.length&255;entry[17]=file.length>>8;
    files.set('0/'+id,{file,entry,i:files.size});
  }
  const logical={files,active:1,banks:[{uid:1,index:0,name:'DEFAULT',positions:kit.positions,selected:0}],work:null};
  require(checkMigrationResources(logical,'1.6').length===0,'preset dependency missing');
  const encoded=encodeLibrary(clean,logical,'LIB6',1,true), actual=readLibrary(encoded.target,'LIB6');
  require(actual.files.size===kit.images.size&&actual.active===1&&actual.banks.length===1&&actual.banks[0].uid===1&&actual.banks[0].index===0&&actual.banks[0].selected===0&&actual.banks[0].positions.every((p,i)=>p===null?kit.positions[i]===null:kit.positions[i]!==null&&p.length===kit.positions[i].length&&p.every((v,k)=>v===kit.positions[i][k])),'readback mismatch');
  return encoded.target;
}
