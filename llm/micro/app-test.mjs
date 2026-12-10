import assert from "node:assert/strict";
import {readFile} from "node:fs/promises";
import vm from "node:vm";
const out=new URL("../../.pio/build/LLM/micro/",import.meta.url);
const html=await readFile(new URL("raith-app-inline.html",out),"utf8");
assert.ok(!html.includes("__CHUNKS__")&&!html.includes("__BYTES__")&&!html.includes("__FNV__"));
assert.ok(!/<input|\bfetch\s*\(/i.test(html));
let pixels,frames=0,next;
const status={textContent:""}, canvas={width:800,height:480,
 getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4)}},putImageData(image){pixels=Buffer.from(image.data);frames++;}}},
 getBoundingClientRect(){return {left:0,top:0,width:800,height:480}},focus(){},setPointerCapture(){},hasPointerCapture(){return true}
};
const sandbox={document:{getElementById:id=>id==="status"?status:canvas},atob,Uint8Array,WebAssembly,performance,requestAnimationFrame:fn=>{next=fn;return 1}};
vm.runInNewContext(html.slice(html.indexOf("<script>")+8,html.lastIndexOf("</script>")),sandbox);
assert.match(status.textContent,/PASS/);assert.equal(frames,1);
const offset=(240*800+400)*4;assert.deepEqual([...pixels.subarray(offset,offset+4)],[0,0,255,255]);
const first=pixels;canvas.onpointerdown({pointerId:1,clientX:500,clientY:300});next(performance.now()+16);
assert.notDeepEqual(pixels,first);assert.equal(frames,2);
console.log("RAITH generic inline app: PASS (automatic first frame, real RGB565, touch)");
