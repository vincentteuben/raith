import assert from "node:assert/strict";
import {readFile} from "node:fs/promises";
import {gunzipSync} from "node:zlib";
import {createHash} from "node:crypto";
import vm from "node:vm";
const out=new URL("../../.pio/build/LLM/crown-micro/",import.meta.url);
const read=name=>readFile(new URL(name,out));
const bytes=await read("raith-crown.wasm");
const manifest=JSON.parse(await read("manifest.json"));
const compressed=Buffer.from((await read("raith-crown.gz.b64")).toString().trim(),"base64");
assert.equal(compressed.length,manifest.gzip_bytes);
assert.equal(createHash("sha256").update(compressed).digest("hex"),manifest.gzip_sha256);
assert.deepEqual(gunzipSync(compressed),bytes);
assert.ok(compressed.length<bytes.length);
const html=(await read("raith-crown-inline.html")).toString();
assert.ok(!html.includes("__GZIP_")&&!html.includes("__SHA256__")&&!html.includes("__FNV__")&&!html.includes("__BYTES__"));
assert.ok(!/<input|\bfetch\s*\(/i.test(html));
let pixels, next, frames=0;
const status={textContent:""}, canvas={width:800,height:480,
    getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4)}},putImageData(image){pixels=Buffer.from(image.data);frames++;}}},
    getBoundingClientRect(){return {left:0,top:0,width:800,height:480}},focus(){},setPointerCapture(){},hasPointerCapture(){return true}
};
const sandbox={document:{getElementById:id=>id==="status"?status:canvas},atob,Uint8Array,Blob,Response,DecompressionStream,WebAssembly,crypto:globalThis.crypto,performance,requestAnimationFrame:fn=>{next=fn;return 1},console};
const script=html.slice(html.indexOf("<script>")+8,html.lastIndexOf("</script>"));
await vm.runInNewContext(script,sandbox);
assert.equal(typeof next,"function",status.textContent);
assert.match(status.textContent,/PASS/);assert.equal(frames,1,"First framebuffer must precede animation callback");
next(performance.now()+16);
assert.equal(frames,2);
assert.ok(pixels.some((v,i)=>i%4!==3&&v!==255));
const first=pixels;canvas.onpointerdown({pointerId:1,clientX:500,clientY:300});next(performance.now()+32);
assert.notDeepEqual(pixels,first);
console.log("Compressed autostart HTML: PASS; exact WASM, real frame, touch; no fetch/file input");
