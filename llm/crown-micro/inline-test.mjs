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
for (const name of ["raith-crown-inline.html","raith-crown-sync.html","raith-crown-compact.html","raith-crown-decimal.html","raith-crown-static.html"]) {
const isStatic=name.includes("-static");
const sync=name.includes("-sync")||isStatic;
const html=(await read(name)).toString();
if(isStatic) {
    const match=html.match(/const RAITH_WASM = new Uint8Array\(\[([\d,\s]+)\]\);/);
    assert.ok(match,"Static byte array");
    const raw=match[1].trim().split(",").map(Number);
    assert.ok(raw.every(v=>Number.isInteger(v)&&v>=0&&v<=255));
    assert.deepEqual(Buffer.from(raw),bytes);
    const js=(await read("raith-crown-static.js")).toString().trim();
    assert.ok(html.includes(js),"Identical standalone static variable");
    assert.ok(!/\b(?:atob|btoa|BigInt|DecompressionStream)\b/.test(html));
}
if(name.includes("-decimal")) {
    const match=html.match(/BigInt\("([0-9]+)"\)/);
    assert.ok(match,"Embedded decimal payload");
    assert.equal(match[1].length%3,0);
    const hex=BigInt(match[1]).toString(16).padStart(compressed.length*2,"0");
    assert.deepEqual(Buffer.from(hex,"hex"),compressed);
}
if(name.includes("-compact")) {
    const match=html.match(/atob\("([A-Za-z0-9+/=]+)"\)/);
    assert.ok(match,"Embedded compact gzip payload");
    assert.deepEqual(Buffer.from(match[1],"base64"),compressed);
}
if(sync) {
    assert.ok(!/\b(?:async|await|DecompressionStream|crypto|fetch)\b/.test(html));
    if(!isStatic){
        const match=html.match(/atob\((\[[\s\S]*?\])\.join\(""\)\)/);
        assert.ok(match,"Embedded uncompressed payload");
        assert.deepEqual(Buffer.from(JSON.parse(match[1]).join(""),"base64"),bytes);
    }
}
assert.ok(!html.includes("__BASE64_")&&!html.includes("__GZIP_")&&!html.includes("__SHA256__")&&!html.includes("__FNV__")&&!html.includes("__BYTES__"));
assert.ok(!/<input|\bfetch\s*\(/i.test(html));
let pixels, next, frames=0;
const status={textContent:""}, canvas={width:800,height:480,
    getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4)}},putImageData(image){pixels=Buffer.from(image.data);frames++;}}},
    getBoundingClientRect(){return {left:0,top:0,width:800,height:480}},focus(){},setPointerCapture(){},hasPointerCapture(){return true}
};
const sandbox={document:{getElementById:id=>id==="status"?status:canvas},Uint8Array,WebAssembly,performance,requestAnimationFrame:fn=>{next=fn;return 1},console};
if(!isStatic)sandbox.atob=atob;
if(!sync)Object.assign(sandbox,{Blob,Response,DecompressionStream,crypto:globalThis.crypto});
const script=html.slice(html.indexOf("<script>")+8,html.lastIndexOf("</script>"));
const result=vm.runInNewContext(script,sandbox);
if(sync){assert.equal(result,undefined);assert.equal(frames,1,"Synchronous first frame");}
else await result;
assert.equal(typeof next,"function",status.textContent);
assert.match(status.textContent,/PASS/);assert.equal(frames,1,"First framebuffer must precede animation callback");
next(performance.now()+16);
assert.equal(frames,2);
assert.ok(pixels.some((v,i)=>i%4!==3&&v!==255));
const first=pixels;canvas.onpointerdown({pointerId:1,clientX:500,clientY:300});next(performance.now()+32);
assert.notDeepEqual(pixels,first);
canvas.onpointerup({pointerId:1,clientX:500,clientY:300});
const touched=pixels;canvas.onkeydown({key:"ArrowRight",preventDefault(){}});next(performance.now()+100);canvas.onkeyup({key:"ArrowRight"});
assert.notDeepEqual(pixels,touched);
console.log(name+": PASS; exact WASM, real frame, touch and keyboard; no fetch/file input");
}
