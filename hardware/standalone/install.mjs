// SPDX-License-Identifier: GPL-3.0-only
import {requireThat as need,selectedPair,connected,defaultPort,requestConfirmation} from "./core.mjs";
import {Updater} from "./pxota.js?v=identity-1";
import {identifyStock} from "./stock-midi.js?v=editor-081";
import {installUnified} from "./stock.js";
import {lib6Factory,currentService,revisionPaths,serviceImage} from "./stock-plan.js?v=backup-089-pono";
import {verifyPackage,sha256hex} from "./pxpkg.js";
import {applyFactorySeed} from "./factory-image.mjs";
const $=id=>document.getElementById(id);
const show=msg=>{$("status").textContent=msg;};
const log=msg=>{$("log").textContent+=msg+"\n";};
const mapping={"stock-ports":"ports","stock-in":"midi-in","stock-out":"midi-out"};
const pick=id=>$(mapping[id]||id);
let access,updater,target,busy=false;
async function bytes(path){const r=await fetch(path,{cache:"no-store"});need(r.ok,"Brak pliku "+path);return new Uint8Array(await r.arrayBuffer());}
async function bundle(){
  const release=JSON.parse(new TextDecoder().decode(await bytes("release.json")));
  need(release.qualified===true&&release.firmwareBrand==="DREAMOS"&&release.version==="0.5.1"&&release.profile==="Legacy"&&release.abi==="1.6","Niezweryfikowana kompilacja.");
  need(release.package.firmware==="DREAMOS"&&release.package.protocolId==="BlackBox_976"&&release.package.appStart===16384&&release.package.loader==="UFS7","Niezgodny profil.");
  const seed=await bytes("factory-seed.bin");
  need(await sha256hex(seed)===release.seedHash,"Błędna suma biblioteki.");
  const pkg=await verifyPackage(await bytes("firmware.fwsc"),release.package);
  const id=currentService(lib6Factory);
  need(release.serviceId===id&&release.serviceFile===revisionPaths[id],"Błędny loader.");
  const service=await serviceImage(await bytes(release.serviceFile),id);
  const build={...pkg,profile:"Legacy",llfxAbi:"1.6",version:release.version,build:release.build,sha256:release.package.sha256,firmwareBrand:"DREAMOS",factorySeed:raw=>applyFactorySeed(raw,seed)};
  build.packageFor=async modern=>{need(!modern,"Ten instalator obsługuje wyłącznie BlackBox Legacy V20.");return build;};
  return {id,build,service};
}
function render(){
  for(const [kind,id] of [["inputs","midi-in"],["outputs","midi-out"]]){
    const select=$(id),previous=select.value;
    select.replaceChildren(new Option("Wybierz port",""),...connected(access[kind]).map(p=>new Option(p.name+" · "+p.id,p.id)));
    select.value=defaultPort(access[kind],previous);
  }
  $("ports").hidden=false;
}
function invalidate(){target=null;$("install").disabled=true;$("device").textContent="Niezweryfikowane porty";}
async function probe(){
  invalidate();
  const b=await bundle(),pair=selectedPair(access,$("midi-in").value,$("midi-out").value);
  const d=await identifyStock(pick,updater,{inputId:pair.input.id,outputId:pair.output.id});
  need(d&&(d.id.text==="BlackBox_020"||d.id.text===b.id),"Oczekiwano fabrycznego BlackBox V20 albo jego dokładnego trybu wznowienia.");
  target=d;$("device").textContent=d.id.text==="BlackBox_020"?"BlackBox Legacy V20":"Tryb odzyskiwania instalacji Dream Synth OS";
  show("Połączenie zweryfikowane. Wybierz instalację.");$("install").disabled=false;
}
function guarded(action){return async()=>{
  if(busy)return;busy=true;
  for(const id of ["connect","verify-ports","install","midi-in","midi-out"])$(id).disabled=true;
  try{await action();}catch(e){target=null;show("Zatrzymano: "+e.message);log("Zachowaj kopię i nie odłączaj urządzenia podczas odzyskiwania.");}
  finally{busy=false;for(const id of ["connect","verify-ports","midi-in","midi-out"])$(id).disabled=false;$("install").disabled=!target;}
};}
$("midi-in").onchange=$("midi-out").onchange=invalidate;
$("connect").onclick=guarded(async()=>{
  need(navigator.requestMIDIAccess&&navigator.locks,"Użyj Chrome lub Edge.");
  access=await navigator.requestMIDIAccess({sysex:true});updater=new Updater(access,()=>{},{perRequest:0});render();invalidate();
  if($("midi-in").value&&$("midi-out").value)await probe();
});
$("verify-ports").onclick=guarded(probe);
$("install").onclick=guarded(async()=>{
  need(target&&window.showDirectoryPicker,"Wybierz połączenie i folder kopii w Chrome/Edge.");
  const folder=await window.showDirectoryPicker({mode:"readwrite",id:"dream-synth-standalone"});
  const b=await bundle();const first=target;target=null;
  await navigator.locks.request("dream-synth-os-midi",async()=>{
    const result=await installUnified(updater,first,b.build,folder,(n,m)=>show((n==null?"":Math.round(n)+"% · ")+m),true,log,{
      serviceFor:async id=>{need(id===b.id,"Nieznany tryb odzyskiwania.");return b.service;},
      buildFor:async()=>{throw Error("Nie wolno użyć innej kompilacji do wznowienia.");},
      confirmClean:async()=>{
        $("backup-name").textContent="Kopia zapisana w wybranym folderze. Instalacja zastąpi fabryczne brzmienia i ustawienia.";
        return requestConfirmation($("confirm-update"),$("confirm-yes"),$("confirm-no"),()=>{$("confirm-update").scrollIntoView({block:"center"});$("confirm-no").focus({preventScroll:true});});
      }
    });
    need(result?.build?.firmwareBrand==="DREAMOS","Brak potwierdzenia systemu.");
    show("Zakończono zapis oraz odczyt zwrotny Dream Synth OS. Sprawdź brzmienie i przyciski na pedale.");
  });
});
window.addEventListener("beforeunload",e=>{if(busy){e.preventDefault();e.returnValue="";}});
