# RAITH

Portable application runtime implementing the real PocketOS-Contracts Display and Touch interfaces. No RASTA, KEHMRA or PocketOS dependency.

## Build

- Linux: install SDL3 development libraries, then `pio run -e linux`.
- Windows: make SDL3 MinGW headers and libraries available to the compiler/linker and SDL3.dll available at runtime, then `pio run -e windows`.
- iPad: install clang with wasm32 and wasm-ld, then `pio run -e ipad -t wasm`; serve .pio/build/ipad over HTTP and open index.html in Safari.
- ESP32: initial hardware target M5Stack Tab5 (ESP32-P4), `pio run -e esp32`.
- Arduino: initial hardware target Arduino Due, SPI ILI9341 (CS10/DC9/RST8), XPT2046 (CS7), `pio run -e arduino`. Calibrate touch endpoints for your panel.

The common demo draws a green rectangle and red touch markers. RGB565 storage is big endian per the contract. Arduino uses a 160x120 logical framebuffer scaled to 320x240 to fit RAM. The exact upstream contract revision is pinned by scripts/contracts.py.

Initial implementation: all target builds and physical hardware behavior still require verification. SDL3 dependencies must be installed locally. The Tab5 board configuration and WASM initialization/link imports are provisional until tested.
