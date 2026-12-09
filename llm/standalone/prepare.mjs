import {copyFile} from "node:fs/promises";
await copyFile(new URL("../../.pio/build/LLM/graphics.mjs",import.meta.url),new URL("./graphics.generated.mjs",import.meta.url));
