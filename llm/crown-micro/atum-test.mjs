import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {gunzipSync} from "node:zlib";
import {webcrypto,createHash} from "node:crypto";
import {Script} from "node:vm";
const root=new URL("./",import.meta.url),read=n=>readFileSync(new URL(n,root),"utf8");
const pin=JSON.parse(read("atum-pin.json")),manifest=pin.manifest;
const atum=process.argv[2];if(!atum)throw Error("Pass pinned ATUM checkout directory");
const ar=p=>readFileSync(atum+"/"+p,"utf8");
assert.equal(read("atum-bootstrap.js"),ar("storage/bootstrap.js"));
const upstream=JSON.parse(ar("payload/manifest.json"));
for(const k of ["schema","abi","kind","bytes","fnv1a32","sha256"])assert.equal(manifest[k],upstream[k]);
const bytes=new Uint8Array(gunzipSync(Buffer.from(ar("payload/raith-crown.gzip.b64").trim(),"base64")));
assert.equal(createHash("sha256").update(bytes).digest("hex"),manifest.sha256);
const canonical=new Uint8Array(JSON.parse(ar("demo/atum.html").match(/new Uint8Array\((\[[\d,\s]+\])\)/)[1]));
const legacy=Uint8Array.from([0,97,115,109,1,0,0,0,1,5,1,96,0,1,127,3,2,1,0,5,3,1,0,2,6,8,1,127,1,65,128,136,4,11,7,24,2,6,109,101,109,111,114,121,2,0,11,107,104,101,112,114,97,95,98,111,111,116,0,0,10,7,1,5,0,65,183,38,11]);
const html=read("raith-app.html");
assert.doesNotMatch(html,/\bfetch\(|\batob\(|readwrite|createObjectStore|RAITH_GPU/);
const source=html.match(/<script>([\s\S]*?)<\/script>/)[1];
async function run({old=false,missing=false,corrupt=false,badBoot=false,app=null}={}){
 const nodes={},calls=[],frames=[];let next;
 const dbName=old?"KHEPRA_BOOT":"ATUM_BOOT";
 const data={"stage0-v1":{bytes:badBoot?new Uint8Array(67):old?legacy:canonical}};
 if(!missing)data["raith-v1"]={manifest,bytes:corrupt?new Uint8Array(bytes.length):bytes};
 const indexedDB={open(name){
  calls.push("open:"+name);const r={};queueMicrotask(()=>{
   if(name!==dbName){r.transaction={abort(){calls.push("abort:"+name);r.onerror()}};r.onupgradeneeded();return}
   r.result={close(){},transaction(store,mode){assert.equal(store,"modules");assert.equal(mode,"readonly");
    const tx={objectStore(){return {get(key){const q={};queueMicrotask(()=>{q.result=data[key];q.onsuccess();tx.oncomplete()});return q}}}};return tx}};
   r.onsuccess();
  });return r
 }};
 const document={getElementById(id){return nodes[id]??={style:{display:"none"},getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4)}},putImageData(img){frames.push(Buffer.from(img.data))}}},getBoundingClientRect(){return {left:0,top:0,width:800,height:480}},focus(){},setPointerCapture(){},hasPointerCapture(){return true}}}};
 const code=app?source.replace(/\/\/ BEGIN APPLICATION[\s\S]*?\/\/ END APPLICATION/,app):source;
 await new Script(code).runInNewContext({document,indexedDB,crypto:webcrypto,WebAssembly,Uint8Array,ArrayBuffer,Blob,performance,requestAnimationFrame:fn=>{next=fn}});
 return {nodes,frames,calls,next:()=>next};
}
for(const old of [false,true]){
 const r=await run({old});assert.match(r.nodes["gpu-state"].textContent,/GPU ACTIVE/);assert.match(r.nodes.status.textContent,/RAITH GPU: PASS/);assert.equal(r.nodes.retry.hidden,true);assert.equal(r.nodes.diagnostics.open,false);assert.equal(r.frames.length,1);assert.ok(r.frames[0].some((v,i)=>i%4!==3&&v!==255));
 r.nodes.screen.onpointerdown({pointerId:1,clientX:500,clientY:300});r.next()(performance.now()+16);assert.notDeepEqual(r.frames[0],r.frames[1]);
 if(old)assert.ok(r.calls.includes("abort:ATUM_BOOT")&&r.calls.includes("open:KHEPRA_BOOT"));
}
for(const cfg of [{missing:true},{corrupt:true},{badBoot:true}]){
 const r=await run(cfg);assert.match(r.nodes.status.textContent,/FAIL/);assert.equal(r.nodes.retry.hidden,false);assert.equal(r.nodes.diagnostics.open,true);assert.equal(r.frames.length,0);
}
const maze=await run({old:true,app:read("maze-chase.js")});
assert.match(maze.nodes.status.textContent,/MAZE CHASE/);assert.equal(maze.frames.length,1);
maze.nodes.screen.onkeydown({code:"ArrowRight",preventDefault(){}});const t=performance.now();for(let i=1;i<=5;i++)maze.next()(t+i*100);
assert.notDeepEqual(maze.frames[0],maze.frames.at(-1));
console.log("PASS | ATUM canonical and legacy boot, real RAITH framebuffer/input, generic app replacement, missing/corrupt fail closed");
