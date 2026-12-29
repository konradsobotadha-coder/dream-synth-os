// SPDX-License-Identifier: GPL-3.0-only
import assert from "node:assert/strict";
import {installTransaction,requireTarget,BASELINE,selectedPair,defaultPort,requestConfirmation} from "./core.mjs";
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

const input={id:"black-in",state:"connected"},output={id:"black-out",state:"connected"};
const other={id:"windows-midi",state:"connected"};
const access={inputs:new Map([[input.id,input],[other.id,other]]),outputs:new Map([[output.id,output],[other.id,other]])};
assert.equal(defaultPort(access.inputs,""),"");
assert.equal(defaultPort(access.inputs,input.id),input.id);
assert.deepEqual(selectedPair(access,input.id,output.id),{input,output});
assert.throws(()=>selectedPair(access,"",output.id));
input.state="disconnected";
assert.throws(()=>selectedPair(access,input.id,output.id));
assert.equal(defaultPort(access.inputs,input.id),other.id);
console.log("PASS: explicit port selection with unrelated MIDI drivers, disconnected port refusal");

for(const choice of [false,true]){
  const panel={hidden:true},yes={disabled:true},no={disabled:true};let shown=0,settled=false;
  const decision=requestConfirmation(panel,yes,no,()=>shown++).then(v=>{settled=true;return v});
  await Promise.resolve();
  assert.equal(settled,false);assert.equal(shown,1);assert.equal(panel.hidden,false);
  assert.equal(yes.disabled,false);assert.equal(no.disabled,false);
  (choice?yes:no).onclick();
  assert.equal(await decision,choice);assert.equal(panel.hidden,true);
  assert.equal(yes.disabled,true);assert.equal(no.disabled,true);
  assert.equal(yes.onclick,null);assert.equal(no.onclick,null);
}
console.log("PASS: explicit in-page confirmation waits for user, cancel and confirm, no browser popup");
