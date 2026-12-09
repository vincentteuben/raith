# RAITH LLM: serverless virtual display

The default deliverable is one HTML file, with Emscripten's real WASM graphics module,
RAITH framebuffer, RASTA, KEHMRA, original animated crown and input host bundled together.
No MCP server, fetch of a separate WASM file, CDN, or local HTTP server is needed.

## Download

- [raith-llm.html](https://github.com/vincentteuben/raith/releases/download/llm-preview/raith-llm.html)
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

Output: .pio/build/LLM/raith-llm.html. The Chromium test opens file:// in offline
mode, verifies a real WASM probe, crown pixels and keyboard/touch interaction,
and checks for HTTP requests and page errors.

To build a new application, replace application.mjs with a reviewed module using
the documented gpu API and run npm run build again. Keep the genuine runtime;
Canvas is solely the framebuffer presentation layer. The local browser host is
not a sandbox for untrusted JavaScript.

## Chat clients

A cold LLM should read llms.txt, use the actual release HTML and, if its host
supports executing uploaded/generated HTML, attempt the minimal WASM probe.
If the host does not support this exact file, WebAssembly or scripts, open the
HTML in a browser instead. Do not attempt to bypass host restrictions.
The offline Chromium test cannot certify ChatGPT's preview sandbox.
The optional MCP adapter is independent; no server is required for this route.
