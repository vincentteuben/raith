# RAITH agent instructions

For new interactive apps, the authoritative entry point is main/llms.txt and llm/crown-micro/raith-app.html. Replace only the application block. ATUM handles target boot; no legacy RAITH_GPU installer or storage access from application code. The older routes below are explicit compatibility only.

For native Linux C++ game requests, start at src/application.cpp and
include/raith_game.h; build with pio run -e linux and test with pio test -e test_game.
Do not use the LLM target for native C++ requests.
For LLM application requests, use the LLM target and read llm/README.md first.
Use the documented API, not imagined functions. Generate an ES module with a default export
containing init(gpu) (optional) and frame(gpu, dt, seconds). Never include a second renderer:
use gpu.clear/pixel/rect and optional graphics calls. Do not use DOM, network, timers or eval
inside the application. The host owns the frame loop and present(). Keep frame work bounded,
use elapsed time, support keyboard and touch, and preserve the 800x480 logical display.
Core colors are RGB565; optional RASTA/KEHMRA colors are 0xRRGGBBAA.
State whether the optional graphics build is required. Validate with the target's smoke test.
Do not claim an app has executed in a chat unless a real RAITH runtime actually executed it.

For MCP-hosted output, call `raith_maze` if available with a valid 20-column by 11-row layout. Do not supply arbitrary executable code to the MCP adapter; other app types require a new bounded runtime format or a reviewed local ES module.

For the original KEHMRA crown, prefer the self-contained HTML release asset described in llms.txt. No MCP registration or server is required. For native chat preview, run the WASM probe if possible, then prefer the exact raith-inline.html release fragment using a supported host embedding mechanism. A passing minimal probe is not evidence that the full payload can be transferred or executed. If unsupported, link the actual HTML artifact for local browser execution. Do not invent a renderer, bypass sandbox restrictions or claim unsupported execution. For custom apps, replace llm/standalone/application.mjs and rebuild with the actual graphics runtime; never ask an LLM to regenerate the embedded WASM bytes.

## Target ownership

Use the common ATUM/RAITH reference names null, ubuntu, windows, ipad and llm.
New hardware-specific development belongs in github.com/vincentteuben/raith-ports,
following ATUM-Ports. Do not remove legacy hardware entry points or headers
until independently built replacements and all dependent PocketOS targets pass.
Never infer physical acceptance from compilation. Contracts remain upstream.

Reference PlatformIO builds use platformio.ini. The historical hardware build
profiles are explicitly isolated in platformio-legacy.ini; use the port
repository for new hardware work. Keep historical source files until dependent
consumers have been checked. Current GT911 host qualification belongs to
RAITH-Ports; reference native tests retain portable framebuffer/contact checks.
