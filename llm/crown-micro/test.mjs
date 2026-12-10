import assert from "node:assert/strict";
import {readFile} from "node:fs/promises";
const out=new URL("../../.pio/build/LLM/crown-micro/",import.meta.url);
const bytes=await readFile(new URL("raith-crown.wasm",out));
const ref=await readFile(new URL("reference.rgb565",out));
const module=new WebAssembly.Module(bytes);
assert.deepEqual(WebAssembly.Module.imports(module),[]);
const e=new WebAssembly.Instance(module,{}).exports;e.__wasm_call_ctors();
assert.equal(e.llm_version(),1);assert.equal(e.llm_width(),800);assert.equal(e.llm_height(),480);
const n=800*480*2;
const frame=()=>Buffer.from(new Uint8Array(e.memory.buffer,e.llm_pixels(),n));
assert.equal(ref.length,4*n);
const positions=[[0,0],[24,-12],[-100,60]];
for(let i=0;i<positions.length;i++){
    assert.equal(e.llm_crown(...positions[i]),0);
    const got=frame(), expected=ref.subarray(i*n,(i+1)*n);
    let differing=0,maxDelta=0;
    for(let j=0;j<n;j+=2){
        const a=got.readUInt16BE(j),b=expected.readUInt16BE(j);
        if(a!==b){differing++;maxDelta=Math.max(maxDelta,Math.abs((a>>11)-(b>>11)),Math.abs(((a>>5)&63)-((b>>5)&63)),Math.abs((a&31)-(b&31)));}
    }
    console.log("Frame",i,"different pixels",differing,"max channel delta",maxDelta);
    // Allow only tiny cross-platform math rounding differences, never a different shape.
    assert.ok(differing<=128 && maxDelta<=4,"WASM differs from original native SVG");
    assert.equal(e.llm_get_pixel(0,0),65535);
    assert.ok(got.some(x=>x!==255));
}
assert.equal(e.llm_input_capacity(),1025);
const writeText=s=>{const b=Buffer.from(s,"ascii");new Uint8Array(e.memory.buffer,e.llm_input(),b.length).set(b);return b.length;};
e.llm_clear(0);
assert.equal(e.llm_vector_text(24,105,60,0xffffffff,writeText("Hello World!")),0);
for(let row=0;row<3;row++){
 const s=Array.from({length:row===2?31:32},(_,i)=>String.fromCharCode(32+row*32+i)).join("");
 assert.equal(e.llm_vector_text(24,190+row*48,22,0x33ddffff,writeText(s)),0);
}
{
 const got=frame(),expected=ref.subarray(3*n,4*n);
 let differing=0,maxDelta=0;
 for(let j=0;j<n;j+=2){
  const a=got.readUInt16BE(j),b=expected.readUInt16BE(j);
  if(a!==b){differing++;maxDelta=Math.max(maxDelta,Math.abs((a>>11)-(b>>11)),Math.abs(((a>>5)&63)-((b>>5)&63)),Math.abs((a&31)-(b&31)));}
 }
 console.log("Vector font differing pixels",differing,"max channel delta",maxDelta);
 assert.ok(differing<=128&&maxDelta<=4,"WASM differs from original native KEHMRA font");
 assert.ok(got.some(x=>x!==0));
}
assert.equal(e.llm_vector_text(0,0,0,0xffffffff,1),1);
assert.equal(e.llm_vector_text(0,0,32,0xffffffff,1025),1);
assert.equal(e.llm_bitmap_text(0,0,17,0xffffffff,1),1);
e.llm_clear(0);
assert.equal(e.llm_bitmap_text(16,16,4,0xffffffff,writeText("Hello World!")),0);
assert.ok(frame().some(x=>x!==0),"Real RASTA bitmap font");
assert.equal(e.llm_get_pixel(799,479),0);
e.llm_rasta_line(0,0,10,10,0xff0000ff);assert.equal(e.llm_get_pixel(0,0),0xf800);
e.llm_pointer(10,30,40,1);assert.equal(e.llm_contact(0,2),40);
e.llm_keys(5);assert.equal(e.llm_key_state(),5);e.llm_reset_input();
const before=e.memory.buffer.byteLength;
for(let i=0;i<120;i++)assert.equal(e.llm_crown(24*Math.sin(i/15),12*Math.cos(i/15)),0);
assert.equal(e.memory.buffer.byteLength,before);
console.log("RAITH + RASTA + KEHMRA crown: PASS; zero imports;",bytes.length,"WASM bytes");
