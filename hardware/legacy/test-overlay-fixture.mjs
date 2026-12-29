// SPDX-License-Identifier: GPL-3.0-only
import assert from "node:assert/strict";
import {overlayFixture} from "./overlay-fixture.mjs";
const range=(a,b)=>Array.from({length:b-a},(_,i)=>a+i);
const pages=[191,192,...range(84,154),...range(155,161),164,...range(166,186),
  ...range(193,223),229,...range(231,238),...range(240,253)];
const protectedSectors=[0,1,2,3,163,165,186,187,188,189,190,223,230,238,239,253,254,255];
const base=new Uint8Array(1048576).fill(0xa5);
const library=new Uint8Array(1048576).fill(0x5a);
const target=overlayFixture(base,library,pages,protectedSectors);
for(let s=0;s<256;s++)assert(target.subarray(s*4096,(s+1)*4096).every(x=>x===((pages.includes(s)||s===161||s===162)?0x5a:0xa5)));
assert(base.every(x=>x===0xa5));
assert.throws(()=>overlayFixture(base,library,[...pages.slice(0,-1),72],protectedSectors),/Unsafe LIB6/);
assert.throws(()=>overlayFixture(base,library,[...pages.slice(0,-1),154],protectedSectors),/Unsafe LIB6/);
assert.throws(()=>overlayFixture(base,library,[...pages.slice(0,-1),253],protectedSectors),/Unsafe LIB6/);
assert.throws(()=>overlayFixture(base,library,[...pages.slice(0,-1),191],protectedSectors),/sector count/);
assert.throws(()=>overlayFixture(base,library,[...pages.slice(0,-1),161],protectedSectors),/Journal/);
assert.throws(()=>overlayFixture(base,library,[...pages.slice(0,-1),224],protectedSectors),/pinned LIB6/);
assert.throws(()=>overlayFixture(base.slice(1),library,pages,protectedSectors),/base size/);
console.log("PASS: synthetic NOR overlay, every sector, application and panel preserved, invalid ranges rejected");
