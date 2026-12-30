// SPDX-License-Identifier: GPL-3.0-only
// Only saved Dream DSP presets. No firmware upload, arbitrary SysEx or auto-recall.
import {encodeDreamPreset,decodeDreamPreset,verifyDreamModules,dreamValues} from "./dream-preset.js";
const fail=msg=>{throw Error(msg);};
const same=(a,b)=>a.length===b.length&&a.every((x,i)=>x===b[i]);
export async function syncRequest(req,api) {
  const deadline=()=>{if(!Number.isFinite(req.expiresAt)||Date.now()>=req.expiresAt)fail("Request expired. Refresh device before retry.");};
  deadline();
  const snapshot=await api.snapshot();
  if(req.op==="list")return {session:api.session,bank:snapshot.bank,names:snapshot.names,firmware:api.firmware};
  if(req.session!==api.session || req.bank!==snapshot.bank)fail("Device or preset bank changed. Refresh first.");
  const slot=req.slot;
  if(!Number.isInteger(slot)||slot<0||slot>=40)fail("Invalid slot");
  const name=snapshot.names[slot];
  if(req.expectedName!==name)fail("Slot changed. Refresh first.");
  const {images,installed}=await api.context();
  if(req.op==="read") {
    if(name===null)fail("Slot is empty");
    const preset=decodeDreamPreset(await api.read(slot,snapshot.bank),images,installed);
    await verifyDreamModules(preset,images,installed,api.resource);
    return {preset,name,slot};
  }
  if(req.op!=="write"||req.confirm!==true)fail("Explicit write confirmation required");
  if(typeof req.name!=="string"||!/^[ -~]{1,16}$/.test(req.name)||!req.name.trim())fail("Name must have 1–16 printable ASCII characters");
  const desired=dreamValues(req.preset);
  const bytes=encodeDreamPreset(req.preset,req.name,images,installed);
  await verifyDreamModules(req.preset,images,installed,api.resource);
  await api.validate(bytes); // firmware storage validation, NOT proof of realtime DSP admission
  const fresh=await api.snapshot();
  if(fresh.bank!==snapshot.bank||fresh.names[slot]!==name)fail("Bank changed during verification. No write sent.");
  deadline();
  await api.write(slot,fresh.bank,bytes);
  const after=await api.snapshot();
  const actual=decodeDreamPreset(await api.read(slot,after.bank),images,installed);
  if(after.names[slot]!==req.name||!same(dreamValues(actual),desired))fail("Write acknowledgement received but read-back differs. Refresh device.");
  return {slot,name:req.name,bank:after.bank,names:after.names,session:api.session,firmware:api.firmware,verified:true};
}
export function attachDreamSync(button,label,ready,handle) {
  if(!button||!label||location.hostname!=="127.0.0.1")return;
  button.hidden=false;
  let token="",session="",active=false,busy=false;
  async function post(path,payload) {
    const res=await fetch("/__dream_bridge/"+path,{method:"POST",headers:{"Content-Type":"application/json","X-Dream-Bridge":token},body:JSON.stringify(payload),cache:"no-store"});
    if(!res.ok)throw Error("Local bridge unavailable ("+res.status+")");
    return res.json();
  }
  button.onclick=async()=>{
    if(busy)return;
    if(active){active=false;session="";button.textContent="Enable plugin sync";label.textContent="Disabled";return;}
    if(!navigator.locks){label.textContent="Use Chrome or Edge with Web Locks.";return;}
    try {
      const r=await fetch("/__dream_bridge/info",{cache:"no-store"});
      if(!r.ok)throw Error("Start the local Dream Synth launcher.");
      const info=await r.json();token=info.token;
      if(typeof token!=="string"||token.length!==64)throw Error("Invalid bridge");
      session=crypto.randomUUID();active=true;button.textContent="Disable plugin sync";label.textContent="Waiting for connected BlackBox";
    }catch(e){label.textContent=e.message;}
  };
  setInterval(async()=>{
    if(!active||busy||!ready())return;
    busy=true;button.disabled=true;
    try {
      const {request}=await post("take",{});
      if(!request)return;
      let response;
      try {response={ok:true,...await handle(request,session)};}
      catch(e){response={ok:false,error:String(e.message||e)};}
      await post("complete",{id:request.id,...response});
      label.textContent=response.ok?"Plugin request completed":response.error;
    } catch(e){label.textContent=e.message;}
    finally{busy=false;button.disabled=false;}
  },400);
}
