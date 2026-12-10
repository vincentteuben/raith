# RAITH LLM target

For a context-free LLM or serverless interactive chat, start at [../llms.txt](../llms.txt). For new apps use the current [RAITH app template](crown-micro/raith-app.html), backed by ATUM. The older standalone routes are optional compatibility targets. The API below describes the older full optional graphics host; its SVG calls are not available in Micro; font-enabled Crown Micro also provides bitmapText and vectorText (see crown-micro/README.md).

RAITH is the virtual graphics card; the host runs application code and presents its RGB565 framebuffer.
The application is a JavaScript ES module, not a WASM compiler input. The core is RAITH itself compiled
to WebAssembly, with no external runtime dependencies.

## Build and run

```sh
sh llm/build.sh
python3 -m http.server 8080 --bind 127.0.0.1 --directory .pio/build/LLM
```

Open http://localhost:8080. Or use `pio run -e LLM -t llm` on a desktop with PlatformIO.
Requirements: clang++ with wasm32 linker, Python 3; first build downloads pinned PocketOS contracts.
The optional graphics build requires activated Emscripten and Git:

```sh
sh llm/build.sh --graphics
```

Open http://localhost:8080/?graphics or http://localhost:8080/?crown for the original animated KEHMRA crown. This includes RASTA and KEHMRA (pinned dependencies).
The PlatformIO equivalent is `pio run -e LLM -t llm_graphics`.

## Application contract v1

Replace llm/example.mjs (then rebuild/copy) with an application such as:

```js
import {rgb,Keys} from "./runtime.mjs";
let x=50;
export default {
  frame(gpu,dt) {
    if(gpu.keys()&Keys.RIGHT)x=Math.min(750,x+100*dt);
    gpu.clear(rgb(255,255,255));
    gpu.rect(x,100,50,50,rgb(0,0,0));
  }
};
```

The host calls init(gpu) once if present, then frame(gpu,dt,seconds) for each display frame.
dt is seconds, capped at 0.1. seconds is the host's monotonic clock. The host presents after each frame.
Coordinates: 800x480, origin top-left. Core colors: packed RGB565; use rgb(r,g,b) with 0..255 channels.
The optional graphics functions use straight RGBA8888 numeric colors (0xRRGGBBAA).

| API | Description |
|---|---|
| gpu.width, gpu.height | Logical resolution |
| gpu.clear(rgb565) | Clear framebuffer |
| gpu.pixel(x,y,rgb565) | Clipped pixel |
| gpu.readPixel(x,y) | RGB565 readback |
| gpu.rect(x,y,w,h,rgb565) | Filled clipped rectangle |
| gpu.keys() | Bitmask: left=1,right=2,up=4,down=8,A=16,B=32 |
| gpu.contacts() | Active contacts {id,x,y}, up to 10 |
| gpu.graphics | True for optional full stack |
| gpu.line(x,y,x2,y2,rgba) | RASTA line, graphics build |
| gpu.circle(x,y,r,rgba) | RASTA filled circle, graphics build |
| gpu.bitmapText(x,y,string,scale,rgba) | RASTA bitmap font, returns status |
| gpu.vectorText(x,baseline,string,size,rgba) | KEHMRA vector font, returns status |
| gpu.svg(svgString) | KEHMRA SVG subset, returns status |

The optional graphics adapter quantizes to RGB565 on every pixel write, so it is not an RGBA8888 reference renderer. Its SVG input limit is 65,535 UTF-8 bytes; text is ASCII with a 1,024-byte limit. Nonzero status indicates failure.
The standalone WASM ABI exports llm_version(), llm_width(), llm_height(), llm_pixels(), llm_clear(), llm_pixel(), llm_get_pixel(), llm_rect(), llm_pointer(), llm_contact_count(), llm_contact(), llm_keys(), llm_key_state(), llm_reset_input(). RGB565 memory is big-endian.

## LLM host / security

This is a local reference host for trusted application modules. It is not a security sandbox for arbitrary JavaScript.
Do not execute unreviewed model-generated JS in a privileged origin. A production LLM integration must use an isolated
origin or sandboxed iframe/worker, deny unnecessary network/storage access, and enforce time/memory limits.
WASM isolates the graphics implementation, not the JavaScript application.

An experimental [MCP App adapter](mcp/README.md) bundles the core runtime and accepts bounded maze layouts. It is not deployed or registered; opening GitHub alone does not install a ChatGPT app.
Do not assume the chat client supports the needed CSP/WASM features without testing it.
The sample is a maze collector, not a complete Pac-Man clone. Native application portability beyond the graphics ABI remains future work.

## Smoke test

After building the core: `node llm/test.mjs` (Node.js 18+).

## Portable graphics and chat integration

The graphics build now embeds WASM in graphics.mjs (no separate graphics.wasm fetch).
Use createRaith(canvas,{graphics:true,graphicsFactory}) with the imported default factory when bundling.
The RAITH LLM graphics Actions workflow publishes the runtime and self-contained MCP UI as a downloadable build artifact after smoke tests. Run node llm/graphics-test.mjs after the graphics build.
The MCP adapter also exposes raith_crown, a bounded scene using the pinned original SVG, with arrow/touch interaction. A registered reachable MCP Apps host with WASM permission is still required; GitHub does not install it in ChatGPT.

## Preferred serverless distribution

See [standalone/README.md](standalone/README.md). The rolling release bundles the full graphics stack and crown in a single HTML file, tested offline in Chromium by CI. The earlier HTTP and MCP examples remain optional.
