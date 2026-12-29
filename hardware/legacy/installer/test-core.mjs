// SPDX-License-Identifier: GPL-3.0-only
import assert from "node:assert/strict";
import {installTransaction,requireTarget,BASELINE} from "./core.mjs";
const info={product:"COMPUTE",version:"0.9.6",profile:"Legacy",layout:"LIB6",abi:"1.6",build:BASELINE};
assert.equal(requireTarget("BlackBox_976",info,"0123456789ab"),"baseline");
assert.throws(()=>requireTarget("BlackBox_977",info,"0123456789ab"));
assert.throws(()=>requireTarget("BlackBox_976",{...info,build:"unknown"},"0123456789ab"));
assert.throws(()=>requireTarget("BlackBox_976",{...info,abi:"1.5"},"0123456789ab"));
function fixture(fail,stage="baseline"){
  const order=[];const first={stage};
  const wrap=(name,value)=>async()=>{order.push(name);if(fail===name)throw Error(name);return value;};
  return {order,ops:{bundle:wrap("bundle",{}),probe:wrap("probe",first),preflight:wrap("preflight"),
    backup:wrap("backup",{verified:fail!=="unverified"}),confirm:wrap("confirm",fail!=="cancel"),
    recheck:wrap("recheck"),flash:wrap("flash",{stage:fail==="bad-reboot"?"baseline":"candidate"}),
    provision:wrap("provision"),verify:wrap("verify")}};
}
for(const fail of ["bundle","probe","preflight","backup","unverified","recheck","bad-reboot","flash","provision","verify"]){
  const f=fixture(fail);await assert.rejects(installTransaction(f.ops));
  if(["bundle","probe","preflight","backup","unverified","recheck"].includes(fail))assert(!f.order.includes("flash"));
  if(["flash","bad-reboot"].includes(fail))assert(!f.order.includes("provision"));
}
const cancelled=fixture("cancel");assert.deepEqual(await installTransaction(cancelled.ops),{status:"cancelled"});assert(!cancelled.order.includes("flash"));
const good=fixture();assert.equal((await installTransaction(good.ops)).status,"verified");
assert.deepEqual(good.order,["bundle","probe","preflight","backup","confirm","recheck","flash","preflight","provision","verify"]);
const resume=fixture(null,"candidate");assert.equal((await installTransaction(resume.ops)).status,"verified");assert(!resume.order.includes("flash"));
console.log("PASS: fail-closed installer transaction, backup, cancel, restart, retry and readback gates");
