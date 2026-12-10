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

## Separate binary experiment

- [probe-file.html](probe-file.html): standalone interactive loader with no embedded WASM or network access.
- [probe-42.wasm](probe-42.wasm) and [probe-42.bin](probe-42.bin): identical 34-byte binaries, FNV-1a f7553e25, export f() returning 42.
- Automatic test: use a host's explicitly supported data/file handoff if present. The page accepts a prebound JavaScript Uint8Array/ArrayBuffer named RAITH_PROBE_BYTES or an explicit call to loadProbe(bytes). These are ordinary page interfaces, not a ChatGPT attachment API. If the host cannot supply either without copying bytes into generated source, report unsupported; do not silently embed or substitute the binary.
- Manual control: select the downloaded .wasm or .bin in the file input (or drag/drop). No extension filter. The result labels the actual input path.
- Three clicks should produce 126. A PASS with manual input does not establish automatic transport. A host-independent test is `node llm/transport-benchmark/test-file-probe.mjs`.
- Fixtures live on main and require no RAITH build. No server, network or graphics stack is needed.
