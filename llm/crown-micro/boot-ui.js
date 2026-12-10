const c=document.getElementById("screen"),s=document.getElementById("status"),start=document.getElementById("start"),retry=document.getElementById("recheck"),state=document.getElementById("gpu-state");
let running=false,busy=false;
function gpuState(label,color){state.textContent=label;state.style.color=color}
function pending(label){
 busy=true;start.disabled=true;retry.disabled=true;retry.hidden=true;
 gpuState(label,"#eac96a");
}
function available(){
 busy=false;start.disabled=false;retry.disabled=false;retry.hidden=true;
 gpuState("GPU READY · VERIFIED","#8cff8c");
}
function unavailable(err){
 busy=false;running=false;start.disabled=true;retry.disabled=false;retry.hidden=false;
 const msg=String(err?.message||err);
 const missing=/not installed|version missing/i.test(msg);
 const corrupt=/integrity|manifest mismatch|SHA-256|ABI mismatch|Unexpected imports/i.test(msg);
 gpuState(missing?"GPU NOT INSTALLED":corrupt?"GPU INTEGRITY FAILED":"GPU UNAVAILABLE","#ff7777");
 s.textContent="RAITH GPU: FAIL | "+msg+"\nInstall/repair the original raith-crown.wasm, then RECHECK GPU.";
}
async function checkGPU(){
 if(busy||running)return false;
 pending("DETECTING GPU...");
 s.textContent="Checking local RAITH runtime...";
 try{
   const t=performance.now(),v=await readStorage();
   available();
   s.textContent="RAITH GPU: PASS | IndexedDB | "+v.integrity+" PASS\n"+v.b.length+" bytes | 800 × 480 RGB565 | Check: "+Math.round(performance.now()-t)+" ms\nClick START RAITH.";
   return true;
 }catch(err){unavailable(err);return false}
}
retry.onclick=checkGPU;
function appFailed(err){
 running=false;available();
 s.textContent="RAITH APP: FAIL\n"+String(err?.message||err);
}
start.onclick=async()=>{
 if(busy||running||start.disabled)return;
 const boot=performance.now();pending("STARTING GPU...");
 let v;try{v=await readStorage()}catch(err){unavailable(err);return}
 busy=false;running=true;gpuState("GPU ACTIVE","#8cff8c");
 try{launch(v,boot)}catch(err){appFailed(err)}
};
