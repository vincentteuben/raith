# RAITH LLM Crown Micro

**Current default for new apps:** [raith-app.html](raith-app.html), auto-boot via the pinned ATUM target adapter. All older RAITH_GPU installation and recovery sections below are historical/explicit compatibility only. See ../../llms.txt.

Original KEHMRA crown on RAITH and RASTA, using direct Clang/LLD.
The pinned original SVG is converted into native KEHMRA move/cubic/ellipse
commands at build time; its actual rasterizer is extracted unchanged from
the pinned KEHMRA source. RASTA is compiled from its pinned source. No
Emscripten, WASI, runtime XML parser, runtime standard library, or imports.
The small freestanding support layer supplies bounded allocation, sorting
and geometry math. This is a crown/geometry/font target, not a general SVG loader.

```sh
sh llm/build.sh --crown-micro
```

The build also creates a native reference using the unmodified KEHMRA SVG
parser; three compiled-command frames must be bitwise identical on native.
The WASM test compares the same frames, checks input, RASTA drawing,
zero imports, and repeated rendering without linear memory growth.
Tiny cross-platform rounding differences are allowed in the WASM comparison
(128 pixels max, 4 native RGB565 channel steps max). No fallback renderer.

Output: `.pio/build/LLM/crown-micro/raith.wasm`,
`raith-crown.b64`, `raith-crown.html` and `manifest.json`.
The legacy `raith-crown.wasm` filename is a byte-identical compatibility alias.
The canonical driver is `raith.wasm`; the crown is an application. The existing
content-addressed storage key remains unchanged.

Mobile: use the generated mobile template for an explicit INSTALL RAITH GPU click
and then START RAITH. It requires no download or file picker. An HTML release
link is a standalone download, not a launch button or in-chat installation.
If the host cannot transfer the exact template, report that limitation.
Open the self-contained HTML locally, or embed the exact verified bytes in
an authorized interactive host. Do not fetch from within a restricted host.
The HTML canvas only converts and presents the RAITH framebuffer.

## Automatic inline boot

The build also emits `raith-crown.gz.b64`, `raith-crown-inline.html`, and `raith-crown-auto.html`. Gzip is lossless; it does not change the renderer or WASM. The fragment boots automatically using the browser's native `DecompressionStream('gzip')`, validates the recovered WASM and then runs the same animation and input code. No network or file selection. The manifest includes compressed size and SHA-256. `inline-test.mjs` verifies exact decompression and executes the generated script against a minimal canvas host in Node, checking the actual framebuffer and touch. Actual chat-client support must be verified separately.

## Synchronous inline boot (Crown Sync)

`raith-crown-sync.html` embeds the same uncompressed WASM as Base64.
No gzip, async/await, WebCrypto or fetch. It validates byte count and FNV-1a,
instantiates WASM synchronously, checks the ABI and draws the first frame
before scheduling animation. The static status is "RAITH Sync: waiting for script";
if it remains visible, script startup has not been confirmed by the host.
CI checks exact payload equality, synchronous first frame, touch and keyboard
in a minimal Node canvas host. SHA-256 remains in the build manifest; the
sync runtime checks FNV-1a, not SHA-256. Chat-client execution is separate.

## Transport-first launch

Prefer a supported exact-file handoff to an executable preview when available.
RAITH does not itself implement a ChatGPT-specific direct file transport.
Otherwise `raith-crown-compact.html` reduces HTML overhead while preserving
the exact gzip payload, framebuffer, touch and keyboard. It checks FNV-1a and
length, zero imports and ABI; SHA-256 is in the manifest. The tiny
`transport-probe.html` returns WASM 42 and reports script-local boot time;
it is a transport control, not a graphics test.

## Decimal transport experiment

`raith-crown-decimal.html` reconstructs the exact gzip payload using BigInt
and hex conversion. The generated decimal text is left-padded to a multiple
of three digits. Length, FNV-1a, ABI and import validation and the original
renderer are retained. The test verifies byte-for-byte equality of the gzip
payload and exercises the same framebuffer and input checks as the compact
variant. Public o200k/cl100k tokenizers split ASCII digits in groups of up to
three; the actual current chat tokenizer and transport latency remain unverified.
Compare compact vs decimal with the same model, host and device, measuring
wall time to visible PASS rather than model thinking time.

