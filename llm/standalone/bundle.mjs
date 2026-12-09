import {build} from "esbuild";
import {readFile,writeFile,mkdir} from "node:fs/promises";
// Build a classic script, not a module or external URL. The Emscripten
// factory contains the genuine embedded WASM; its Node branch is inactive
// in a browser. Keep the existing Node-compatible factory for smoke tests.
const result=await build({entryPoints:["main.mjs"],bundle:true,write:false,
 format:"iife",platform:"browser",target:"es2020",minify:true,
 external:["module"],define:{"import.meta.url":"document.baseURI"}});
const js=result.outputFiles[0].text.replace(/<\/script/gi,"<\\/script");
const fragment='<style>#raith-display{width:min(100%,800px);background:#fff;color:#222;text-align:center;font:14px system-ui}#raith-display canvas{display:block;width:100%;height:auto;touch-action:none;outline:1px solid #ddd}#raith-display p{padding:0 12px}</style>\n'
 +'<main id="raith-display"><canvas width="800" height="480" aria-label="RAITH virtual display, use arrow keys or touch"></canvas><p id="status" role="status">Initializing RAITH WASM…</p></main>\n'
 +'<script>'+js+'</script>\n';
const template=await readFile(new URL("./index.html",import.meta.url),"utf8");
const out=new URL("./dist/",import.meta.url);
await mkdir(out,{recursive:true});
await writeFile(new URL("index.html",out),template.replace("<!-- RAITH_INLINE -->",()=>fragment));
await writeFile(new URL("raith-inline.html",out),fragment);
console.log("RAITH inline HTML: "+Buffer.byteLength(fragment)+" bytes");
