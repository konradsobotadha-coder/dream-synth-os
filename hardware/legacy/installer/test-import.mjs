// SPDX-License-Identifier: GPL-3.0-only
// Module graph smoke test in Node; DOM/MIDI are not connected.
import assert from "node:assert/strict";
const elements=new Map();
globalThis.document={getElementById(id){if(!elements.has(id))elements.set(id,{});return elements.get(id);}};
globalThis.window={addEventListener(){}};
await import("./install.mjs");
assert.equal(typeof elements.get("connect").onclick,"function");
assert.equal(typeof elements.get("install").onclick,"function");
assert.equal(typeof elements.get("verify-ports").onclick,"function");
assert.equal(typeof elements.get("midi-in").onchange,"function");
console.log("PASS browser adapter module graph and event registration (no device)");