## Static WASM variable

`raith-crown-static.js` is a generated JavaScript declaration:
`const RAITH_WASM = new Uint8Array([...]);`. It contains the original
uncompressed WASM bytes as decimal byte literals (0–255). The complete
`raith-crown-static.html` embeds this declaration verbatim and executes it
synchronously using the existing Crown Sync presenter and input adapter.
No dictionary, Base64, decompression, network or file selection is needed.
CI checks exact byte equality, zero imports, ABI, first frame, keyboard
and touch. The static literal is larger than gzip; it is intended for hosts
that can pass data or files directly rather than generate the literal token
by token. No direct ChatGPT file-to-preview API is assumed. The compact gzip
fallback is still recommended for text-only transport.

## Installed runtime (preferred for repeat launches)

On 2026-12-10 a user observed a 34-byte WASM probe installed in IndexedDB and retrieved from a separate ChatGPT iPad chat in 6 ms. The user subsequently reported successful full Crown Micro installation and a separate-chat crown launch: 12,786 bytes, SHA-256 and FNV-1a PASS, zero imports, 10 ms WASM ready, 18 ms first framebuffer, 6 ms first animation callback; about 30 s before the start button became usable. App restart persistence and other hosts remain unverified. Storage is local to the host/browser profile and may be cleared or isolated; do not assume cross-host availability.

