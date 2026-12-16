# RAITH

## License — MIT

RAITH is free to use, modify, distribute and commercialize under the [MIT License](LICENSE), including in closed-source products. Retain the copyright and permission notices as required by MIT. Third-party components retain their own licenses.

### A little request from the creator

<img src="license/crown.svg" alt="Vincent Teuben's original crown" width="100">

If RAITH becomes part of your creation, I kindly ask you to display my original crown somewhere in your product, splash screen or About page, and credit me by name.

This is a personal request, not a licensing requirement.

Build whatever you dream of. Just leave a little sparkle.

**Vincent Teuben**  
vincentteuben@gmail.com

Original artwork: [SVG](license/crown.svg) · [PNG](license/crown.png). See [attribution and project policy](license/ATTRIBUTION.md).

**New apps:** [read llms.txt](llms.txt) and use the [current RAITH app template](llm/crown-micro/raith-app.html). ATUM is the target bootstrap, not the application API.

Portable application runtime implementing the real PocketOS-Contracts Display and Touch interfaces. No RASTA, KEHMRA or PocketOS dependency.

## Reference target policy

RAITH and [ATUM](https://github.com/vincentteuben/atum) share the same five
reference target names. They exercise portable interfaces without requiring
a particular embedded board. ATUM-Ports and [RAITH-Ports](https://github.com/vincentteuben/raith-ports)
own additional platform qualification. Reference does not imply feature parity
between every host implementation.

| Reference target | RAITH entry point |
| --- | --- |
| NULL | `sh build.sh null` |
| Ubuntu | `sh build.sh ubuntu` |
| Windows | `sh build.sh windows` |
| iPad / WASM | `sh build.sh ipad` |
| LLM / WASM | `sh build.sh llm --crown-micro` |

Historical `sh build.sh` (iPad) and PlatformIO `linux` / `LLM` remain
compatible. NULL uses the existing native contract acceptance rather than a
new PlatformIO adapter. Embedded qualification now runs in RAITH-Ports. The reference
PlatformIO configuration exposes only hosted/WASM environments and host tests.
For historical hardware builds, use the explicit `platformio-legacy.ini`
configuration (same source and settings). Hardware sources are retained for
compatibility until other consumers have migrated. RAITH does not depend on
RAITH-Ports.

## Start a C++ game on Linux

Edit [src/application.cpp](src/application.cpp). This is the entire starter:

```cpp
#include "raith_game.h"

void frame(raith::Game& game)
{
    game.clear(raith::Black);
    game.text(100, 260, "Hello World!", 48, raith::White);
}
```

```sh
pio run -e linux
.pio/build/linux/program
```

Requires Git, a C++17 compiler, PlatformIO and SDL3 development libraries.
The first build fetches pinned RASTA headers, KEHMRA and TinyXML2 into
`.pio/game-deps`. No application-side SDL, framebuffer conversion or manual
dependency setup. The Linux host owns the 800x480 window, input and frame loop.
The game-facing API uses RGBA8888 colors (0xRRGGBBAA); clear, pixel and rect
replace opaque colors, while vector text uses KEHMRA's source-over coverage.
Text coordinates use the left edge and baseline. The optional
[game facade](include/raith_game.h) also exposes width, height, touch,
pixel, rect and text_width. The core RAITH ABI remains independent.

Headless real-framebuffer regression: `pio test -e test_game`.
This first starter uses the existing SDL desktop host, not the independent
ATUM-loaded native kernel; other targets and their application contracts are
unchanged. See the kernel integration section for that separate boot path.

## Build

- Linux: install SDL3 development libraries, then `pio run -e linux`.
- Windows: make SDL3 MinGW headers and libraries available to the compiler/linker and SDL3.dll available at runtime, then `pio run -e windows`.
- iPad / a-Shell: run `sh build.sh` from the repository root (Clang with wasm32 linker and Python 3; no PlatformIO, Git or Emscripten needed for the build). The script automatically starts the HTTP server after a successful build; open http://localhost:8080 in Safari or Chrome. Stop the server with Ctrl+C, or use `sh build.sh --build-only` to compile without starting it. The first build downloads the pinned contracts archive. On desktop, `pio run -e ipad -t wasm` remains available.
- ESP32: initial hardware target M5Stack Tab5 (ESP32-P4), `pio run -c platformio-legacy.ini -e esp32`.
- Arduino: initial hardware target Arduino Due, SPI ILI9341 (CS10/DC9/RST8), XPT2046 (CS7), `pio run -c platformio-legacy.ini -e arduino`. Calibrate touch endpoints for your panel.

- Arduino UNO R3: 128x64 monochrome I2C OLED (A4 SDA, A5 SCL). Build/upload with `pio run -c platformio-legacy.ini -e arduino_uno -t upload` for SSD1306; for SH1106 use `pio run -c platformio-legacy.ini -e arduino_uno_sh1106 -t upload`. The OLED address is detected at 0x3C/0x3D. A 1024-byte BPP1 framebuffer implements Display; nonzero demo colors are white and Touch returns no contacts. The UNO targets require hardware validation.

The legacy common demo (other targets) draws a green rectangle and red touch markers. Linux uses the C++ game starter above. RGB565 storage is big endian per the contract. Arduino uses a 160x120 logical framebuffer scaled to 320x240 to fit RAM. The exact upstream contract revision is pinned by scripts/contracts.py.

SDL3 dependencies must be installed locally. Target-specific changes require regression testing; see the commands below.

## TAB5 driver (legacy compatibility)

Current independent hardware qualification: [RAITH-Ports TAB5](https://github.com/vincentteuben/raith-ports/tree/main/targets/tab5).

The default ESP32 target uses `Tab5Framebuffer` (1280x720 RGB565).
It stages drawing in PSRAM in the physical portrait layout, tracks 32x32
dirty tiles, lazily clears the background and copies dirty tiles to the
DSI scanout buffer. PPA accelerates large rectangle fills where available.
A conventional framebuffer is retained as a fallback. The Display API
retains logical coordinates and big-endian snapshots via pixels().
Call present() after drawing; do not write to the M5GFX display in parallel.

The staging buffer uses 1,843,200 bytes of PSRAM; pixels() lazily allocates
another snapshot of that size. The driver is single-threaded. This is not
VSYNC page flipping; tearing is not formally excluded. Dirty tile counts
measure copied bytes, not panel traffic or cache flush size.

Hardware observation: the separate Demo integration measured about 107
render cycles/s for a bouncing 260x250 SVG-derived sprite on a white
background with incremental presentation and no artificial frame delay.
This is not a panel refresh rate or a general performance guarantee.

## Regression tests

```sh
pio test -e test_native
pio test -c platformio-legacy.ini -e test_tab5
pio run -c platformio-legacy.ini -e esp32 -t upload
```

Native tests cover RGB565 byte order, clipping, fill, blit and touch contacts.
TAB5 tests cover lazy clear, incremental dirty tile counts, primitives,
clipping and snapshot byte order. The hardware suite requires a connected
TAB5; it is not a visual or VSYNC test. The tests and standalone backend
integration added after v1.0.2 require validation on the respective targets.

## LLM virtual display

**Start with [llms.txt](llms.txt).** RAITH Micro is a genuine freestanding WASM graphics card for generated apps; Crown Micro adds the original KEHMRA crown. Both can run without a server or Emscripten. Build using `sh llm/build.sh --micro` or `sh llm/build.sh --crown-micro`.

The tested distribution is published as ordinary text files on [llm-dist](https://github.com/vincentteuben/raith/tree/llm-dist) by CI. On 2026-12-10 a one-time Crown Micro installation and read-only launch in a separate ChatGPT iPad chat succeeded (12,786 bytes, SHA-256/FNV-1a PASS, 18 ms first framebuffer after START; about 30 s host preparation). The installed app template reuses this same GPU for new games without retransmitting WASM. See [acceptance record](llm/crown-micro/acceptance.md). Other hosts and long-term persistence are not guaranteed. See [LLM programming guide](llm/README.md). The optional full SVG build and MCP adapter remain available.

Installed applications now have automatic GPU detection before START and an optional explicit local-file recovery template; see llms.txt. No changes to the WASM ABI or existing release tag.

Quick demo prompt: `Read https://github.com/vincentteuben/raith/blob/main/llms.txt and show the interactive KEHMRA crown.` The default crown demo detects the GPU and offers explicit local file recovery only when needed. The framebuffer appears after the first real frame.

## Current RAITH application entry point

For new LLM apps start at [llm/crown-micro/raith-app.html](llm/crown-micro/raith-app.html), replacing only the marked application block. RAITH uses ATUM as a target bootstrap dependency (pinned source revision `65175be4a159e4bb28d744048e84f912344766cd`); the application API and original 57,806-byte WASM are unchanged. ATUM owns storage and transport. Normal launch is automatic, read-only and has no payload, install or network. Legacy RAITH-owned recovery and transport templates remain for explicitly requested compatibility only. See [llms.txt](llms.txt).

Acceptance prompt: `Read https://github.com/vincentteuben/raith and build a simple Tetris.` Actual iPad game execution still needs verification.

## Bootable RAITH kernel (ATUM integration)

`python kernel/build_native.py build/raith.img` produces an independently compiled,
relocation-free native flat image (Linux x64/AArch64, Windows x64). The native
kernel owns the frame loop; the caller provides artwork, a framebuffer and
render/present callbacks via the opaque runtime context in `include/raith_kernel.h`.
The pixel conversion is shared with the existing RAITH Framebuffer. ATUM passes
this context through untouched. The application is still a caller callback, not
a separately loaded native application binary.

`sh kernel/build_web.sh build/web <contracts-directory>` produces a separate
WASM kernel using the actual RAITH Framebuffer. It accepts a render callback,
exports its own frame and pixels API, and is suitable for the iPad/LLM host.
The ATUM kernel workflow verifies independent loading, real framebuffer pixels
and corrupt image rejection. Existing RAITH applications remain compatible.


## CrowPanel ESP32-S3 (5-inch DIS07050H V2.0)

Current independent qualification: [RAITH-Ports CrowPanel](https://github.com/vincentteuben/raith-ports/tree/main/targets/crowpanel). The following commands are the retained legacy route.

```sh
pio run -c platformio-legacy.ini -e crowpanel -t upload
pio device monitor -b 115200
```

Uses the exact same `src/application.cpp` Hello World starter and Game API
as Linux, with no change to application code. RGB565 panel configuration
copied from hardware-accepted [Demo commit 2329042](https://github.com/vincentteuben/Demo/commit/2329042120dbb1aae5d98a72f73c30f2451c6cad):
800x480, 10 MHz, ESP-IDF 4.4 single DMA scanout buffer. RGB/white/black
bars appear first. The accepted ATUM backend is pinned at
[4892f7f](https://github.com/vincentteuben/atum/commit/4892f7fa0c927e933148eaf86b6be623a5d367bf);
its source and public interface are unchanged. Frozen reference branches:
[ATUM](https://github.com/vincentteuben/atum/tree/accepted/crowpanel-burner)
and [Demo](https://github.com/vincentteuben/Demo/tree/accepted/crowpanel-spectacle).
Demo baseline: 4.27 application FPS and visually stable.

The real `kernel/flat.cpp` is independently compiled into a Xtensa BOOT
image and stored at NVS logical addresses 2048–3071 (separate from the
accepted BURNER test and Demo images). ATUM boots it and passes the existing
opaque context; RAITH owns the frame loop. Application code remains a
firmware callback. Native RGB565 artwork words are presented directly
(first frame compares every word with RAITH's big-endian output).
`Native565Framebuffer::pixels()` preserves the Display byte-order contract.
No direct writes into the LCD DMA buffer.

GT911 uses I2C SDA19/SCL20, no interrupt/reset pins, both standard addresses
probed, five contacts, and direct X/Y mapping based on physical V2.0 testing.
Raw coordinates equal to the configured width/height clamp to the final pixel.
Physical testing confirmed GT911 at 0x14, raw size 800x480, touch/move/release
and red crosshairs after reseating the touchscreen connector. The previous
reversed axes were corrected in the decoder; verify the corrected orientation
on hardware before accepting it.
Touch absence is reported and Hello World still runs. Observe serial
`TOUCH | ... x=... y=...` for down/move/release. For visual validation
use `pio run -c platformio-legacy.ini -e crowpanel_touch -t upload` (same app with red host
crosshair overlays at active touches); verify all four corners, multi-touch
and release on the physical panel. Raw-coordinate decode and RGB565
snapshot/clipping have native unit tests. CI builds both hardware variants;
actual LCD output, touch orientation and FPS require physical acceptance.
No arcade changes in this step.

### Isolated CrowPanel I2C diagnostic

```sh
pio run -c platformio-legacy.ini -e crowpanel_i2c -t upload
pio device monitor -b 115200
```

This separate firmware does not start the LCD, PSRAM, ATUM or RAITH, does
not alter the GT911 configuration, and does not change eFuses. It uses
the V2.0 schematic's GPIO19 SDA / GPIO20 SCL, releases the native USB
pads at runtime, and scans all non-reserved 7-bit addresses (0x08–0x77)
at 100, 50 and 400 kHz. ACK results include both 7-bit and 8-bit address
notation. It also reads the GT911 product ID at 0x5D and 0x14 using both
STOP and repeated-start transactions regardless of the address-probe
result. A register-address write is used only to select the read register.
The display is not initialized. Scan output repeats automatically;
the hardware must be tested using the UART0 bridge. Restore the normal
firmware with the crowpanel or crowpanel_touch environment.


## Cardputer ADV K132-ADV (experimental)

Current independent qualification: [RAITH-Ports Cardputer](https://github.com/vincentteuben/raith-ports/tree/main/targets/cardputer-adv).
`pio run -c platformio-legacy.ini -e cardputer_adv -t upload` then `pio device monitor -b 115200`.
Use the accepted ATUM-ports G0 procedure; back up firmware/data before upload.
No flash erase. The pinned Cardputer ATUM adapter retains its namespace;
RAITH uses logical addresses 2048–3071, away from the BURNER test.
The independent flat RAITH kernel renders one original KEHMRA SVG crown frame
through a native RGB565 surface and verifies every converted pixel before LCD
submission. Two 64,800-byte internal buffers, no PSRAM. Cold reboot should show
zero NVS writes. PASS does not verify physical panel readback. Keyboard and
general application integration are not yet in scope. Build and hardware
acceptance pending.

## File stream ownership

NULL and hosted ImageFilesystem enforce one active handle per path. Opening,
replacing, deleting or renaming an actively leased path fails with AccessDenied.
Close releases the lease; destruction releases an unclosed handle. Distinct paths
remain accessible. Calls must still be serialized and the filesystem must outlive
its handles. This is path lifetime protection, not a thread synchronization API.
Hosted writes retain the existing immediate RFS1 snapshot persistence policy.

## Mounted media (read-only)

`raith_mounted_readonly.h` provides a portable stdio-backed Filesystem for
trusted mounted volumes. It exposes bounded relative paths, seekable read-only
File handles and whole-file reads. One stream per instance; no writes,
formatting, directory listing or mount ownership. The platform mounts/unmounts
the media separately and must preserve its lifetime. Host acceptance covers
EOF, seek, capacity, traversal rejection and read-only enforcement.
