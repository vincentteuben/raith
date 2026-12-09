# RAITH MCP experiment

A minimal MCP Apps adapter based on the official MCP Apps SDK. The UI bundles
the real freestanding RAITH WASM binary and accepts a bounded maze description
from the model, not executable JS. No network calls are required by the widget.

From the repository root:

```sh
sh llm/build.sh
sh llm/build.sh --graphics
cd llm/mcp
npm install
npm run build
npm start
```

The server listens locally at http://127.0.0.1:3001/mcp. For ChatGPT use a
supported developer/plugin setup and a reachable HTTPS endpoint, with
appropriate deployment authentication and transport security. Do not expose
an unauthenticated development server to the Internet. Connect the server,
call raith_maze or raith_crown, and verify that the host permits inline WebAssembly
instantiation. The host may block WASM through its sandbox/CSP; no bypass is
attempted. This adapter is experimental and has not been tested with ChatGPT.
It supports generated maze layouts and the fixed original KEHMRA crown via raith_crown, not arbitrary generated games. Both binaries are embedded in the UI; the graphics build requires Emscripten.

See https://developers.openai.com/plugins/build/app-quickstart for host setup
and https://apps.extensions.modelcontextprotocol.io/api/documents/Quickstart.html
for the standard MCP Apps local testing procedure.
