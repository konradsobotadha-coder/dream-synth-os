// SPDX-License-Identifier: GPL-3.0-only
import {installTransaction,requireTarget,requireThat as need,same,connected,selectedPair,defaultPort,requestConfirmation} from "./core.mjs";
import {Updater,identityFromText} from "./pxota.js?v=identity-1";
import {selectedLink,pinnedUpdater} from "./stock-midi.js?v=editor-081";
import {backupDevice,inspectDevice,verifiedArchive} from "./recovery.js?v=editor-081";
import {readFirmwareInfo} from "./firmware-info.js?v=editor-081";
import {sha256hex,verifyPackage,enc} from "./pxpkg.js";
import {checkRefresh} from "./storage.js?v=dist-8d1bbaa9e8ea";
import {readUsage} from "./memory.js?v=editor-081";
import {readBanks,exportPositions,importPositions,restoreCursor,selectBank} from "./preset-banks.js";
import {parsePack,plan,readObject} from "./sound-pack.js";
import {validateResource,upload} from "./llfx.js?v=editor-081";
import {readLibrary} from "./lib6.js";
const $=id=>document.getElementById(id);
const show=(text)=>{$("status").textContent=text;};
const log=text=>{$("log").textContent+=text+"\n";};
const u32=(a,i)=>new DataView(a.buffer,a.byteOffset,a.byteLength).getUint32(i,true);
const equalRows=(a,b)=>a.length===b.length && a.every((p,i)=>p?same(p,b[i]):!b[i]);
let access,updater,folder,busy=false,confirmed=false;
async function getBytes(path){const r=await fetch(path,{cache:"no-store"});need(r.ok,"Brak pliku instalatora: "+path);return new Uint8Array(await r.arrayBuffer());}
async function bundle(){
  const release=JSON.parse(new TextDecoder().decode(await getBytes("release.json")));
  need(release.qualified===true && release.profile==="Legacy" && release.abi==="1.6","Brak zatwierdzonego raportu CI.");
  const bytes=await getBytes("firmware.fwsc"), pack=await getBytes("dream.compute-pack");
  need(await sha256hex(pack)===release.packSHA256,"Niezgodny hash banku.");
  const pkg=await verifyPackage(bytes,release.package);
  need(release.package.protocolId==="BlackBox_976" && release.package.profile==="Legacy" && release.package.loader==="UFS7" && release.package.appStart===16384,"Niewłaściwy pakiet.");
  const items=await parsePack(pack);
  const bank=items.find(x=>x.kind==="bank");
  need(items.length===7 && items.filter(x=>x.kind==="llfx").length===6 && bank?.name==="DREAM SYNTH" && bank.positions.filter(Boolean).length===9,"Niepełny bank.");
  return {release,pkg,items,bank};
}
function renderPorts(preferred={}) {
  for(const [key,ports,id] of [["input",access.inputs,"midi-in"],["output",access.outputs,"midi-out"]]){
    const select=$(id),previous=preferred[key]?.id??select.value;
    select.replaceChildren(new Option("Wybierz port",""),...connected(ports).map(p=>new Option((p.name||"MIDI")+" · "+(p.manufacturer||"")+" · "+p.id,p.id)));
    select.value=defaultPort(ports,previous);
  }
  $("ports").hidden=false;
}
function pair(){return selectedPair(access,$("midi-in").value,$("midi-out").value);}
async function readTarget(b,route,link){
  try{
    need(link.input.id===route.input.id&&link.output.id===route.output.id,"Zmieniono port MIDI.");
    const info=await readFirmwareInfo(link,undefined,true);
    const stage=requireTarget(route.id.text,info,b.release.build);
    $("device").textContent="BlackBox Legacy · LIB6 / ABI 1.6 · "+(stage==="candidate"?"Dream Synth":"COMPUTE 0.9.6");
    return {...route,info,stage};
  }finally{link.close();}
}
async function probe(b){
  const route={...pair(),id:identityFromText("BlackBox_976")};
  // Explicit pair only; never send discovery or write commands to other outputs.
  return readTarget(b,route,await selectedLink(route));
}
async function withLink(device,action){
  const p=selectedPair(access,device.input.id,device.output.id);
  need(p.input===device.input&&p.output===device.output,"Zmiana portu USB. Połącz ponownie.");
  const link=await selectedLink(device);
  try{return await action(link);}finally{link.close();}
}
async function inventory(link,b){
  await checkRefresh(link);
  const usage=await readUsage(link),rows=await readBanks(link);
  need(usage.transaction && rows[0].wide,"Niezgodny format LIB6/LLP6.");
  need(!rows[rows[0].active].dirty,"Zapisz lub odrzuć niezapisane zmiany na pedale przed instalacją.");
  const todo=[];
  for(const item of b.items){
    if(item.kind==="bank"){
      const old=rows.find(x=>x.uid&&x.name.toUpperCase()===item.name.toUpperCase());
      if(old){need(equalRows(await exportPositions(link,old),item.positions),"Bank DREAM SYNTH istnieje, ale różni się. Zrób kopię i zmień jego nazwę ręcznie.");}
      else todo.push(item);
    }else{
      const old=usage.entries.find(x=>x.id===item.id&&(x.kind==="llfx"||x.kind==="nam"));
      if(old){
        need(old.status===0&&old.version===item.version&&same((await readObject(link,old)).bytes,item.bytes),"Konflikt modułu "+item.name+". Nie nadpisano istniejących danych.");
      }else todo.push(item);
    }
  }
  const planned=plan(usage,rows,todo);
  need(planned.required<=planned.available,"Za mało wolnego miejsca. Nie usuwamy danych automatycznie.");
  const refreshed=await readUsage(link),banks=await readBanks(link);
  need(refreshed.revision===usage.revision&&banks[0].rev===rows[0].rev,"Pamięć zmieniła się podczas kontroli.");
  return {usage,rows,order:planned.order,required:planned.required};
}
async function preflight(device,b){
  show("Sprawdzam pamięć i zgodność presetów…");
  device.inventory=await withLink(device,link=>inventory(link,b));
  log("Pamięć: "+Math.ceil(device.inventory.required/1024)+" KiB wymagane / "+Math.floor(device.inventory.usage.free/1024)+" KiB wolne.");
}
async function backup(device,b){
  show("Tworzę pełną kopię NOR. Nie odłączaj USB.");
  const capture=await withLink(device,link=>backupDevice(link,p=>show("Pełna kopia: "+Math.floor(p*100)+"%")));
  const bytes=capture.bytes;
  need(u32(bytes,8)===0x856014,"Inny układ NOR. Nie wykonano zapisu.");
  const detail=await inspectDevice(bytes);
  need(detail.kind==="unified" && detail.info.includes("LIB6 · Legacy"),"Nieprawidłowy obraz Legacy.");
  const raw=await verifiedArchive(bytes);
  // Cross-check the live build against decoded application identity in the
  // backed-up image, in addition to the upstream app-directory CRC validation.
  const cfg=u32(enc(raw.slice(64,96)),4);
  const key=raw.subarray(cfg,cfg+32);
  let total=key.subarray(0,16).reduce((a,v)=>a+v,0)&255;
  total=total>=224?170:total<=16?85:total;
  let seed=0;for(let i=0;i<16;i++)if((key[16+i]^key[15-i])<total)seed|=1<<i;
  const app=raw.slice(0x4000,0x54000);
  for(let i=0;i<app.length;i+=32)enc(app.subarray(i,i+32),seed^(i>>2));
  need(new TextDecoder().decode(app).includes("COMPUTE|0.9.6|Legacy|LIB6|1.6|"+device.info.build+"\0"),"Kopia i bieżąca identyfikacja firmware nie są zgodne.");
  readLibrary(raw,"LIB6");
  const name="BlackBox-before-DreamSynth-"+new Date().toISOString().replace(/[:.]/g,"-")+".compute-device";
  const handle=await folder.getFileHandle(name,{create:true});
  const writer=await handle.createWritable();await writer.write(bytes);await writer.close();
  const saved=new Uint8Array(await (await handle.getFile()).arrayBuffer());
  need(same(bytes,saved),"Kopia na dysku nie jest identyczna.");
  await verifiedArchive(saved);
  log("Kopia zweryfikowana i zapisana lokalnie: "+name);
  return {verified:true,name,hash:await sha256hex(saved)};
}
async function recheck(first,b){
  const now=await probe(b);
  need(now.input.id===first.input.id&&now.output.id===first.output.id&&now.info.build===first.info.build,"Urządzenie zmieniło się po wykonaniu kopii.");
  await preflight(now,b);
  need(now.inventory.usage.revision===first.inventory.usage.revision&&now.inventory.rows[0].rev===first.inventory.rows[0].rev,"Dane zmieniły się po wykonaniu kopii. Uruchom od początku.");
}
async function flash(first,b){
  show("Aktualizuję firmware. NIE ODŁĄCZAJ USB.");
  const pinned=pinnedUpdater(updater,first);
  await pinned.installOn(await pinned.find(),b.pkg.image,b.release.package.protocolId,(kind,n)=>{
    show("Aktualizacja firmware: "+kind+(typeof n==="number"?" · "+n:""));
  });
  const back=await pinned.find(id=>id.text==="BlackBox_976");
  need(back,"Nie potwierdzono powrotu wybranego urządzenia.");
  const result=await readTarget(b,{input:back.link.input,output:back.link.output,id:back.id},back.link);
  renderPorts(result);
  need(result.stage==="candidate","Nie potwierdzono kompilacji po restarcie.");
  log("Firmware zainstalowany i wersja odczytana po restarcie.");
  return result;
}
async function provision(device,b){
  await withLink(device,async link=>{
    const checked=await inventory(link,b);
    // Admission of every missing module against the actual preset snapshots.
    for(const entry of checked.order.filter(e=>e.kind==="llfx")){
      const snapshots=[];
      for(const row of b.bank.positions)if(row){
        for(let off=32;off<416;off+=24)if(u32(row,off)===entry.id)snapshots.push(row.subarray(off,off+24));
      }
      show("Walidacja modułu: "+entry.name);
      await validateResource(link,entry.bytes,false,snapshots);
    }
    const current=await inventory(link,b);
    need(current.usage.revision===checked.usage.revision&&current.rows[0].rev===checked.rows[0].rev,"Zmiana pamięci podczas walidacji.");
    for(const e of current.order){
      show("Instalacja: "+e.name);
      if(e.kind==="bank"){
        const rows=await readBanks(link),slot=rows.find(r=>!r.uid);
        need(slot,"Brak wolnego banku.");
        await importPositions(link,slot,e.name,e.positions);
      }else await upload(link,e.bytes,1,false,true,{acceptPending:true,batch:true});
      log("Zapis potwierdzony: "+e.name);
    }
  });
}
async function verify(device,b){
  show("Odczytuję i weryfikuję wszystkie moduły i presety…");
  await withLink(device,async link=>{
    const result=await inventory(link,b);
    need(result.order.length===0,"Nie wszystkie elementy zostały zapisane.");
    let rows=await readBanks(link),target=rows.find(r=>r.uid&&r.name==="DREAM SYNTH");
    need(target,"Brak banku DREAM SYNTH");
    if(target.selected!==0){await restoreCursor(link,target,0);rows=await readBanks(link);target=rows.find(r=>r.uid===target.uid);}
    if(target.active!==target.index)await selectBank(link,target);
    rows=await readBanks(link);
    const active=rows[rows[0].active];
    need(active.name==="DREAM SYNTH"&&active.selected===0,"Nie potwierdzono aktywnego presetu.");
  });
}
async function connect(){
  need(navigator.requestMIDIAccess,"Otwórz instalator w aktualnym Chrome lub Edge.");
  need(navigator.locks,"Brak blokady portu MIDI. Użyj aktualnego Chrome lub Edge.");
  access=await navigator.requestMIDIAccess({sysex:true});
  updater=new Updater(access,()=>{});
}
function guarded(action){
  return async()=>{if(busy)return;busy=true;
    for(const id of ["connect","verify-ports","install","midi-in","midi-out"])$(id).disabled=true;
    try{await action();}catch(e){confirmed=false;show("Zatrzymano: "+e.message);log("Nie ponawiaj bez ustalenia stanu urządzenia. Zachowaj kopię.");}
    finally{busy=false;for(const id of ["connect","verify-ports","midi-in","midi-out"])$(id).disabled=false;$("install").disabled=!confirmed;}};
}
function invalidate(){
  confirmed=false;$("install").disabled=true;
  $("device").textContent="Niezweryfikowane porty";
  show("Wybierz wejście i wyjście BlackBoxa, następnie sprawdź połączenie.");
}
async function verifyPorts(){
  invalidate();const b=await bundle();
  await navigator.locks.request("compute-pedal-midi",async()=>{const d=await probe(b);await preflight(d,b);});
  confirmed=true;show("Zgodne urządzenie. Można rozpocząć instalację.");
}
$("midi-in").onchange=$("midi-out").onchange=invalidate;
$("connect").onclick=guarded(async()=>{
  show("Łączenie…");await connect();renderPorts();invalidate();
  if($("midi-in").value&&$("midi-out").value)await verifyPorts();
});
$("verify-ports").onclick=guarded(async()=>{need(access,"Najpierw połącz USB.");await verifyPorts();});
$("install").onclick=guarded(async()=>{
  need(confirmed,"Najpierw sprawdź wybraną parę MIDI.");
  need(window.showDirectoryPicker,"Wymagana przeglądarka Chrome/Edge z dostępem do folderu kopii.");
  show("Wybierz folder na pełną kopię zapasową…");
  folder=await window.showDirectoryPicker({mode:"readwrite",id:"dream-synth-backup"});
  show("Rozpoczynam kontrolę i kopię zapasową. Przewiń do sekcji STATUS, aby śledzić postęp.");
  log("Wybrano folder kopii. Rozpoczynam kontrolę przed zapisem.");
  const result=await navigator.locks.request("compute-pedal-midi",()=>installTransaction({
    bundle,probe,preflight,backup,recheck,flash,provision,verify,
    confirm:async(first,b,backup)=>{
      need(backup.verified===true,"Brak zweryfikowanej kopii.");
      $("backup-name").textContent=backup.name;
      show("Kopia zweryfikowana. OCZEKIWANIE NA POTWIERDZENIE — poniżej przycisku instalacji.");
      log("Kopia zweryfikowana; oczekuję na wybór użytkownika. Firmware nie został zapisany.");
      const accepted=await requestConfirmation($("confirm-update"),$("confirm-yes"),$("confirm-no"),()=>{
        $("confirm-update").scrollIntoView({block:"center"});$("confirm-no").focus({preventScroll:true});
      });
      log(accepted?"Potwierdzono aktualizację. Ponowna kontrola urządzenia.":"Użytkownik anulował aktualizację.");
      return accepted;
    }
  }));
  show(result.status==="verified"?"Instalacja i odczyt zwrotny zakończone. Sprawdź brzmienie i przyciski na pedale.":"Anulowano. Nie zapisano firmware.");
});
window.addEventListener("beforeunload",e=>{if(busy){e.preventDefault();e.returnValue="";}});
