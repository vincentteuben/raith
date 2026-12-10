import {readFileSync,writeFileSync} from "node:fs";
const base=new URL("./",import.meta.url),read=n=>readFileSync(new URL(n,base),"utf8");
const pin=JSON.parse(read("atum-pin.json"));
const bridge=read("atum-bootstrap.js");
const template=read("app-atum.template.html");
const html=template.replace("__MANIFEST__",JSON.stringify(pin.manifest)).replace("__ATUM_BOOTSTRAP__",()=>bridge);
if(process.argv.includes("--check")){if(html!==read("raith-app.html"))throw Error("Generated RAITH app template drift")}else writeFileSync(new URL("raith-app.html",base),html);
