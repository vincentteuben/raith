#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
out=.pio/build/LLM/crown-micro
contracts=.pio/llm-contracts
deps=.pio/llm-deps
mkdir -p "$out" "$contracts"
if [ ! -f "$contracts/Display.h" ] || [ ! -f "$contracts/Touch.h" ]; then
    python3 scripts/download_contracts.py "$contracts" b84042492a00d497d0939b10d534b3abf23e6bcb
fi
python3 llm/deps.py
python3 llm/crown-micro/prepare.py "$deps" "$out"
flags="--target=wasm32 -std=c++17 -Oz -flto -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffp-contract=off -nostdlib -Illm/crown-micro/shim"
graphics="-DDisplay=RastaDisplay -I$deps/rasta/include -I$deps/kehmra/include -I$out"
clang++ $flags -Iinclude -I"$contracts" -c src/llm.cpp -o "$out/core.o"
clang++ $flags -c llm/crown-micro/support.cpp -o "$out/support.o"
clang++ $flags $graphics -c "$deps/rasta/src/rasta.cpp" -o "$out/rasta.o"
clang++ $flags $graphics -c "$out/kehmra_geometry.cpp" -o "$out/kehmra.o"
clang++ $flags $graphics -c llm/crown-micro/crown.cpp -o "$out/crown.o"
exports=""
for name in llm_version llm_width llm_height llm_pixels llm_clear llm_pixel llm_get_pixel llm_rect llm_pointer llm_contact_count llm_contact llm_keys llm_key_state llm_reset_input llm_crown llm_rasta_line llm_input llm_input_capacity llm_bitmap_text llm_vector_text; do
    exports="$exports -Wl,--export=$name"
done
clang++ $flags -Wl,--no-entry -Wl,--export-memory -Wl,--export=__wasm_call_ctors -Wl,--strip-all $exports \
    "$out/core.o" "$out/support.o" "$out/rasta.o" "$out/kehmra.o" "$out/crown.o" -o "$out/raith.wasm"
# Legacy filename alias, identical bytes; keep old release links working.
cp "$out/raith.wasm" "$out/raith-crown.wasm"
# Native reference: original, unmodified SVG parser and the same pinned renderer.
native="-std=c++17 -O2 -ffp-contract=off"
c++ $native -Iinclude -I"$contracts" -c src/llm.cpp -o "$out/native-core.o"
c++ $native $graphics -DRAITH_CROWN_NATIVE_REFERENCE -c llm/crown-micro/crown.cpp -o "$out/native-crown.o"
c++ $native $graphics -c "$deps/rasta/src/rasta.cpp" -o "$out/native-rasta.o"
c++ $native $graphics -I"$deps/tinyxml2" -c "$deps/kehmra/src/kehmra.cpp" -o "$out/native-kehmra.o"
c++ $native -c "$deps/tinyxml2/tinyxml2.cpp" -o "$out/native-xml.o"
c++ $native llm/crown-micro/reference.cpp "$out"/native-*.o -o "$out/reference"
"$out/reference" "$out/reference.rgb565"
node llm/crown-micro/test.mjs
python3 llm/crown-micro/bundle.py "$out"

node llm/crown-micro/inline-test.mjs
