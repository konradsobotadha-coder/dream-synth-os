// SPDX-License-Identifier: GPL-3.0-only
// Exercise the deployed catalog and the browser's connect/install boundary offline.
import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import { once } from "node:events";
import { readFile, readdir } from "node:fs/promises";
import { loadBuild, defaultVersion } from "../web/catalog.js";
import { Link, Updater, TIMING, UPGRADE, pack7, unpack7 } from "../web/pxota.js?v=identity-1";
import { pinnedUpdater } from "../web/stock-midi.js?v=background-ota-1";
import { crc16, ufwEntries } from "../web/pxpkg.js?v=lib5-1";
import { crc32 } from "../web/stock-assets.js?v=native-5";
import {readLibrary} from "../web/lib6.js";
import {lib6Factory} from "../web/stock-plan.js?v=backup-089-pono";

const root = new URL("../web/", import.meta.url);
// A background tab can defer short JavaScript timers while MIDI still arrives.
{
  const input={state:"connected"};
  const output={state:"connected",send(frame) {
    replies.push(unpack7(frame.slice(1,-1)).slice(14,-1));
    if (replies.length<requests.length) queueMicrotask(()=>request(...requests[replies.length]));
  }};
  const link=new Link(input,output);
  const updater=pinnedUpdater(new Updater({inputs:new Map(),outputs:new Map()}),{input,output});
  const requests=[[0,2],[2,2],[0xf0000000,8]], replies=[];
  function request(addr,len) {
    const body=[0,89,48,8,0,0,0,addr&255,addr>>>8&255,addr>>>16&255,addr>>>24,len,0,0];
    body.push(~body.slice(6).reduce((sum,byte)=>sum+byte,0)&255);
    input.onmidimessage({data:[240,...pack7(body),247]});
  }
  const setTimeout=globalThis.setTimeout;
  globalThis.setTimeout=(callback,ms,...args)=>setTimeout(callback,Math.max(ms,1000),...args);
  try {
    queueMicrotask(()=>request(...requests[0]));
    const result=await Promise.race([
      updater.serve(link,Uint8Array.of(10,20,30,40),0xf0000000,TIMING.step2Idle),
      new Promise(resolve=>setImmediate(resolve)),
    ]);
    assert.deepEqual(result,{served:2,finished:true},"OTA blocks must be sent without waiting for a background timer");
    assert.deepEqual(replies,[[10,20],[30,40],[...new TextEncoder().encode("success"),0]]);
  } finally {
    globalThis.setTimeout=setTimeout;
    link.close();
  }
}

