// SPDX-License-Identifier: GPL-3.0-only
// Strict DSP-only transfer between DreamSynth-6 and the four native blocks.
import {compileDevPreset} from './dev-preset.js';
import {upgradeLLP} from './lib6.js';
const range=(start,end)=>Array.from({length:end-start},(_,i)=>start+i);
const maxima=[...Array(9).fill(100),1,100,100,100,1,100,100,100,1,1,100,100,100,100,100,100,1,100,100,4,63,1];
const oldDefaults=[0,28,52,43,50,70,50,1,50], newDefaults=[0,0,0,0];
const pad=0x42575044,harmonic=0x42574853;
const synths=[pad,harmonic,0x44530001,0x44530002,0x44530003,0x44530004];
const fail=msg=>{throw Error('Dream preset: '+msg);};
const ensure=(ok,msg)=>{if(!ok)fail(msg);};
const view=b=>new DataView(b.buffer,b.byteOffset,b.byteLength);
const chain=mode=>[
  [synths[mode],[...range(0,9),...range(22,30)]],
  [0x42574348,[9,10,11,12,30]],
  [0x4257444c,range(18,22)],[0x42575256,range(13,17)]
];
export function dreamValues(obj) {
  ensure(obj && obj.module==='42575044' && Array.isArray(obj.values),'unsupported desktop preset');
  let v=obj.values.slice();
  if(obj.format==='DreamBowed-3'&&v.length===17)v.push(0,...oldDefaults,...newDefaults);
  else if(obj.format==='DreamSynth-4'&&v.length===18)v.push(...oldDefaults,...newDefaults);
  else if(obj.format==='DreamSynth-5'&&v.length===27)v.push(...newDefaults);
  else if((obj.format==='DreamSynth-6'||obj.format==='DreamSynth-7')&&v.length===33)v=v.slice(0,31);
  else ensure(obj.format==='DreamSynth-8','unsupported schema');
  ensure(v.length===31&&v.every((x,i)=>Number.isInteger(x)&&x>=0&&x<=(i===17&&(obj.format==="DreamSynth-7"||obj.format==="DreamSynth-8")?5:maxima[i])),'invalid DSP controls');
  return v;
}
function descriptor(images,id,indices,installed) {
  const b=images.get(id);
  ensure(b&&b[6]===4&&(b[4]===1||b[4]===2)&&b[33]===1&&b[32]===indices.length,'unsupported native layout');
  const version=view(b).getUint32(16,true);
  if(installed)ensure(installed.some(e=>e.id===id&&e.version===version&&!e.damaged&&!e.incompatible),
    'required matching module missing, damaged or incompatible: '+id.toString(16));
  return {b,version};
}
export function encodeDreamPreset(obj,name,images,installed) {
  const v=dreamValues(obj);
  const blocks=chain(v[17]).map(([id,indices])=>{
    const {version}=descriptor(images,id,indices,installed);
    return {id,version,values:Object.fromEntries(indices.map((index,i)=>[i,v[index]]))};
  });
  return upgradeLLP(compileDevPreset({format:1,name,limit:images.has(synths[2])?90:80,chain:blocks},images));
}
export function decodeDreamPreset(file,images,installed) {
  const p=upgradeLLP(file).subarray(8,-4),d=view(p);
  const first=d.getUint32(32,true);
  ensure(synths.includes(first),'not a Dream synth chain');
  ensure(!p[425]&&p[424]<4,'parallel routing is not transferable');
  for(let i=0;i<4;i++)ensure(d.getUint16(416+2*i,true)===15,'scene bypass differs from the desktop chain');
  const v=Array(31).fill(0);v[17]=synths.indexOf(first);
  const blocks=chain(v[17]);
  for(let i=0;i<16;i++){
    const at=32+24*i,id=d.getUint32(at,true);
    if(i>=blocks.length){ensure(!id,'additional native effects are not transferable');continue;}
    const [expected,indices]=blocks[i];
    ensure(id===expected,'native chain order does not match the desktop');
    const {b}=descriptor(images,id,indices,installed);
    ensure(p[at+20]===indices.length&&p[at+22]===80&&p[at+23]===52,'unsupported native snapshot');
    for(let j=0;j<indices.length;j++){
      const off=68+24*j,offset=b[off+20]|((b[off+21]&224)<<3),width=b[off+21]&31;
      ensure(width>0&&width<=16&&offset+width<=128,'invalid packed field');
      let n=0;
      for(let bit=0;bit<width;bit++)n|=((p[at+4+((offset+bit)>>3)]>>((offset+bit)&7))&1)<<bit;
      v[indices[j]]=n;
    }
  }
  const obj={format:'DreamSynth-8',module:'42575044',values:v};
  const reference=encodeDreamPreset(obj,'CHECK',images,installed).subarray(8,-4);
  for(let i=0;i<4;i++){
    const at=32+24*i;
    ensure(p.subarray(at+4,at+20).every((x,j)=>x===reference[at+4+j]),'unknown snapshot bits');
  }
  return obj;
}

// Read only the four referenced modules, with generation-checked resource reads.
// A reused ID/version is insufficient: compare the full installed package.
export async function verifyDreamModules(obj,images,installed,reader) {
  const v=dreamValues(obj);
  for(const [id,indices] of chain(v[17])){
    const {b,version}=descriptor(images,id,indices,installed);
    const e=installed.find(x=>x.id===id&&x.version===version&&!x.damaged&&!x.incompatible);
    const read=reader({...e,kind:'fx'});
    for(let offset=0;offset<b.length;offset+=128){
      const part=await read(offset),len=Math.min(128,b.length-offset);
      ensure(part.length===len+2 && part[0]+256*part[1]===b.length &&
        part.subarray(2).every((x,i)=>x===b[offset+i]),'installed module differs from verified factory package: '+id.toString(16));
    }
  }
}
