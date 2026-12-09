#!/bin/sh
set -eu
if [ "${1:-}" = "--crown-micro" ]; then
    exec sh "$(dirname "$0")/crown-micro/build.sh"
fi
if [ "${1:-}" = "--micro" ]; then
    exec sh "$(dirname "$0")/micro/build.sh"
fi
cd "$(dirname "$0")/.."
out=.pio/build/LLM
contracts=.pio/llm-contracts
revision=b84042492a00d497d0939b10d534b3abf23e6bcb
mkdir -p "$out" "$contracts"
if [ ! -f "$contracts/Display.h" ] || [ ! -f "$contracts/Touch.h" ]; then
    python3 scripts/download_contracts.py "$contracts" "$revision"
fi
exports="llm_version llm_width llm_height llm_pixels llm_clear llm_pixel llm_get_pixel llm_rect llm_pointer llm_contact_count llm_contact llm_keys llm_key_state llm_reset_input"
if [ "${1:-}" = "--graphics" ]; then
    # Emscripten supplies the C++ standard library needed by RASTA/KEHMRA/TinyXML2.
    command -v em++ >/dev/null || { echo "Install/activate Emscripten first"; exit 1; }
    python3 llm/deps.py
    deps=.pio/llm-deps
    em++ -std=c++17 -O3 -ffp-contract=off -Iinclude -I"$contracts" -c src/llm.cpp -o "$out/core.o"
    for src in llm/graphics.cpp "$deps/rasta/src/rasta.cpp" "$deps/kehmra/src/kehmra.cpp" "$deps/tinyxml2/tinyxml2.cpp"; do
        em++ -std=c++17 -O3 -ffp-contract=off -DDisplay=RastaDisplay -I"$deps/rasta/include" -I"$deps/kehmra/include" -I"$deps/tinyxml2" -c "$src" -o "$out/$(basename "$src").o"
    done
    exported=$(python3 -c 'import json,sys; print(json.dumps(["_"+x for x in sys.argv[1:]]))' $exports llm_input llm_input_capacity llm_line llm_circle llm_bitmap_text llm_vector_text llm_svg)
    em++ -O3 --no-entry "$out/core.o" "$out/graphics.cpp.o" "$out/rasta.cpp.o" "$out/kehmra.cpp.o" "$out/tinyxml2.cpp.o" \
      -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web,node -sALLOW_MEMORY_GROWTH=1 \
      -sEXPORTED_RUNTIME_METHODS=HEAPU8 -sEXPORTED_FUNCTIONS="$exported" -o "$out/graphics.mjs"
else
    flags=""
    for name in $exports; do flags="$flags -Wl,--export=$name"; done
    clang++ --target=wasm32 -std=c++17 -O2 -ffreestanding -fno-exceptions -fno-rtti \
      -fno-threadsafe-statics -nostdlib -DRAITH_LLM_FREESTANDING -Illm/freestanding -Iinclude -I"$contracts" \
      src/llm.cpp -Wl,--no-entry -Wl,--export-memory -Wl,--export=__wasm_call_ctors $flags -o "$out/raith.wasm"
fi
cp llm/index.html llm/runtime.mjs llm/example.mjs llm/crown.mjs "$out/"
echo "RAITH LLM target built: $out"
