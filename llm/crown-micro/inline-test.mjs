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
for (const name of ["raith-crown-inline.html","raith-crown-sync.html","raith-crown-compact.html","raith-crown-decimal.html","raith-crown-words8.html","raith-crown-words12.html"]) {
const sync=name.includes("-sync");
const html=(await read(name)).toString();
if(name.includes("-words")) {
    const d=html.match(/const dictionary="([a-z ]+)"\.split\(" "\)/);
    const p=html.match(/const words="([a-z ]+)"\.split\(" "\)/);
    assert.ok(d&&p,"Embedded word dictionary and payload");
    const width=name.includes("words12")?12:8;
    const dict=d[1].split(" "),words=p[1].split(" "),map=new Map(dict.map((w,i)=>[w,i]));
    assert.equal(dict.length,1<<width);assert.equal(map.size,dict.length);
    assert.equal(words.length,Math.ceil(compressed.length*8/width));
    const bits=words.map(w=>{assert.ok(map.has(w));return map.get(w).toString(2).padStart(width,"0")}).join("");
    assert.match(bits.slice(compressed.length*8),/^0*$/);
    const decoded=Buffer.from(bits.slice(0,compressed.length*8).match(/.{8}/g).map(s=>parseInt(s,2)));
    assert.deepEqual(decoded,compressed);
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
    const match=html.match(/atob\((\[[\s\S]*?\])\.join\(""\)\)/);
    assert.ok(match,"Embedded uncompressed payload");
    assert.deepEqual(Buffer.from(JSON.parse(match[1]).join(""),"base64"),bytes);
}
assert.ok(!html.includes("__BASE64_")&&!html.includes("__GZIP_")&&!html.includes("__SHA256__")&&!html.includes("__FNV__")&&!html.includes("__BYTES__"));
assert.ok(!/<input|\bfetch\s*\(/i.test(html));
let pixels, next, frames=0;
const status={textContent:""}, canvas={width:800,height:480,
    getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4)}},putImageData(image){pixels=Buffer.from(image.data);frames++;}}},
    getBoundingClientRect(){return {left:0,top:0,width:800,height:480}},focus(){},setPointerCapture(){},hasPointerCapture(){return true}
};
const sandbox={document:{getElementById:id=>id==="status"?status:canvas},atob,Uint8Array,WebAssembly,performance,requestAnimationFrame:fn=>{next=fn;return 1},console};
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
