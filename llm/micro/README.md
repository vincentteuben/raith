# RAITH LLM Micro

A stripped, freestanding build of the existing RAITH ABI v1. Uses Clang/LLD
directly, as the iPad target does. No Emscripten, WASI, libc, JavaScript
glue library, or runtime network access.

```sh
sh llm/build.sh --micro
node llm/micro/test.mjs
```

Build-time tools: clang++, wasm-ld, Python 3, and Node.js for the test.
Pinned PocketOS contract headers are downloaded only if missing.

Output: `.pio/build/LLM/micro/raith.wasm`, `raith.b64` and `manifest.json`.
Instantiate the exact binary with an empty import object, call
`__wasm_call_ctors()` once, and use the existing ABI (see ../README.md).
The 800x480 RGB565 framebuffer is big endian; canvas may only present
its pixels. The acceptance test requires zero WASM imports and a binary
under 4 KiB.

This is the hardware-only proof of concept: rectangles, pixels, input.
It does not include KEHMRA, RASTA, or SVG rendering. The existing
full graphics build remains available separately; do not claim the
Micro target renders the original crown.

The build now generates `raith-app-inline.html` and `raith-app.html` from the exact binary. Replace only the marked application block for new applications. The built-in host exposes the documented core `gpu` API, renders a first frame immediately, and handles touch/keys. `app-test.mjs` verifies the generated script against a minimal Node canvas host. See [../../llms.txt](../../llms.txt).