1. For an explicit one-time installation, use [RAITH GPU installer](https://github.com/vincentteuben/raith/blob/llm-dist/crown/raith-install.html) (gzip Base64, progress after script starts). If inline transport is too slow, use [file installer](https://github.com/vincentteuben/raith/blob/llm-dist/crown/raith-install-file.html) and select the original [WASM](https://github.com/vincentteuben/raith/releases/download/llm-crown-micro/raith.wasm). Use the same distribution revision. Only store the user's requested public runtime; no personal data.
2. Installation verifies size, FNV-1a, SHA-256 if WebCrypto exists, zero imports, ABI and Crown exports, then writes a versioned record and reads it back. Database RAITH_GPU version 1, object store runtime, key crown-abi1:<wasm SHA-256>. See the exact installation key in the generated manifest. Record fields: manifest (schema, abi, kind, bytes, fnv1a32, sha256), bytes (Uint8Array). Different builds coexist by hash.
3. For a normal crown request, read only the [installed crown HTML](https://github.com/vincentteuben/raith/blob/llm-dist/crown/raith-crown-installed.html) and present it interactively, click START RAITH. It has no embedded binary, network or write path, and aborts database creation. It verifies the installed bytes and draws using real Crown Micro WASM. Do not fetch the installer or payload for normal launch. If missing, report that an installation is needed; do not automatically install or silently substitute another renderer.
4. The installed Crown Micro includes the actual RAITH core, RASTA line/bitmap font and KEHMRA crown/vector font renderer. It is not the optional arbitrary SVG/full graphics target. For other applications use the documented ABI; do not claim unsupported exports.
5. Test a new chat with: "Read https://github.com/vincentteuben/raith/blob/main/llms.txt and show the original interactive KEHMRA crown using only the installed RAITH runtime in IndexedDB. No WASM payload, no fetch, no writes."

CI uses a mock IndexedDB shared between independent JavaScript contexts and real WASM framebuffer/input tests. This is not a real browser persistence test. Never circumvent a host storage boundary.


## Installed apps / games (preferred)

For a new game, use the already installed **Crown Micro** runtime (it includes the complete Micro core ABI). No separate core installation is needed. Read [raith-app-installed.html](https://github.com/vincentteuben/raith/blob/llm-dist/crown/raith-app-installed.html) and replace only the BEGIN APPLICATION / END APPLICATION block with the requested game. The loader uses the same content-addressed runtime as the crown. Do not fetch any WASM or installer, write storage, or replace the renderer. The app block defines `const app={init(gpu){},frame(gpu,dt,seconds){},status(){return "optional HUD text"}}`; init/status optional. All visual game graphics must use gpu.clear/pixel/rect/line/bitmapText/vectorText; Canvas is only the RGB565 presenter. `gpu.line(x,y,X,Y,rgba)` calls real RASTA, color 0xRRGGBBAA. Other colors are RGB565. Keyboard masks and touch coordinates below. For touch on iPad, implement game direction using gpu.contacts(), not a keyboard-only game. Focus the canvas for keyboard controls. The start button is disabled until script readiness and first-frame timing excludes host generation.

Reference independent game: [raith-maze-installed.html](https://github.com/vincentteuben/raith/blob/llm-dist/crown/raith-maze-installed.html), a small original maze chase fixture with pellets, ghosts, collisions, score and touch/arrow controls. Space/Enter restarts. It is a regression example, not the original arcade ROM. To test a *newly generated* Pac-Man-style game ask for a new app block, not the reference fixture. If the installed SHA changes, an explicit installation of that version is required; do not silently reinstall. No WASM source or binary changes are needed for this game.


## GPU startup and recovery

All installed templates automatically perform a read-only GPU preflight when their script starts. START RAITH remains disabled until the exact runtime passes integrity and ABI checks. Status shows DETECTING, GPU READY, NOT INSTALLED, INTEGRITY FAILED or UNAVAILABLE. START verifies again; a failure exposes RECHECK GPU. A failed check is not proof of deletion. No writes or automatic install occur in the standard templates.

For an explicitly requested self-contained recovery flow, use [app recovery template](https://github.com/vincentteuben/raith/blob/llm-dist/crown/raith-app-recovery.html) or [crown recovery template](https://github.com/vincentteuben/raith/blob/llm-dist/crown/raith-crown-recovery.html). They have no embedded WASM or network access. Select the original [raith.wasm](https://github.com/vincentteuben/raith/releases/download/llm-crown-micro/raith.wasm) to explicitly install/repair the exact verified runtime, then the app rechecks and enables START in the same chat. No writes occur without explicit file selection. If the user requests strictly read-only/no installation, use the standard installed template instead, and tell them to use the separate installer if needed. The installer also checks automatically before offering installation. Its phase percentages represent installation stages, not transfer or byte progress. No host restrictions are bypassed.


The normal interactive crown request uses the recovery template with automatic preflight and an explicit file picker only on failure. The framebuffer is hidden until a real frame has been presented; the disabled START button becomes GPU RUNNING. Strict read-only requests use the installed template without recovery.

## Native font API (font-enabled Crown Micro)

- `gpu.bitmapText(x,y,string,scale,rgba)`: genuine RASTA system bitmap font; top-left, integer scale 1–16.
- `gpu.vectorText(x,baseline,string,size,rgba)`: genuine pinned KEHMRA vector outlines, compiled at build time and rendered with KEHMRA's anti-aliased path renderer; integer em size 1–512, fixed advance of one em, newline advances 1.25 em.
- Both use 0xRRGGBBAA, ASCII (unsupported characters become '?'), up to 1024 characters, return 0 on success. No Canvas text or separate renderer.
- ABI 1 is extended additively: `llm_input()`, `llm_input_capacity()` (1025 bytes), `llm_bitmap_text(x,y,scale,rgba,n)`, `llm_vector_text(x,baseline,size,rgba,n)`. Write n ASCII bytes to input before calling; runtime terminates the string. Old content-addressed installs remain intact; explicitly install the new verified SHA once.

Hello World: [recovery demo](https://github.com/vincentteuben/raith/blob/llm-dist/crown/raith-hello-recovery.html) or [read-only demo](https://github.com/vincentteuben/raith/blob/llm-dist/crown/raith-hello-installed.html). Use these only after the font-enabled distribution is published by successful CI (check SOURCE_COMMIT.txt and manifest features). For a new text app use the official installed/recovery app template and the APIs above.

```js
const app = {
  init(gpu) {
    gpu.clear(0);
    gpu.vectorText(115,188,"Hello",115,0xffffffff);
    gpu.vectorText(65,345,"World!",115,0x55eeffff);
  },
  frame() {}
};
```
