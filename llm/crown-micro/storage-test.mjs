import assert from "node:assert/strict";
import {readFile} from "node:fs/promises";
import {webcrypto} from "node:crypto";
import vm from "node:vm";
const root=new URL("../../.pio/build/LLM/crown-micro/",import.meta.url);
const read=name=>readFile(new URL(name,root));
const manifest=JSON.parse(await read("manifest.json")),bytes=await read("raith.wasm");
assert.deepEqual(await read("raith-crown.wasm"),bytes,"legacy alias must match canonical RAITH driver");
const records=new Map();let exists=false,writes=0,reads=0;
const defer=fn=>queueMicrotask(fn);
const indexedDB={open(name,version){
 assert.equal(name,"RAITH_GPU");assert.equal(version,1);
 const r={};defer(()=>{
 let aborted=false;
 const db={close(){},objectStoreNames:{contains:k=>exists&&k==="runtime"},createObjectStore(k){assert.equal(k,"runtime");exists=true},transaction(k,mode){
 assert.equal(k,"runtime");const tx={objectStore(){return {
 get(key){assert.equal(mode,"readonly");reads++;const q={};defer(()=>{q.result=structuredClone(records.get(key));q.onsuccess()});return q},
 put(value,key){assert.equal(mode,"readwrite");writes++;records.set(key,structuredClone(value));defer(()=>tx.oncomplete())}
 }} };return tx;
 }};
 r.result=db;r.transaction={abort(){aborted=true}};
 if(!exists)r.onupgradeneeded?.();
 if(aborted){r.error=Error("No database");r.onerror();}else r.onsuccess();
 });return r;
}};
function host(html){
 const ui=Object.fromEntries(["status","progress","install","file","check","start","recheck","gpu-state","repair","repair-panel"].filter(k=>html.includes('id="'+k+'"')).map(k=>[k,{textContent:"",disabled:false,style:{},hidden:k==="repair-panel"}]));
 let frame,next;
 const canvas={width:800,height:480,style:{display:"none"},getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4)}},putImageData(img){frame=Buffer.from(img.data)}}},getBoundingClientRect(){return {left:0,top:0,width:800,height:480}},focus(){},setPointerCapture(){},hasPointerCapture(){return true}};
 const context={indexedDB,crypto:webcrypto,Uint8Array,WebAssembly,performance,atob,Blob,Response,DecompressionStream,document:{getElementById:id=>id==="screen"?canvas:ui[id]||null},requestAnimationFrame:fn=>{next=fn}};
 const ready=vm.runInNewContext(html.split("<script>")[1].split("</script>")[0],context);
 return {ui,canvas,ready,frame:()=>frame,next:()=>next};
}
const installer=(await read("raith-install.html")).toString(),manual=(await read("raith-install-file.html")).toString(),loader=(await read("raith-crown-installed.html")).toString();
assert.ok(!/\batob\(|\bfetch\(|readwrite|createObjectStore|\.put\(/.test(loader));
assert.ok(!/\bfetch\(/.test(installer));assert.match(manual,/payload=""/);
let app=host(loader);await app.ready;assert.match(app.ui.status.textContent,/FAIL/);assert.equal(app.ui.start.disabled,true);assert.match(app.ui["gpu-state"].textContent,/NOT INSTALLED/);assert.equal(exists,false);
let setup=host(installer);await setup.ready;assert.match(setup.ui.status.textContent,/FAIL/);await setup.ui.install.onclick();assert.match(setup.ui.status.textContent,/PASS.*SHA-256/);assert.equal(setup.ui.progress.value,100);
const key=manifest.installation.key;assert.deepEqual(Buffer.from(records.get(key).bytes),bytes);assert.equal(writes,1);
await setup.ui.check.onclick();assert.match(setup.ui.status.textContent,/PASS/);assert.equal(writes,1);
await app.ui.recheck.onclick();assert.equal(app.ui.start.disabled,false);assert.equal(app.canvas.style.display,"none");await app.ui.start.onclick();assert.equal(app.canvas.style.display,"block");assert.equal(app.ui.start.textContent,"GPU RUNNING");assert.equal(app.ui.start.disabled,true);assert.match(app.ui.status.textContent,/PASS.*[\s\S]*IndexedDB/);
assert.ok(app.frame().some((v,i)=>i%4!==3&&v!==255));assert.equal(writes,1);
const first=app.frame();app.canvas.onpointerdown({pointerId:1,clientX:500,clientY:300});app.next()(performance.now()+16);assert.notDeepEqual(app.frame(),first);
app.canvas.onpointerup({pointerId:1,clientX:500,clientY:300});const touched=app.frame();app.canvas.onkeydown({key:"ArrowRight",preventDefault(){}});app.next()(performance.now()+100);assert.notDeepEqual(app.frame(),touched);
records.get(key).bytes[0]^=1;app=host(loader);await app.ready;assert.equal(app.ui.start.disabled,true);assert.match(app.ui.status.textContent,/FAIL.*[\s\S]*integrity mismatch/);assert.equal(writes,1);
setup=host(manual);await setup.ready;setup.ui.file.files=[{arrayBuffer:async()=>bytes.buffer.slice(bytes.byteOffset,bytes.byteOffset+bytes.byteLength)}];await setup.ui.file.onchange();assert.match(setup.ui.status.textContent,/PASS/);assert.equal(writes,2);
assert.ok(reads>=4);console.log("PASS: verified install, independent read-only context, real framebuffer/input, missing/corrupt runtime, manual fallback; mock IndexedDB");

for(const name of ["raith-app-installed.html","raith-maze-installed.html","raith-hello-installed.html"]){
 const html=(await read(name)).toString();
 assert.ok(!/\batob\(|\bfetch\(|readwrite|createObjectStore|\.put\(/.test(html));
 const game=host(html);await game.ready;assert.equal(game.ui.start.disabled,false);assert.match(game.ui["gpu-state"].textContent,/READY/);assert.equal(game.canvas.style.display,"none");await game.ui.start.onclick();assert.equal(game.canvas.style.display,"block");assert.equal(game.ui.start.textContent,"GPU RUNNING");
 assert.match(game.ui.status.textContent,/RAITH GPU: PASS/);
 const first=game.frame();assert.ok(first.some((v,i)=>i%4!==3&&v!==0));
 if(name.includes("maze")){
 assert.match(game.ui.status.textContent,/MAZE CHASE/);
 game.canvas.onkeydown({code:"ArrowRight",preventDefault(){}});
 const start=performance.now();for(let i=1;i<=5;i++)game.next()(start+i*100);
 game.canvas.onkeyup({code:"ArrowRight",preventDefault(){}});
 assert.notDeepEqual(game.frame(),first,"Maze moves using real GPU");
 }else if(name.includes("hello")){
 assert.match(game.ui.status.textContent,/HELLO WORLD/);
 const rgba=game.frame();let white=0,cyan=0;
 for(let i=0;i<rgba.length;i+=4){if(rgba[i]===255&&rgba[i+1]===255&&rgba[i+2]===255)white++;if(rgba[i]<110&&rgba[i+1]>200&&rgba[i+2]===255)cyan++;}
 assert.ok(white>1000&&cyan>1000,"Real large vector text in framebuffer");
 }else{
 game.canvas.onpointerdown({pointerId:1,clientX:500,clientY:300});game.next()(performance.now()+16);assert.notDeepEqual(game.frame(),first);
 }
 assert.equal(writes,2);
 console.log(name+": PASS: real WASM framebuffer/input, read-only installed runtime");
}

for(const name of ["raith-app-recovery.html","raith-crown-recovery.html","raith-hello-recovery.html"]){
 records.delete(key);
 const html=(await read(name)).toString();
 assert.ok(!/\batob\(|\bfetch\(/.test(html));
 const game=host(html);await game.ready;assert.equal(game.ui.start.disabled,true);assert.equal(game.ui["repair-panel"].hidden,false);assert.equal(game.ui.repair.disabled,false);assert.equal(game.canvas.style.display,"none");
 const before=writes;
 game.ui.repair.files=[{arrayBuffer:async()=>new Uint8Array([0]).buffer}];await game.ui.repair.onchange();assert.equal(writes,before);
 game.ui.repair.files=[{arrayBuffer:async()=>bytes.buffer.slice(bytes.byteOffset,bytes.byteOffset+bytes.byteLength)}];await game.ui.repair.onchange();assert.equal(writes,before+1);
 assert.equal(game.ui.start.disabled,false);assert.equal(game.ui["repair-panel"].hidden,true);assert.equal(game.ui.repair.disabled,true);assert.equal(game.canvas.style.display,"none");await game.ui.start.onclick();assert.ok(game.frame());assert.equal(game.canvas.style.display,"block");assert.equal(game.ui.start.textContent,"GPU RUNNING");assert.equal(game.ui["repair-panel"].hidden,true);
 assert.equal(writes,before+1);
 const readyGame=host(html);await readyGame.ready;assert.equal(readyGame.ui["repair-panel"].hidden,true);assert.equal(readyGame.canvas.style.display,"none");assert.equal(readyGame.ui.start.textContent,"START RAITH");assert.equal(writes,before+1);
 console.log(name+": PASS: explicit local repair, automatic check, hidden repair when ready, framebuffer only after launch");
}
// Loss of storage between preflight and START is detected again, not hidden by a cached instance.
const lost=host(loader);await lost.ready;records.delete(key);await lost.ui.start.onclick();assert.equal(lost.ui.start.disabled,true);assert.match(lost.ui["gpu-state"].textContent,/NOT INSTALLED/);

// Mobile: no file input, explicit one-click install, read-only preflight and real framebuffer.
for(const name of ["raith-crown-mobile.html","raith-app-mobile.html"]){
 records.delete(key);
 const html=(await read(name)).toString();
 assert.ok(!/<input|\bfetch\(/.test(html));
 assert.ok(!html.includes("__PACKED64__"));
 const before=writes;
 const game=host(html);await game.ready;
 assert.equal(writes,before);
 assert.equal(game.ui.start.disabled,true);
 assert.equal(game.ui.repair.disabled,false);
 await game.ui.repair.onclick();
 assert.equal(writes,before+1);
 assert.deepEqual(Buffer.from(records.get(key).bytes),bytes);
 assert.equal(game.ui.start.disabled,false);
 assert.equal(game.ui["repair-panel"].hidden,true);
 await game.ui.start.onclick();
 assert.ok(game.frame());
 assert.equal(game.ui.start.textContent,"GPU RUNNING");
 const second=host(html);await second.ready;
 assert.equal(second.ui.start.disabled,false);
 assert.equal(second.ui.repair.disabled,true);
 assert.equal(writes,before+1);
 console.log(name+": PASS: explicit embedded install, no picker, verified runtime, real frame, reuse");
}
