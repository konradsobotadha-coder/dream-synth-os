#!/usr/bin/env python3
"""Wire the Dream-only DSP preset bridge into the existing checked USB preset transfer."""
from pathlib import Path
import shutil,sys
web=Path(sys.argv[1]);here=Path(__file__).resolve().parent
shutil.copyfile(here/'dream-preset.js',web/'dream-preset.js')
def edit(file,old,new):
 p=web/file;s=p.read_text();assert s.count(old)==1,(file,old);p.write_text(s.replace(old,new,1))
edit('editor.html','<button id="live-import">Import .llp</button>','<button id="live-import">Import .llp / Dream JSON</button>')
edit('editor.html','accept=".llp" hidden','accept=".llp,.json" hidden')
edit('editor.html','>Export saved</button>','>Export saved</button>\n          <button id="live-export-dream" title="Export saved DSP settings only; pedal scenes, gate, MIDI and captured Freeze audio are not exported">Export Dream JSON</button>')
edit('editor.js','readPreset,writePreset,writeWorkingPreset','readPreset,writePreset,validatePreset,resourceReader,writeWorkingPreset')
edit('editor.js','  function controls() {','''  const dreamUSB=()=>selectedDevice?.transport==="USB" && !selectedDevice.demo &&
    ["0.9.6-dream.0.6.0","0.9.6-dream.0.6.1"].includes(selectedDevice.firmwareInfo?.version) && selectedDevice.firmwareInfo?.abi==="1.6";
  async function dreamContext(link) {
    if(!dreamUSB()) throw Error("Dream JSON requires Dream Synth OS 0.6.x over USB.");
    const {loadBuild,defaultVersion}=await import("./catalog.js");
    const {factoryKit}=await loadBuild(defaultVersion,null);
    if(!factoryKit) throw Error("Verified Dream factory kit missing.");
    return {images:factoryKit.images,installed:await installedEffects(link)};
  }
  function controls() {''')
edit('editor.js','    $("live-export").disabled=!used || wireless;','''    $("live-export").disabled=!used || wireless;
    if($("live-export-dream")) $("live-export-dream").disabled=!ready || !used || !dreamUSB();''')
edit('editor.js','  $("live-import").onclick=()=>','''  if($("live-export-dream")) $("live-export-dream").onclick=()=>{
    if(!dreamUSB() || !state || locked || working) return;
    const slot=dest(),gen=state.bank;
    if(names[slot]==null) return;
    transact(async link=>{
      const {images,installed}=await dreamContext(link);
      const {decodeDreamPreset,verifyDreamModules}=await import("./dream-preset.js");
      const obj=decodeDreamPreset(await readPreset(link,slot+1,gen),images,installed);
      await verifyDreamModules(obj,images,installed,e=>resourceReader(link,e));
      saveFile(JSON.stringify(obj,null,2)+"\\n","Dream-preset-"+presetNumber(slot)+".json");
      return "Exported DSP settings only; native LLP retains pedal-specific data.";
    });
  };
  $("live-import").onclick=()=>''')
edit('editor.js','    if (![448,456,584,712,748,1260].includes(file.size)) {status("Select an LLP preset file.");return;}','''    const json=/\\.json$/i.test(file.name);
    if(json && (!dreamUSB() || file.size<2 || file.size>=4096)) {status("Select a Dream JSON file under 4 KiB on a Dream USB device.");return;}
    if(!json && ![448,456,584,712,748,1260].includes(file.size)) {status("Select an LLP preset file.");return;}''')
edit('editor.js','      transact(async link=>writePreset(link,slot+1,gen,new Uint8Array(await file.arrayBuffer())));','''      transact(async link=>{
        if(!json) return writePreset(link,slot+1,gen,new Uint8Array(await file.arrayBuffer()));
        const {images,installed}=await dreamContext(link);
        const {encodeDreamPreset,verifyDreamModules}=await import("./dream-preset.js");
        const name=file.name.replace(/\\.json$/i,"").replace(/[^ -~]/g,"_").trim().slice(0,16)||"DREAM PRESET";
        const obj=JSON.parse(await file.text());
        const preset=encodeDreamPreset(obj,name,images,installed);
        await verifyDreamModules(obj,images,installed,e=>resourceReader(link,e));
        await validatePreset(link,preset);
        await writePreset(link,slot+1,gen,preset);
        return "Imported Dream DSP settings into saved slot.";
      });''')
