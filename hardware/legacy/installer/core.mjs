// SPDX-License-Identifier: GPL-3.0-only
// Guarded installation orchestration, shared by browser and fake-device tests.
export const BASELINE="3e565ae0a852";
export const same=(a,b)=>a?.length===b?.length && a.every((v,i)=>v===b[i]);
export function requireThat(ok,message){if(!ok)throw Error(message);}
export function requireTarget(id,info,build){
  requireThat(id==="BlackBox_976" && info?.product==="COMPUTE" && info.version==="0.9.6" &&
    info.profile==="Legacy" && info.layout==="LIB6" && info.abi==="1.6","Nieobsługiwane urządzenie lub firmware.");
  requireThat(info.build===BASELINE || info.build===build,"Nieznana kompilacja firmware. Instalacja zatrzymana.");
  return info.build===build?"candidate":"baseline";
}
export const connected=ports=>[...ports.values()].filter(p=>p.state==="connected");
export function selectedPair(access,inputId,outputId){
  const input=access?.inputs.get(inputId),output=access?.outputs.get(outputId);
  requireThat(input?.state==="connected"&&output?.state==="connected","Wybierz dostępne wejście i wyjście MIDI BlackBoxa.");
  return {input,output};
}
export function defaultPort(ports,previous){
  const list=connected(ports);
  return list.some(p=>p.id===previous)?previous:list.length===1?list[0].id:"";
}
export async function installTransaction(ops){
  // No write before package validation, device/space checks, durable backup
  // with readback, explicit user approval, and last-minute revalidation.
  const bundle=await ops.bundle();
  const first=await ops.probe(bundle);
  await ops.preflight(first,bundle);
  const backup=await ops.backup(first,bundle);
  requireThat(backup?.verified===true,"Brak zweryfikowanej kopii zapasowej.");
  if(!await ops.confirm(first,bundle,backup))return {status:"cancelled"};
  await ops.recheck(first,bundle,backup);
  let current=first;
  if(first.stage==="baseline")current=await ops.flash(first,bundle);
  requireThat(current.stage==="candidate","Nie potwierdzono poprawnej wersji po restarcie.");
  await ops.preflight(current,bundle);
  await ops.provision(current,bundle);
  await ops.verify(current,bundle);
  return {status:"verified"};
}

// A persistent in-page choice. No native confirm popup can suppress the user's
// response after a long asynchronous backup. Only the explicit button permits writes.
export function requestConfirmation(panel,yes,no,open){
  panel.hidden=false;yes.disabled=no.disabled=false;
  return new Promise(resolve=>{
    let finished=false;
    const finish=value=>{
      if(finished)return;finished=true;
      yes.disabled=no.disabled=true;
      yes.onclick=no.onclick=null;
      panel.hidden=true;
      resolve(value);
    };
    yes.onclick=()=>finish(true);
    no.onclick=()=>finish(false);
    open?.();
  });
}
