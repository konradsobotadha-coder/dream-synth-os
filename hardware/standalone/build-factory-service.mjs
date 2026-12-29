// SPDX-License-Identifier: GPL-3.0-only
// Build a factory-only service that accepts exactly the qualified library seed.
// Retain upstream source CRC, transaction pin, protected-range and readback checks.
import assert from "node:assert/strict";
import {readFileSync as read, writeFileSync as write, copyFileSync as copy} from "node:fs";
import {execFileSync} from "node:child_process";
import {createHash} from "node:crypto";
import {pages6} from "../../web/lib6.js";
import {crc32} from "../../web/stock-assets.js";
import {checkBank} from "./factory-image.mjs";
const seed=new Uint8Array(read(process.argv[2]));
assert.equal(seed.length,1048576);
checkBank(seed);
const pages=[...pages6,161,162];
const pinned=pages.map(p=>[p,seed.subarray(p*4096,(p+1)*4096)])
  .filter(([,b])=>b.some(v=>v!==255));
assert(pinned.length>=4 && pinned.length<=152);
const replace=(path,old,next)=>{
  const s=read(path,"utf8");
  assert(s.includes(old)&&s.indexOf(old)===s.lastIndexOf(old),path+": upstream drift");
  write(path,s.replace(old,next));
};
const old="    // A clean install has just two identical directories and one bank journal.\n    if (a==0xbf000 || a==0xc0000) {\n        if (ota_rd32(p)!=0x3642494cu || ota_rd32(p+4)!=1 || ota_rd32(p+8)!=~1u ||\n            ota_rd32(p+3044)!=0x01900601 || ota_rd32(p+3060)!=1 ||\n            p[3064] || p[3065]!=7 || !ota_memeq(p+3068,(const uint8_t *)\"DEFAULT\",7) ||\n            ota_crc16(p+4,3376,0)!=ota_rd32(p+3380) || !erased(p+3384,712)) return 0;\n    } else if (a==0x9a000) {\n        if (!erased(p,3840) || ota_rd32(p+3840)!=0x3144494d ||\n            stock_crc(0,p+3840,20)!=ota_rd32(p+3860) || !erased(p+3864,232)) return 0;\n    } else if (a==0xa1000) {\n        if (ota_rd32(p)!=0x364c4e4au || ota_rd32(p+12)!=1 ||\n            stock_crc(0,p,176)!=ota_rd32(p+176) || !erased(p+180,3916)) return 0;\n    } else if (a>=0x54000 && backup_range(a) && !erased(p,ST_BLOCK)) return 0;";
const panel=old.slice(old.indexOf("    } else if (a==0x9a000)"),old.indexOf("    } else if (a==0xa1000)"))
  .replace("    } else if","    if");
const cases=pinned.map(([p,b])=>"        case 0x"+(p*4096).toString(16)+": if (stock_crc(0,p,ST_BLOCK)!=0x"+crc32(b).toString(16)+"u) return 0; break;").join("\n");
replace("firmware/loader/backup.h",old,
  "    // Factory-only exact seed page pins; every other library page must be erased.\n"+panel+
  "    } else if (a>=0x54000 && backup_range(a)) {\n        switch (a) {\n"+cases+
  "\n        default: if (!erased(p,ST_BLOCK)) return 0;\n        }\n    }");
replace("firmware/loader/loader.c",'#define FELUCCA_ID "ota-COMPUTE-Factory_014"','#define FELUCCA_ID "ota-DREAMOS-Factory_001"');
execFileSync("sh",["tools/build-stock.sh","factory","modern","factory6"],{stdio:"inherit"});
const file="build/factory-factory6-modern/stock-020.bin", bytes=read(file);
assert(bytes.length>8192&&bytes.length<=11520);
const hash=createHash("sha256").update(bytes).digest("hex");
copy(file,"web/ota-dreamos-factory-001.bin");
replace("web/stock-plan.js",'export const lib6Factory="ota-COMPUTE-Factory_014";','export const lib6Factory="ota-DREAMOS-Factory_001";');
replace("web/stock-plan.js",'["Factory_014","Factory_014","f68babd8c4f060202aa3a53817fb2c114eef871f99f1441dd2a295c3342e3272"]','["Factory_014","Factory_014","'+hash+'"]');
replace("web/stock-plan.js",'({role:"ota-COMPUTE-"+old,id:"ota-COMPUTE-"+id,hash,\n  file:id.toLowerCase().replace("_","-")+".bin"})','(old==="Factory_014"?{role:lib6Factory,id:lib6Factory,hash,file:"ota-dreamos-factory-001.bin"}:{role:"ota-COMPUTE-"+old,id:"ota-COMPUTE-"+id,hash,\n  file:id.toLowerCase().replace("_","-")+".bin"})');
console.log("Pinned",pinned.length,"nonempty factory library pages; native service",bytes.length,"bytes, SHA256",hash);
