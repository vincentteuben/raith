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

## WordCodec transport experiment

Two self-contained candidates encode identical gzip bytes into fixed-width
word symbols: 256 words (8 bits) or 4096 words (12 bits). The dictionary is
embedded in every HTML, so the entire document must be counted, not just
payload words. No host tokenizer, external files, fetch, or server is needed
at runtime. Each candidate retains the original compact renderer and checks
decoded length, FNV-1a, ABI and imports. CI independently reconstructs the
gzip bytes and exercises the framebuffer and input.
The dictionaries are alphabetically sorted selections of common English
words from the frequency data in
https://github.com/first20hours/google-10000-english/blob/master/google-10000-english-no-swears.txt
(blob 03be949e1f790463eb689811e0174c53cb32424f); individual words are data, not a trained tokenizer.
Neither a one-token-per-word assumption nor any speedup is guaranteed.
The 4096-word dictionary alone may erase the theoretical payload advantage.
Compare complete HTML token counts (public tokenizer proxy) and client
wall-clock latency; keep compact gzip as the default until measured otherwise.
