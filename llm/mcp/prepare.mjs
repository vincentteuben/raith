import {readFile,writeFile} from "node:fs/promises";
const wasm=await readFile(new URL("../../.pio/build/LLM/raith.wasm",import.meta.url));
await writeFile(new URL("./wasm.generated.mjs",import.meta.url),"export default "+JSON.stringify(wasm.toString("base64"))+";\n");
const graphics=await readFile(new URL("../../.pio/build/LLM/graphics.mjs",import.meta.url));
await writeFile(new URL("./graphics.generated.mjs",import.meta.url),graphics);
