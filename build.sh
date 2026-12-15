#!/bin/sh
set -eu
cd "$(dirname "$0")"
# Shared ATUM/RAITH reference target names. Keep the historical no-argument
# iPad behavior and --build-only option for existing a-Shell users.
case "${1:-}" in
    null) shift; exec sh scripts/test_null.sh "$@" ;;
    ubuntu|linux) shift; exec pio run -e ubuntu "$@" ;;
    windows) shift; exec pio run -e windows "$@" ;;
    llm|LLM) shift; exec sh llm/build.sh "$@" ;;
    ipad) shift ;;
    ""|--build-only) ;;
    *) echo "Use null, ubuntu, windows, ipad or llm; embedded targets: RAITH-Ports" >&2; exit 2 ;;
esac
out=.pio/build/ipad
contracts=.pio/contracts
revision=b84042492a00d497d0939b10d534b3abf23e6bcb
echo "[1/4] Preparing RAITH iPad build..."
mkdir -p "$out" "$contracts"
echo "[2/4] Checking PocketOS-Contracts..."
if [ -f "$contracts/Display.h" ] && [ -f "$contracts/Touch.h" ]; then
    echo "  Using local contracts (offline)."
else
    echo "  Contracts missing; downloading once..."
    python3 scripts/download_contracts.py "$contracts" "$revision"
fi
echo "[3/4] Compiling and linking WebAssembly..."
clang++ --target=wasm32 -std=c++17 -O2 -ffreestanding \
    -fno-exceptions -fno-rtti -nostdlib -Iinclude -I"$contracts" \
    src/web.cpp -Wl,--no-entry -Wl,--export=frame -Wl,--export=pixels \
    -Wl,--export=pointer -Wl,--export-memory -Wl,--export=__wasm_call_ctors -Wl,--allow-undefined \
    -o "$out/raith.wasm"
echo "[4/4] Copying browser application..."
cp web/index.html "$out/index.html"
echo "Build complete: $out"
if [ "${1:-}" = "--build-only" ]; then
    exit 0
fi
echo "Starting RAITH web server: http://localhost:8080"
echo "Press Ctrl+C to stop the server."
python3 -m http.server 8080 --directory "$out"
