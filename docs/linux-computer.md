# RAITH Linux hosted computer — integration candidate

RAITH is the virtual computer, not PocketOS. All 26 contracts remain unchanged.
The SDL3/POSIX host supplies display presentation, keyboard, mouse/touch, gamepad,
PCM playback, monotonic timer, UTC clock and terminal console. Guest file paths
are stored in a bounded image, not passed to host file APIs. The image is replaced
atomically on successful writes; exclusive process access is assumed. Directory
fsync, concurrent writers, crash/power-loss and corruption recovery are not
qualified. Clock is initialized from UTC then remains virtual; memory and random
are virtual. ATUM owns the Bootloader contract. System reset/shutdown are requests
to the owning runtime.

Network, sockets, HTTP, GPIO, vibration, physical sensors and microphone capture
are unavailable in this initial offline target. Do not treat them as hardware
acceptance. The NULL target remains unchanged and deterministic. No PocketOS,
RASTA, KEHMRA or IRIE dependency.

Install SDL3 development libraries (the CI pins SDL 3.2.2; minimum 3.2.2 for the upstream audio gain fix) and run
`sh scripts/test_linux.sh`. This compiles and runs the hosted smoke suite using
SDL dummy video/audio; physical peripherals and long-run behavior are not tested.
No release qualification is implied.

The hosted test requires the SDL3 dummy audio device, checks injected keyboard and
mouse/touch release on focus loss, guest path validation, rename/remove, reopening
persistent data, and malformed guest image rejection. No silent audio skip.

The hosted regression additionally runs two 841-frame sessions with sustained
PCM playback, actual presentation and teardown, using both GCC and Clang at
-O2. RAITH_TRACE_TEARDOWN=1 logs each SDL resource-release boundary. The
stress test is a diagnostic reproduction candidate, not a confirmed fix for
PocketOS integration heap corruption.
