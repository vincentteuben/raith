# RAITH transport benchmark

Four standalone HTML fixtures, identical WebAssembly function returning 42 and identical UI/verification logic. The only intentional variable is the length of the embedded Base64 string (1, 4, 8, 16 KiB of ASCII characters, not decoded bytes). The payload uses the same deterministic pseudorandom prefix (xorshift32 seed 0x5eeda123), preventing a misleading repeated-character compression shortcut. The actual WASM module is constant; the extra payload is checked with FNV-1a, not executed. No network or dependencies.

| Fixture | Base64 chars | Decoded bytes | HTML chars | FNV-1a |
|---|---:|---:|---:|---|
| [1 KiB](probe-1k.html) | 1024 | 768 | 2293 | 73aa58ca |
| [4 KiB](probe-4k.html) | 4096 | 3072 | 5366 | d11bbb5c |
| [8 KiB](probe-8k.html) | 8192 | 6144 | 9462 | 346abd16 |
| [16 KiB](probe-16k.html) | 16384 | 12288 | 17656 | 1dd5c7d6 |

## Procedure

Use a new chat for each fixture, the same model/effort, device and network. Request the original HTML verbatim in an interactive preview, no summarizing, no rewriting, no builds. Start a stopwatch at Send, record time to visible PASS and enabled button; also record reported model thinking time separately, if available, and boot milliseconds. Press WASM +42 three times: expect Clicks: 3 | Result: 126. A static text answer is not a valid test. Record failures/timeouts instead of silently retrying. Do not run probes in parallel; repeat in varied order at least twice to reduce noise. The script timer excludes retrieval, generation, mounting and other pre-start delay. A correlation with length supports a size-related bottleneck, not proof of token regeneration or a specific ChatGPT internal mechanism.

No graphics rendering is tested here. These static fixtures are directly on main, independent of Crown CI. No user data collected.
