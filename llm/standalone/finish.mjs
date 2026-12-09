import {readFile,writeFile,copyFile,mkdir} from "node:fs/promises";
import {createHash} from "node:crypto";
const out=new URL("../../.pio/build/LLM/",import.meta.url);
await mkdir(out,{recursive:true});
const manifest={abi:1,renderer:"RAITH + RASTA + KEHMRA",width:800,height:480,files:{}};
for(const [source,name] of [["index.html","raith-llm.html"],["raith-inline.html","raith-inline.html"]]){
 const html=await readFile(new URL("./dist/"+source,import.meta.url),"utf8");
 if(/<script\b[^>]*\bsrc\s*=/i.test(html)||/<link\b[^>]*\brel=["'](?:stylesheet|modulepreload)/i.test(html))throw Error("Bundle contains external script or stylesheet");
 await writeFile(new URL(name,out),html);
 manifest.files[name]={bytes:Buffer.byteLength(html),sha256:createHash("sha256").update(html).digest("hex")};
}
await copyFile(new URL("./wasm-probe.html",import.meta.url),new URL("wasm-probe.html",out));
await writeFile(new URL("raith-manifest.json",out),JSON.stringify(manifest,null,2)+"\n");
console.log("RAITH standalone and inline bundles written");
