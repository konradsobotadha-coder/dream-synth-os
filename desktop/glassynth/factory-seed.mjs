// SPDX-License-Identifier: GPL-3.0-only
// Offline-only factory provisioning. No USB, flash write or device access.
import {checkModule} from "../../web/module-library.js";
import {compileDevPreset} from "../../web/dev-preset.js";
import {factoryLibrary,readLibrary,encodeLibrary,upgradeLLP,checkMigrationResources} from "../../web/lib6.js";
const word=(a,i)=>new DataView(a.buffer,a.byteOffset,a.byteLength).getUint32(i,true);
function reject(ok,msg){if(!ok)throw new Error(msg);}
export function seedFactory(raw,images,specs,name="DREAM SYNTH"){
  reject(raw instanceof Uint8Array&&raw.length===1048576,"Expected offline 1 MiB image");
  reject(images instanceof Map&&images.size>0&&images.size<=24,"Invalid effect inventory");
  reject(Array.isArray(specs)&&specs.length>0&&specs.length<=40,"Invalid preset inventory");
  reject(/^[ -~]{1,15}$/.test(name),"Invalid bank name");
  // Start with exact upstream stock factory initialization. No app image or SPL changes.
  const clean=factoryLibrary(raw,true),files=new Map();
  for(const [id,file] of images){
    const checked=checkModule(file);
    reject(checked.id===id&&word(file,12)===id,"Module ID mismatch");
    const entry=new Uint8Array(20);
    entry.set(file.slice(12,20));entry.set(file.slice(-4),12);
    entry[16]=file.length&255;entry[17]=file.length>>8;
    files.set("0/"+id,{file,entry,i:files.size});
  }
  const positions=Array(40).fill(null);
  specs.forEach((s,i)=>{positions[i]=upgradeLLP(compileDevPreset(s,images)).slice(8,-4);});
  const logical={files,active:2,banks:[{uid:1,index:0,name:"DEFAULT",positions:Array(40).fill(null),selected:40},{uid:2,index:1,name,positions,selected:0}],work:null};
  reject(checkMigrationResources(logical,"1.6").length===0,"Preset dependency missing");
  const encoded=encodeLibrary(clean,logical,"LIB6",2,true);
  const readback=readLibrary(encoded.target,"LIB6");
  reject(readback.files.size===images.size&&readback.banks[1].positions.filter(Boolean).length===specs.length,"Readback mismatch");
  return encoded;
}
export function dreamFactorySpec(manifest,synth,optional=[]){
  const id=Number(manifest.id);
  const meta=checkModule(synth);
  reject(id===0x4753594e&&meta.id===id&&meta.version===manifest.version&&synth[32]===manifest.parameters.length,"Wrong Dream Synth package");
  const images=new Map([[id,synth]]);
  const extras=optional.map(file=>{
    const checked=checkModule(file);
    reject(!images.has(checked.id),"Duplicate module ID");images.set(checked.id,file);
    return {id:checked.id,version:checked.version,scenes:""};
  });
  const specs=manifest.micro_presets.map(row=>({format:1,name:row.name,chain:[
    {id,version:manifest.version,values:Object.fromEntries(row.values.map((v,i)=>[i,v]))},...extras]}));
  return {images,specs};
}
