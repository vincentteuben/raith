#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
out=.pio/build/LLM/micro
contracts=.pio/llm-contracts
revision=b84042492a00d497d0939b10d534b3abf23e6bcb
mkdir -p "$out" "$contracts"
if [ ! -f "$contracts/Display.h" ] || [ ! -f "$contracts/Touch.h" ]; then
    python3 scripts/download_contracts.py "$contracts" "$revision"
fi
flags=""
for name in llm_version llm_width llm_height llm_pixels llm_clear llm_pixel llm_get_pixel llm_rect llm_pointer llm_contact_count llm_contact llm_keys llm_key_state llm_reset_input; do
    flags="$flags -Wl,--export=$name"
done
clang++ --target=wasm32 -std=c++17 -Oz -flto -ffreestanding -fno-exceptions -fno-rtti \
    -fno-threadsafe-statics -nostdlib -DRAITH_LLM_FREESTANDING -Illm/freestanding -Iinclude -I"$contracts" \
    src/llm.cpp -Wl,--no-entry -Wl,--export-memory -Wl,--export=__wasm_call_ctors -Wl,--strip-all \
    $flags -o "$out/raith.wasm"
python3 - "$out" <<'PY'
import base64, hashlib, json, pathlib, sys
p = pathlib.Path(sys.argv[1])
b = (p / "raith.wasm").read_bytes()
(p / "raith.b64").write_text(base64.b64encode(b).decode("ascii") + "\n")
(p / "manifest.json").write_text(json.dumps({"abi": 1, "width": 800, "height": 480, "format": "RGB565", "bytes": len(b), "sha256": hashlib.sha256(b).hexdigest()}, indent=2) + "\n")
print("RAITH Micro:", len(b), "bytes")
PY

python3 llm/micro/bundle.py "$out"
node llm/micro/app-test.mjs
