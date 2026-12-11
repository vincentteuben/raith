import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import vm from "node:vm";
const [atum,raith]=process.argv.slice(2);
const {atumStore,atumBootloader}=vm.runInThisContext(readFileSync("atum/web/burner.js","utf8")+"\n({atumStore,atumBootloader})");
const map=new Map(),storage={getItem:k=>map.get(k)??null,setItem:(k,v)=>map.set(k,v),removeItem:k=>map.delete(k)};
const store=atumStore(storage,"raith");
const image=readFileSync(raith+"/raith.img");
let instance,frames=0;
const invoke=bytes=>{
    const mod=new WebAssembly.Module(bytes);
    assert.deepEqual(WebAssembly.Module.imports(mod),[{module:"raith",name:"render",kind:"function"}]);
    instance=new WebAssembly.Instance(mod,{raith:{render:(t,ptr,count)=>{
        const dst=new Uint16Array(instance.exports.memory.buffer,ptr,count);
        dst.fill(0x07e0);
        dst[0]=t===1?0xf800:0x001f;
        frames++;return 0;
    }}});
    return {instance,result:instance.exports.kernel()};
};
const b=atumBootloader(readFileSync(atum+"/burner.wasm"),store,invoke);
assert.ok(store.install(256,image));
const result=b.boot(256);
assert.equal(result.result,0);
const e=result.instance.exports;
assert.equal(e.raith_width(),1280);assert.equal(e.raith_height(),720);
for(const t of [1,2]){
    assert.equal(e.raith_frame(t),0);
    const pixels=new Uint8Array(e.memory.buffer,e.raith_pixels(),1280*720*2);
    assert.deepEqual(Array.from(pixels.subarray(0,4)),t===1?[248,0,7,224]:[0,31,7,224]);
    for(let i=2;i<pixels.length;i+=2){assert.equal(pixels[i],7);assert.equal(pixels[i+1],224)}
}
assert.equal(frames,2);
assert.equal(b.write(276,image[20]^255),1);
assert.equal(b.boot(256),null);assert.equal(frames,2);
console.log("ATUM -> RAITH WASM PASS | independent kernel, real 1280x720 frames, CRC rejection");
