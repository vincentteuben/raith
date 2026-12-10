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
Pending: independent newly generated game, touch/keyboard gameplay, cold restart, other clients. CI simulates storage with real WASM execution; it does not simulate the ChatGPT host.
