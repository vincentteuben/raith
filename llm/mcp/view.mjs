import {App} from "@modelcontextprotocol/ext-apps";
import {createRaith} from "../runtime.mjs";
import {createMaze,defaultMaze} from "../example.mjs";
import base64 from "./wasm.generated.mjs";
import graphicsFactory from "./graphics.generated.mjs";
import {createCrown} from "../crown.mjs";
const app=new App({name:"RAITH LLM",version:"0.1.0"});
const status=document.querySelector("#status");
let gpuPromise,activeGpu,activeGraphics=false;
app.ontoolresult=async result=>{
    try{
        const maze=result.structuredContent?.maze||defaultMaze;
        const graphics=result.structuredContent?.scene==="crown";
        if(!gpuPromise||graphics!==activeGraphics){activeGpu?.dispose();activeGraphics=graphics;gpuPromise=createRaith(document.querySelector("canvas"),{
            graphics,graphicsFactory,wasmBytes:Uint8Array.from(atob(base64),c=>c.charCodeAt(0))
        });}
        const gpu=await gpuPromise;activeGpu=gpu;
        gpu.run(graphics?createCrown():createMaze(maze));
        status.textContent="Click the display, then use arrow keys or touch.";
    }catch(error){status.textContent="RAITH initialization failed: "+error.message;}
};
app.connect().catch(error=>{status.textContent=error.message;});
