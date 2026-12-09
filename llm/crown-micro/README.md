# RAITH LLM Crown Micro

Original KEHMRA crown on RAITH and RASTA, using direct Clang/LLD.
The pinned original SVG is converted into native KEHMRA move/cubic/ellipse
commands at build time; its actual rasterizer is extracted unchanged from
the pinned KEHMRA source. RASTA is compiled from its pinned source. No
Emscripten, WASI, runtime XML parser, runtime standard library, or imports.
The small freestanding support layer supplies bounded allocation, sorting
and geometry math. This is a crown/geometry target, not a general SVG loader.

```sh
sh llm/build.sh --crown-micro
```

The build also creates a native reference using the unmodified KEHMRA SVG
parser; three compiled-command frames must be bitwise identical on native.
The WASM test compares the same frames, checks input, RASTA drawing,
zero imports, and repeated rendering without linear memory growth.
Tiny cross-platform rounding differences are allowed in the WASM comparison
(128 pixels max, 4 native RGB565 channel steps max). No fallback renderer.

Output: `.pio/build/LLM/crown-micro/raith-crown.wasm`,
`raith-crown.b64`, `raith-crown.html` and `manifest.json`.
Open the self-contained HTML locally, or embed the exact verified bytes in
an authorized interactive host. Do not fetch from within a restricted host.
The HTML canvas only converts and presents the RAITH framebuffer.
