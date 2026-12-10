# Installed GPU acceptance record — 2026-12-10

User-reported iPad ChatGPT screenshots; not a controlled benchmark or universal compatibility claim.

| Stage | Observed |
|---|---|
| 34-byte probe read in same chat | 2 ms |
| Probe in separate chat | 42, 6 ms |
| Full Crown install/check | PASS, 10–19 ms |
| New-chat Crown launch | PASS, original crown visible, different positions |
| Installed WASM | 12,786 bytes, SHA-256 115b055a4426b2efdbe5aa2aa482cff91cf51f8f9615994f0349ebb95febe017 |
| WASM ready / first framebuffer | 10 / 18 ms |
| First animation callback | 6 ms |
| Display | 800 × 480 RGB565 |
| Host preparation before start | about 30 s |
| WASM imports | 0 |

Source implementation: 2459ed1595dd8f2df430b299092c9bdb5acd0252.
The user reported an app crash during installation, then successful manual and embedded installation. No claim about exact cause of crash or host delay.
The launch used a read-only loader with no embedded WASM, Base64, external fetch or installation path. Actual graphics through RAITH, RASTA and KEHMRA, Canvas presents pixels only.
Subsequent user-reported acceptance: independently generated PONG was playable (60 FPS, WASM ready 6 ms, first frame 14 ms); a release firework demo used RASTA particles (60 FPS, WASM ready 6 ms, first frame 17 ms). After host crashes the GPU could not be read; explicit manual reinstall (one observed 14 ms) followed by starting the same application restored operation. The exact cause of the storage failure is unknown. PAC-MAN generation crashed before confirmed execution. Pending: stable cold restart, other clients, reproducibility of larger apps and new startup/recovery UI. CI simulates storage with real WASM execution; it does not simulate the ChatGPT host.

User-reported first-try recovery-template crown launch: automatic preflight 47 ms, WASM ready 4 ms, first framebuffer 13 ms, no crash or reinstall. In-app repair was not exercised in this test. The next UI revision hides the framebuffer until the first rendered frame, hides repair controls when the GPU is ready, and labels the active state GPU RUNNING; pending CI and client acceptance.
