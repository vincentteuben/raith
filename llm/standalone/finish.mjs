import {readFile,writeFile,copyFile,mkdir} from "node:fs/promises";
const out=new URL("../../.pio/build/LLM/",import.meta.url);
await mkdir(out,{recursive:true});
const html=await readFile(new URL("./dist/index.html",import.meta.url),"utf8");
if(/<script\b[^>]*\bsrc\s*=/i.test(html)||/<link\b[^>]*\brel=["'](?:stylesheet|modulepreload)/i.test(html))throw Error("Bundle contains external script or stylesheet");
await writeFile(new URL("raith-llm.html",out),html);
await copyFile(new URL("./wasm-probe.html",import.meta.url),new URL("wasm-probe.html",out));
console.log("Standalone RAITH HTML written ("+Buffer.byteLength(html)+" bytes)");
