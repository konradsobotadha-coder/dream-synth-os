// SPDX-License-Identifier: GPL-3.0-only
// Factory initialization, not an update to an existing COMPUTE library.
import {readLibrary,pages6} from "../../web/lib6.js";
const sector=4096, size=1048576;
const pages=[...pages6,161,162];
const same=(a,b)=>a.length===b.length&&a.every((v,i)=>v===b[i]);
const need=(ok,message)=>{if(!ok)throw Error(message);};
export function packFactorySeed(raw) {
  need(raw instanceof Uint8Array&&raw.length===size,"Invalid seed source");
  checkBank(raw);
  const bytes=new Uint8Array(pages.length*sector);
  for(const [i,p] of pages.entries())bytes.set(raw.subarray(p*sector,(p+1)*sector),i*sector);
  return bytes;
}
export function checkBank(raw) {
  const state=readLibrary(raw,"LIB6");
  const bank=state.banks.find(b=>b.name==="DREAM SYNTH");
  need(state.files.size===6&&bank&&bank.positions.filter(Boolean).length===9&&state.active===bank.uid,"Incomplete Dream Synth factory bank");
  return state;
}
export function applyFactorySeed(base,bytes) {
  need(base instanceof Uint8Array&&base.length===size&&bytes instanceof Uint8Array&&bytes.length===pages.length*sector,"Invalid factory data");
  need(pages6.length===150&&new Set(pages).size===152&&pages.every(p=>Number.isInteger(p)&&p>=84&&p<253&&p!==154),"Invalid factory layout");
  const out=base.slice();
  for(const [i,p] of pages.entries())out.set(bytes.subarray(i*sector,(i+1)*sector),p*sector);
  checkBank(out);
  for(let p=0;p<256;p++)if(!pages.includes(p))
    need(same(base.subarray(p*sector,(p+1)*sector),out.subarray(p*sector,(p+1)*sector)),"Protected sector changed");
  return out;
}