globalThis.fetch = async path => new Response(await readFile(new URL(path, root)));
for (const version of ["m6-store-02", "m6-store-01", "m5-dma16-01", "m5-dma32-01", "m5-dma64-01", "m5-kentaur-01", "m4-route-02", "m4-chain-01", "m3-core-04", "m3-core-03", "m3-core-02", "m3-core-01", "0.1.0", "0.2.0", "0.2.1", "0.2.2"]) {
  const build = await loadBuild(version);
  assert.equal(build.product, version === "m6-store-02" ? "BlackBox_972" : version === "m6-store-01" ? "BlackBox_971" : "BlackBox_970");
  assert.ok(build.label.includes(version));
}
assert.equal((await loadBuild("m9-ble-isolate-01")).label, "COMPUTE 0.2.2 m9-ble-isolate-01");
const archivedTrials=["0.7.15-ble","0.7.14-ble","0.7.13-ble","0.7.12-ble","0.7.11-ble","0.7.10-ble","0.7.7-memory"];
const defaultBuild=defaultVersion, previousBuild="0.4.5";
const hardwareDspBuild="0.5.0-alpha.hwdsp.1", rollbackVersion="0.5.0-blefix";
const previousRelease="0.8.0-alpha", previousPublic="0.5.2-dma3";
const header=await readFile(new URL("../firmware/core/version.h", root),"utf8");
const candidate=header.match(/#define COMPUTE_VERSION "([^"]+)"/)[1];
// The current release is the default, with an explicit rollback to 0.9.4.
const rollback="0.9.4";
assert.equal(defaultBuild,"0.9.6-dream.0.7.0");
assert.equal(defaultBuild,candidate);
for (const modern of [false,true,null]) for (const previous of [0,1])
  await assert.rejects(loadBuild("0.9.5",modern,previous),/Withdrawn/);
for(const modern of [false,true]) {
  const active=await loadBuild(defaultBuild,modern);
  const prior=await loadBuild(rollback,modern);
  assert.equal(prior.build,"e15353f4ad16");
  assert.equal((await (await loadBuild(rollback,null)).packageFor(modern)).sha256,prior.sha256);
  assert.equal(active.build,"5125384b03b6");
  const original=await loadBuild("0.9.6",modern,1);
  assert.equal(original.build,"f6224d7764ba");
  assert.notEqual(active.sha256,original.sha256);
  assert.equal((await loadBuild("0.9.5-fix",modern)).build,"d3de6d7ed4eb");
  assert.equal((await loadBuild("0.9.3",modern)).build,"d73a80a405f0");
  assert.equal((await loadBuild("0.9.3",modern,1)).build,"b7e06875a5f1");
  assert.equal((await loadBuild("0.9.1",modern)).build,"b5342d6d7c21");
  assert.equal((await loadBuild("0.9.0",modern)).build,"fdff3aca66b8");
  assert.equal(active.llfxAbi,"1.6");
  assert.equal(active.profile,modern?"Modern":"Legacy");
  assert.equal(active.product,modern?"BlackBox_977":"BlackBox_976");
  assert.equal((await (await loadBuild(defaultBuild,null)).packageFor(modern)).sha256,active.sha256);
}
await assert.rejects(loadBuild("0.7.8"),/Unknown COMPUTE build/);
assert.equal((await loadBuild("0.7.6")).layout,"LIB5");
assert.equal((await loadBuild("0.6.1-parallel")).layout,"LIB5");
assert(!(await readdir(new URL("firmware/",root))).includes("0.6.0-parallel"));
for (const modern of [false,true]) await assert.rejects(loadBuild("0.6.0-parallel",modern),/Unknown COMPUTE build/);
const recommended=defaultBuild, previous="0.8.6-lib6";
const experimental="0.8.7-switching";
for (const version of [recommended,previous,experimental]) for (const modern of [false,true]) {
  const lib6=await loadBuild(version,modern);
  assert.equal(lib6.layout,"LIB6");
  if (version===experimental) assert.equal(lib6.build,"d3ae06b6b235");
  assert.equal(lib6.profile,modern ? "Modern" : "Legacy");
  assert.equal(lib6.product,modern ? "BlackBox_977" : "BlackBox_976");
}
const memoryPair=await Promise.all([loadBuild("0.7.7-memory"),loadBuild("0.7.7-memory",true)]);
assert.deepEqual(memoryPair.map(build=>build.profile),["Legacy","Modern"]);
assert.equal(memoryPair[0].build,memoryPair[1].build);
assert.equal((await loadBuild("m12-dma-live-04")).product, "BlackBox_972");
const current = await loadBuild(defaultBuild);
assert.equal(current.product,"BlackBox_976");
assert.equal(current.layout,"LIB6");
assert.equal((await loadBuild(rollbackVersion)).layout,"LIB4");
assert.equal((await loadBuild(rollbackVersion,true)).product,"BlackBox_975");
assert.equal(current.firmware,"COMPUTE");
assert.equal(current.label,"COMPUTE "+defaultBuild);
const modern=await loadBuild(defaultBuild,true);
assert.equal(modern.label,current.label);
for (const isModern of [false,true]) for (const [i,id] of [[1,"d6abd858b1d0"],[2,"120b31202a92"]]) {
  const archived=await loadBuild("0.8.9",isModern,i);
  assert.equal(archived.build,id);
  assert.equal(archived.version,"0.8.9");
  assert.equal(archived.product,isModern ? modern.product : current.product);
  assert.notEqual(archived.sha256,(isModern ? modern : current).sha256);
}
assert.equal(modern.product,"BlackBox_977");
assert.equal(modern.profile,"Modern");
assert.equal(current.profile,"Legacy");
assert.equal(current.build,modern.build);
assert.match(current.build,/^[a-f0-9]{12,40}$/);
assert.notEqual(current.sha256,modern.sha256);
if (hardwareDspBuild) {
  const legacyDiagnostic=await loadBuild(hardwareDspBuild);
  const modernDiagnostic=await loadBuild(hardwareDspBuild,true);
  assert.equal(legacyDiagnostic.product,"BlackBox_974");
  assert.equal(modernDiagnostic.product,"BlackBox_975");
  assert.equal(legacyDiagnostic.build,modernDiagnostic.build);
  assert.match(modernDiagnostic.displayLabel,/Hardware DSP/);
}
const previousModern=await loadBuild(previousBuild,true);
assert.equal(previousModern.product,"BlackBox_975");
assert.equal(previousModern.selection,previousBuild);
assert.equal((await loadBuild("m9-ble-02")).label, "COMPUTE 0.2.2 m9-ble-02");
assert.equal((await loadBuild("m9-ble-01")).label, "COMPUTE 0.2.2 m9-ble-01");
assert.equal((await loadBuild("m3-gate-01")).label, "COMPUTE 0.2.2 m3-gate-01");
assert.equal((await loadBuild("bench-perf-48000-64")).label, "COMPUTE 0.2.2 bench-perf-48000-64");
await assert.rejects(loadBuild("bench-trace-48000-16"));
const original = globalThis.fetch;
for (const ext of ["json", "fwsc"]) {
  globalThis.fetch = async path => {
    const bytes = new Uint8Array(await (await original(path)).arrayBuffer());
    if (path.endsWith(ext)) bytes[0] ^= 1;
    return new Response(bytes);
  };
  await assert.rejects(loadBuild("m5-kentaur-01"), /SHA-256/);
}
const packages=[];
const trackPackage = globalThis.fetch = async path=>{
  if (String(path).endsWith("workers.dev/event")) return new Response(null,{status:204});
  if (String(path).endsWith(".fwsc")) packages.push(path);
  return original(path);
};

const html = await readFile(new URL("index.html", root), "utf8");
const pageElements=source=>new Map([...source.matchAll(/ id="([^"]+)"/g)].map(([,id]) => [id, {
  style:{},files:[],querySelector(){return {};},
  replaceChildren(...items) {this.options=items;},
  append(item) {this.options.push(item);}
}]));
let elements=pageElements(html);
const el = id => { assert.ok(elements.has(id), id); return elements.get(id); };
globalThis.document = { getElementById: el, addEventListener() {} };
// An old public link opens the current installer.
globalThis.window = { location: { search: "?version=0.8.3-fix" }, addEventListener() {}, setInterval() {} };
globalThis.location = window.location;
el("basic-modules").checked = /\bchecked\b/.test(html.match(/<input[^>]+id="basic-modules"[^>]*>/)[0]);
globalThis.Option = class { constructor(text, value) { this.text = text; this.value = value; this.style = {}; } };
let requested, identified, installs = 0;
const input = { state:"connected",id: "in", name: "USB-Midi", open() {} };
const output = { state:"connected",id: "out", name: input.name, open() {} };
const access = {inputs: new Map([[input.id, input]]), outputs: new Map([[output.id, output]])};
const frames = [];
let capabilities = 143, identity=null;
let rejectCommit = false, installed = false;
const recorded = [0x4e,0x4f,0x4c,0x4b, 6,0,0,0, 1,0,0,0, 0, ...new TextEncoder().encode("KENTAUR"), ...Array(13).fill(0)];
output.send = frame => {
  let reply;
  if (frame.length === 10 && frame[7] === 0x40) {
    reply = new Array(34).fill(0);
    reply.splice(1, 3, 0x59, 0x11, 27);
    reply.splice(6, identified.id.text.length, ...new TextEncoder().encode(identified.id.text));
    reply[33]=~reply.slice(6,33).reduce((a,b)=>a+b,0)&255;
  } else {
    const d = unpack7(frame.slice(1, -1));
    assert.deepEqual(d.slice(0, 3), [0, 0x59, 0x48]);
    frames.push(d);
    const body = [...d.slice(6,13), Number(rejectCommit && d[6] === 3)];
    if (d[6] === 9) {
      if (d[11]===1 && identity) body.push(...new TextEncoder().encode(identity));
      else if (identity) body.push(16,255,0,255,255,255,255);
      else body.push(16,capabilities,0,capabilities===143 ? 1 : 0);
    }
    if (d[6] === 43) body.push(0,0,0,0,1,0,0,0,144,...new TextEncoder().encode(current.version+" "+current.build),0);
    if (d[6] === 4) installed = true;
    if (d[6] === 6) installed = false;
    if (d[6] === 5 && installed) body.push(...recorded);
    reply = [0, 0x59, 0x49, body.length, 0, 0, ...body, ~body.reduce((a, b) => a + b, 0) & 255];
  }
  input.onmidimessage({data: [0xf0, ...pack7(reply), 0xf7]});
};
Object.defineProperty(navigator, "requestMIDIAccess", {value: async args => { requested = args; return access; }});
Updater.prototype.identify = async () => identified;
Updater.prototype.installOn = async () => {
  installs++;
  identity=`COMPUTE|${current.version}|Legacy|LIB6|1.6|${current.build}`;
};
const [, entry] = html.match(/<script type="module" src="([^"]+)"/);
await (await import(new URL(entry, root))).ready;
assert.deepEqual([...el("steps").innerHTML.matchAll(/>([^<]+)<\/span>/g)].map(([, label]) => label),
  ["Connecting", "Verifying", "Preparing", "Installing", "Restarting", "Completed"]);
