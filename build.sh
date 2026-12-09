#!/bin/sh
set -eu
cd "$(dirname "$0")"
out=.pio/build/ipad
contracts=.pio/contracts
revision=b84042492a00d497d0939b10d534b3abf23e6bcb
echo "[1/4] Preparing RAITH iPad build..."
mkdir -p "$out" "$contracts"
echo "[2/4] Checking PocketOS-Contracts..."
# a-Shell does not require git: fetch the pinned source archive with Python.
python3 - "$contracts" "$revision" <<'PY'
import io, pathlib, sys, urllib.request, zipfile
root = pathlib.Path(sys.argv[1])
revision = sys.argv[2]
marker = root / ".raith-revision"
if not marker.exists() or marker.read_text().strip() != revision:
    print("  Downloading pinned contracts: " + revision, flush=True)
    url = "https://codeload.github.com/vincentteuben/PocketOS-Contracts/zip/" + revision
    with urllib.request.urlopen(url, timeout=30) as response:
        data = response.read()
        print(f"  Downloaded {len(data)} bytes; extracting...", flush=True)
        archive = zipfile.ZipFile(io.BytesIO(data))
    for item in archive.infolist():
        parts = pathlib.PurePosixPath(item.filename).parts[1:]
        if not parts or item.is_dir():
            continue
        if ".." in parts:
            raise ValueError("Invalid archive path")
        target = root.joinpath(*parts)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(archive.read(item))
    marker.write_text(revision + "\n")
    print("  Contracts ready.", flush=True)
else:
    print("  Using cached contracts.", flush=True)
PY
echo "[3/4] Compiling and linking WebAssembly..."
clang++ --target=wasm32 -std=c++17 -O2 -ffreestanding \
    -fno-exceptions -fno-rtti -nostdlib -Iinclude -I"$contracts" \
    src/web.cpp -Wl,--no-entry -Wl,--export=frame -Wl,--export=pixels \
    -Wl,--export=pointer -Wl,--export-memory -Wl,--allow-undefined \
    -o "$out/raith.wasm"
echo "[4/4] Copying browser application..."
cp web/index.html "$out/index.html"
echo "Build complete: $out"
echo "Serve: python3 -m http.server 8080 --directory $out"
