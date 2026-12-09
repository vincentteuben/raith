# RAITH

Portable application runtime implementing the real PocketOS-Contracts Display and Touch interfaces. No RASTA, KEHMRA or PocketOS dependency.

## Build

- Linux: install SDL3 development libraries, then `pio run -e linux`.
- Windows: make SDL3 MinGW headers and libraries available to the compiler/linker and SDL3.dll available at runtime, then `pio run -e windows`.
- iPad / a-Shell: run `sh build.sh` from the repository root (Clang with wasm32 linker and Python 3; no PlatformIO, Git or Emscripten needed for the build). The script automatically starts the HTTP server after a successful build; open http://localhost:8080 in Safari or Chrome. Stop the server with Ctrl+C, or use `sh build.sh --build-only` to compile without starting it. The first build downloads the pinned contracts archive. On desktop, `pio run -e ipad -t wasm` remains available.
- ESP32: initial hardware target M5Stack Tab5 (ESP32-P4), `pio run -e esp32`.
- Arduino: initial hardware target Arduino Due, SPI ILI9341 (CS10/DC9/RST8), XPT2046 (CS7), `pio run -e arduino`. Calibrate touch endpoints for your panel.

- Arduino UNO R3: 128x64 monochrome I2C OLED (A4 SDA, A5 SCL). Build/upload with `pio run -e arduino_uno -t upload` for SSD1306; for SH1106 use `pio run -e arduino_uno_sh1106 -t upload`. The OLED address is detected at 0x3C/0x3D. A 1024-byte BPP1 framebuffer implements Display; nonzero demo colors are white and Touch returns no contacts. The UNO targets require hardware validation.

The common demo draws a green rectangle and red touch markers. RGB565 storage is big endian per the contract. Arduino uses a 160x120 logical framebuffer scaled to 320x240 to fit RAM. The exact upstream contract revision is pinned by scripts/contracts.py.

Initial implementation: all target builds and physical hardware behavior still require verification. SDL3 dependencies must be installed locally. The Tab5 board configuration and WASM initialization/link imports are provisional until tested.
