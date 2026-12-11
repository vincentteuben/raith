#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out="$1"
contracts="$2"
mkdir -p "$out"
"${CLANGXX:-clang++}" --target=wasm32 -std=c++17 -O2 -ffreestanding -fno-exceptions -fno-rtti -nostdlib \
    -Iinclude -Illm/freestanding -I"$contracts" kernel/web.cpp \
    -Wl,--no-entry -Wl,--export-memory -Wl,--strip-all \
    -Wl,--export=kernel -Wl,--export=raith_frame -Wl,--export=raith_width \
    -Wl,--export=raith_height -Wl,--export=raith_pixels -o "$out/raith.wasm"
python3 - "$out" <<'PY'
import pathlib,struct,sys,zlib
out=pathlib.Path(sys.argv[1])
p=(out/'raith.wasm').read_bytes()
(out/'raith.img').write_bytes(struct.pack('<4sHHIII',b'BOOT',1,4,len(p),0,zlib.crc32(p))+p)
PY
