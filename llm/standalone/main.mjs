import graphicsFactory from "./graphics.generated.mjs";
import {createRaith} from "../runtime.mjs";
import {createCrown} from "../crown.mjs";
import application from "./application.mjs";
const root=document.getElementById("raith-display");
const status=root.querySelector("#status");
function fail(error){status.dataset.state="error";status.textContent="RAITH failed: "+(error?.message||String(error));console.error(error);}
window.addEventListener("error",event=>fail(event.error||event.message));
window.addEventListener("unhandledrejection",event=>fail(event.reason));
async function start(){try{
    const canvas=root.querySelector("canvas");
    const gpu=await createRaith(canvas,{graphics:true,graphicsFactory});
    const app=application||createCrown();
    // Render once before reporting ready; only the real WASM renderer draws.
    app.init?.(gpu);app.frame(gpu,0,0);gpu.present();
    gpu.run({frame:app.frame.bind(app)});
    status.dataset.state="ready";
    status.textContent="RAITH WASM · RASTA · KEHMRA · 800×480 — click, touch or use arrow keys.";
}catch(error){fail(error);}}
start();
