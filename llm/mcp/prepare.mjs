import {readFile,writeFile} from "node:fs/promises";
const wasm=await readFile(new URL("../../.pio/build/LLM/raith.wasm",import.meta.url));
await writeFile(new URL("./wasm.generated.mjs",import.meta.url),"export default "+JSON.stringify(wasm.toString("base64"))+";\n");