assert.equal(elements.has("select-latest"), false);
assert(!elements.has("version-options"));
assert(!elements.has("firmware-version") && !elements.has("version-control"));
assert.deepEqual(packages,[]);
assert.equal(el("pkgver").textContent,"Dream Synth OS 0.7.0-alpha");
const sequenceBuild = "m12-sequence-editor-01";
assert.equal((await loadBuild(sequenceBuild)).product,"BlackBox_972");
assert.equal(el("basic-modules").disabled,true);
assert.equal(el("basic-modules").checked,false);
assert.match(html, /id="install-progress" hidden/);
assert.equal(el("action-full").disabled,true);
assert.equal(el("action-backup").disabled,true);
assert.equal(el("action-stock").disabled,true);
assert.equal(el("stock-go").hidden,true);
assert.equal(el("install").disabled, true);
assert.equal(requested, undefined);
for (const version of [8, 9, 16, 17, 19, 20, 21, 22, 23, 970]) {
  identified = {id: {text: "BlackBox_" + String(version).padStart(3,"0"), model: "BlackBox", version}, name: input.name, inputId: input.id, outputId: output.id};
  await el("connect").onclick();
  assert.deepEqual(requested, {sysex: true});
  assert.equal(el("d-fw").textContent,version===970 ? "COMPUTE · Version unknown" : "Stock V"+version);
  assert.equal(el("install").disabled, version===970);
  assert.equal(el("install").textContent,"Install Dream Synth OS");
  assert.equal(frames.length,0);
}
assert.equal((await loadBuild("m8-cab-01")).product, "BlackBox_972");
assert.equal((await loadBuild("m8-ui-02")).product, "BlackBox_972");
identified={id:{text:"BlackBox_974",model:"BlackBox",version:974},name:input.name,inputId:input.id,outputId:output.id};
await el("connect").onclick();
assert.equal(el("d-fw").textContent,"COMPUTE · Version unknown");
identity="COMPUTE|0.4.0-rc.1|Legacy|LIB4|1.4|feed1234beef";
await el("connect").onclick();
assert.equal(el("d-fw").textContent,"COMPUTE 0.4.0-rc.1");
assert(!elements.has("firmware-details") && !elements.has("rollback-link"));
assert.equal(el("pkgver").textContent,"Dream Synth OS 0.7.0-alpha");
assert.equal(el("clean-install").disabled,true);
assert.equal(el("mode-label").hidden,true);
// Direct stock install with USB loss after the transaction is bound.
// Leave the default installer loaded for the ordinary update checks below.
for (const current of [await loadBuild(defaultBuild)]) {
  window.location.search="?version="+current.version;
  await (await import(new URL(entry+"&factory="+current.version,root))).ready;
  identified.id={text:"BlackBox_020",model:"BlackBox",version:20};
  identity=null;
  packages.length=0;
  await el("connect").onclick();
  assert.deepEqual(packages,[]);
  const fixture=spawn("python3",["-c", "import sys; sys.path.insert(0,'tests'); from rom_recovery import fixture; sys.stdout.buffer.write(fixture())"]);
  const exited=once(fixture,"exit");
  const chunks=[];
  for await (const chunk of fixture.stdout) chunks.push(chunk);
  assert.equal((await exited)[0],0);
  const raw=Buffer.concat(chunks);
  const bytes=new DataView(raw.buffer);
  const put16=(offset,value)=>bytes.setUint16(offset,value,true);
  const put32=(offset,value)=>bytes.setUint32(offset,value,true);
  const ascii=new TextEncoder();
  const mac=[1,2,3,4,5,6];
  raw.set([crc16(mac)&255,102,96,0,...mac],0xbe000);

  const send=output.send, serve=Updater.prototype.serve, write=Updater.prototype.write;
  const timing={...TIMING};
  TIMING.afterUpgrade=TIMING.afterStep1=TIMING.afterWrite=0;
  const entries=new Map();
  window.showDirectoryPicker=async({mode})=>{
    assert.equal(mode,"readwrite");
    return folder;
  };
  const folder={
    queryPermission:async()=>"denied", // each factory run has a distinct backup folder
    entries:()=>entries.entries(),
    getFileHandle:async name=>{
      let saved;
      const handle={kind:"file",getFile:async()=>saved,createWritable:async()=>({
        async write(data) {saved=new Blob([data]); saved.lastModified=0;},async close() {}
      })};
      entries.set(name,handle);
      return handle;
    }
  };
  globalThis.requestAnimationFrame=()=>{ throw Error("Firmware installation waited for a frame"); };
  const addEventListener=document.addEventListener;
  document.hidden=true;
  const hiddenApproval=new Promise(resolve=>{
    document.addEventListener=(type,listener,options)=>{
      assert.equal(type,"visibilitychange");
      assert.deepEqual(options,{once:true});
      resolve(listener);
    };
  });
  let confirms=0, attempt, restarted=false, moduleWrites=0;
  const kit=JSON.parse(await readFile(new URL("basic/manifest.json",root),"utf8")).modules;
  const expectedModules=kit.length;
  globalThis.confirm=message=>{
    assert.equal(document.hidden,false);
    assert.match(message,/erase factory sounds and settings/);
    assert.equal(entries.size,1);
    assert.deepEqual(packages,["./firmware/"+current.version+"/"+current.file]);
    confirms++;
    return true;
  };
  output.send=frame=>{
    if (frame.join()===UPGRADE.join()) return;
    if (frame.length===10 && frame[7]===0x40) return send(frame);
    const data=unpack7(frame.slice(1,-1)), h=data.slice(6,13), page=h[5]+256*h[6];
    let payload;
    if (h[0]===9 && h[5]===0) payload=identified.id.text===lib6Factory ? [16,0,0,0,0,0,64] : restarted ? [16,255,1,255,255,255,255] : [0];
    else if (restarted && h[0]===9 && h[5]===2) payload=[1,255];
    // QUADRAMASCHINE in the Basic Pack checks the LLFX UI 3 capability page.
    else if (restarted && h[0]===9 && page===3) payload=[1,1];
    else if (restarted && h[0]===43) payload=[0,0,0,0,1,0,0,0,144,...ascii.encode(current.version+" "+current.build),0];
    else if (restarted && h[0]===5) payload=data[13]===2 ? [1,0,0,0,148,147,0] : [];
    else if (restarted && h[0]===12) payload=[];
    else if (restarted && h[0]===32) payload=[1,0,0,0,40,0,0,0,0,0,255,0];
    else if (restarted && [1,2,4,48].includes(h[0])) {
      if (h[0]===4) {
        assert.match(el("steps").innerHTML,/class="on">Installing Basic Pack…/);
        assert.doesNotMatch(el("steps").innerHTML,/Completed/);
        assert.ok(el("msg").textContent.startsWith("Please wait. Do not disconnect USB. · "+(moduleWrites+1)+"/"+expectedModules+" · "));
        assert.ok(parseFloat(el("bar").style.width)>=75);
        assert.ok(parseFloat(el("bar").style.width)<100);
        moduleWrites++;
      }
      payload=[];
    }
    else if (h[0]===61 && page===65535) payload=[20,96,133,0,0,0,16,0,4];
    else if (h[0]===61 && page===65534) payload=[];
    else if (h[0]===61 && page>=2048) {
      const offset=(page-2048)*4096;
      const crc=crc32(raw.subarray(offset,offset+4096));
      payload=[crc&255,(crc>>>8)&255,(crc>>>16)&255,crc>>>24];
    } else if (h[0]===61) payload=raw.subarray(page*512,page*512+512);
    else return send(frame);
    const body=[...h,0,...payload];
    input.onmidimessage({data:[240,...pack7([0,89,73,body.length&255,body.length>>8,0,...body,
      ~body.reduce((sum,value)=>sum+value,0)&255]),247]});
  };
  Updater.prototype.serve=async (_,ufw)=>{
    const stage=0xba000, request=0xbcf00;
    raw.set(ufw.subarray(1024),stage);
    raw.fill(0,stage,stage+32);
    put16(stage+2,65535);
    put32(stage+4,stage);
    put32(stage+8,ufw.length-1024);
    raw.set([65,255,255,255],stage+12);
    raw.set(ascii.encode("LOADER.BIN"),stage+16);
    put16(stage,crc16(raw.subarray(stage+2,stage+32)));
    raw.fill(0,request,request+112);
    put16(request+2,0x5a0d);
    put16(request+4,0x5a01);
    put16(request+6,0x5441);
    raw.set(ascii.encode("ota-BlackBox_020"),request+8);
    put32(request+40,0xbd000);
    put32(request+44,117);
    raw.set(ascii.encode("ota.bin"),request+88);
    put32(request+72,stage);
    put16(request,crc16(raw.subarray(request+2,request+80)));
    identified.id={text:lib6Factory,model:"ota-COMPUTE-Factory"};
    return {finished:true};
  };
  Updater.prototype.write=async (_,transfer)=>{
    const lib=readLibrary(transfer.subarray(0,0x100000),"LIB6");
    assert.equal(lib.files.size,11);
    assert.deepEqual(lib.banks.map(b=>b.name),["DEFAULT","DREAM SYNTH"]);
    if (!attempt) {
      attempt=transfer;
      const pin=transfer.subarray(0x100420,0x100440);
      raw.set(pin,0xbcd00);
      raw.set(pin.map(value=>255-value),0xbcd20);
      // A newer unrelated copy must not determine Resume's NOR geometry.
      const saved=await entries.values().next().value.getFile();
      const foreign=new Uint8Array(await saved.arrayBuffer());
      foreign.set([20,96,235,0],8);
      foreign.set(new Uint8Array(await crypto.subtle.digest("SHA-256",foreign.subarray(0,-32))),foreign.length-32);
      const file=new Blob([foreign]);
      file.lastModified=Date.now();
      entries.set("other.compute-device",{kind:"file",getFile:async()=>file});
      return {finished:false};
    }
    assert.deepEqual(transfer,attempt);
    for (const [a,b] of [[0x4000,0xa3000],[0xa4000,0xa5000],[0xa6000,0xba000],[0xbf000,0xfd000]])
      raw.set(transfer.subarray(a,b),a);
    raw.fill(255,0xba000,0xbd000);
    restarted=true;
    identified.id={text:current.product,model:"BlackBox",version:976};
    identity=`COMPUTE|${current.version}|Legacy|LIB6|${current.llfxAbi}|${current.build}`;
    return {finished:true};
  };
  try {
    el("basic-modules").checked=false;
    const installing=el("install").onclick();
    const showTab=await Promise.race([hiddenApproval,installing]);
    assert.equal(typeof showTab,"function",el("msg").textContent);
    assert.equal(confirms,0);
    assert.equal(attempt,undefined);
    document.hidden=false;
    showTab();
    await installing;
    assert.match(el("msg").textContent,/resume with the same folder/);
    assert.ok(attempt);
    assert.equal(el("resume").disabled,false);
    assert.equal(el("basic-modules").checked,false);
    await el("resume").onclick();
    assert.match(el("msg").textContent,/Completed · Package sent/);
    assert.ok(el("msg").textContent.includes(current.displayLabel || current.version));
    assert.equal(confirms,1);
    assert.equal(moduleWrites,0);
    assert.equal(el("bar").style.width,"100.0%");
  } finally {
    output.send=send;
    Updater.prototype.serve=serve;
    Updater.prototype.write=write;
    Object.assign(TIMING,timing);
    delete window.showDirectoryPicker;
    document.addEventListener=addEventListener;
    delete document.hidden;
    delete globalThis.requestAnimationFrame;
    delete globalThis.confirm;
  }
}

console.log("PASS Dream direct stock install simulation, interrupted OTA resume, and factory library");
