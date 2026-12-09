# RAITH LLM: serverless virtual display

The default deliverable is one HTML file, with Emscripten's real WASM graphics module,
RAITH framebuffer, RASTA, KEHMRA, original animated crown and input host bundled together.
No MCP server, fetch of a separate WASM file, CDN, or local HTTP server is needed.

## Download

- [raith-llm.html](https://github.com/vincentteuben/raith/releases/download/llm-preview/raith-llm.html)
- [raith-inline.html](https://github.com/vincentteuben/raith/releases/download/llm-preview/raith-inline.html): exact classic-script HTML fragment for supported interactive hosts.
- [raith-manifest.json](https://github.com/vincentteuben/raith/releases/download/llm-preview/raith-manifest.json): size and SHA-256.
- [wasm-probe.html](https://github.com/vincentteuben/raith/releases/download/llm-preview/wasm-probe.html)

These rolling release assets are published after successful main-branch CI. Until the first
successful release job, use the Actions artifacts or build locally. Save the HTML and open
it in a WebAssembly-capable browser. Click the canvas and use arrow keys or touch.

## Build from source

From the repository root, with Emscripten activated and Node.js installed:

```sh
sh llm/build.sh --graphics
cd llm/standalone
npm install
npm run build
npx playwright install chromium
npm test
```

Outputs: .pio/build/LLM/raith-llm.html, raith-inline.html, raith-manifest.json. The esbuild bundle uses a classic inline script rather than a module loader. The Chromium test opens file:// and embeds the inline fragment in offline
mode, verifies a real WASM probe, crown pixels and keyboard/touch interaction,
and checks for HTTP requests and page errors.

To build a new application, replace application.mjs with a reviewed module using
the documented gpu API and run npm run build again. Keep the genuine runtime;
Canvas is solely the framebuffer presentation layer. The local browser host is
not a sandbox for untrusted JavaScript.

## Chat clients

A cold LLM should read llms.txt and attempt the minimal WASM probe if its host permits scripts. If the probe passes, use a supported host mechanism to transfer the exact raith-inline.html fragment without regenerating the WASM payload. A passing probe does not establish that the host can ingest a large compiled artifact. If exact embedding, WebAssembly or scripts are unsupported, open the standalone HTML in a browser instead. Do not attempt to bypass host restrictions.
The offline Chromium test cannot certify ChatGPT's preview sandbox.
The optional MCP adapter is independent; no server is required for this route.
