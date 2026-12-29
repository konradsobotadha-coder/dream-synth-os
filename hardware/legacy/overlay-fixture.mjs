// SPDX-License-Identifier: GPL-3.0-only
// Strictly offline. Only the pinned LIB6 storage pages may be replaced
// in the emulator-generated physical image. No device I/O.
import assert from "node:assert/strict";
const SECTOR=4096, SIZE=1048576, APP_END=84;
const range=(a,b)=>Array.from({length:b-a},(_,i)=>a+i);
const PINNED_LIB6=new Set([191,192,...range(84,154),...range(155,161),164,...range(166,186),
  ...range(193,223),229,...range(231,238),...range(240,253)]);
export function overlayFixture(base, library, pages, protectedSectors) {
  assert(base instanceof Uint8Array && base.length===SIZE,"Invalid emulator base size");
  assert(library instanceof Uint8Array && library.length===SIZE,"Invalid synthetic library size");
  assert(Array.isArray(pages) && pages.length===150 && new Set(pages).size===150,"Invalid LIB6 sector count");
  // LIB6 stores bank selection and work state in a separate two-sector journal.
  // This is a factory test fixture, not a user-data-preserving update.
  assert(!pages.includes(161) && !pages.includes(162),"Journal must be separate from LIB6 pages");
  const allowed=new Set([...pages,161,162]), blocked=new Set(protectedSectors);
  for(const p of allowed) {
    assert(Number.isInteger(p) && p>=APP_END && p<256 && !blocked.has(p) && p!==154,
      "Unsafe LIB6 sector: "+p);
  }
  assert(pages.every(p=>PINNED_LIB6.has(p)),"Unexpected sector outside the pinned LIB6 layout");
  assert(allowed.has(191) && allowed.has(192),"Missing LIB6 directory copies");
  const target=base.slice();
  for(const p of allowed)target.set(library.subarray(p*SECTOR,(p+1)*SECTOR),p*SECTOR);
  for(let p=0;p<256;p++){
    const expected=(allowed.has(p)?library:base).subarray(p*SECTOR,(p+1)*SECTOR);
    const actual=target.subarray(p*SECTOR,(p+1)*SECTOR);
    // Compare booleans rather than dumping a large image into a CI assertion.
    assert(actual.every((b,i)=>b===expected[i]),"Sector readback mismatch: "+p);
  }
  return target;
}
