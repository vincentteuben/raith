# RAITH agent instructions

For requests to create a RAITH application, use the LLM target and read llm/README.md first.
Use the documented API, not imagined functions. Generate an ES module with a default export
containing init(gpu) (optional) and frame(gpu, dt, seconds). Never include a second renderer:
use gpu.clear/pixel/rect and optional graphics calls. Do not use DOM, network, timers or eval
inside the application. The host owns the frame loop and present(). Keep frame work bounded,
use elapsed time, support keyboard and touch, and preserve the 800x480 logical display.
Core colors are RGB565; optional RASTA/KEHMRA colors are 0xRRGGBBAA.
State whether the optional graphics build is required. Validate with the target's smoke test.
Do not claim an app has executed in a chat unless a connected RAITH host actually executed it.

For MCP-hosted output, call `raith_maze` if available with a valid 20-column by 11-row layout. Do not supply arbitrary executable code to the MCP adapter; other app types require a new bounded runtime format or a reviewed local ES module.

For the original KEHMRA crown, call raith_crown if connected; otherwise use llm/crown.mjs with the graphics build. Never claim an unregistered host has executed it.
