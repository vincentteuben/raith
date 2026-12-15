#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
OUT=${NULL_BUILD_DIR:-"$ROOT/build/null"}
mkdir -p "$OUT"
OUT=$(CDPATH= cd -- "$OUT" && pwd)
CONTRACTS=${CONTRACTS_DIR:-"$OUT/contracts"}
ATUM=${ATUM_DIR:-"$OUT/atum"}
get() {
    if [ ! -d "$1" ]; then git clone --no-checkout "https://github.com/vincentteuben/$2.git" "$1"; git -C "$1" checkout --detach "$3"; fi
    [ "$(git -C "$1" rev-parse HEAD)" = "$3" ] && [ -z "$(git -C "$1" status --porcelain --untracked-files=all)" ]
}
get "$CONTRACTS" PocketOS-Contracts dfc745064b8c35850cfd7b109e4a51248aeea5d0
get "$ATUM" atum 235cc76ee0e51faa3487a875a4f2c26d9e31c93a
"${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -DATUM_BURNER_NULL \
    -Iinclude -I"$CONTRACTS" -I"$ATUM/include" \
    tests-null/contract_acceptance.cpp "$ATUM/src/target/posix/bootloader.cpp" -o "$OUT/null-system"
rm -f "$OUT/storage.bin"
"$OUT/null-system" "$OUT/storage.bin"

"${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic \
    -Iinclude -I"$CONTRACTS" tests-null/file_acceptance.cpp -o "$OUT/file-acceptance"
"$OUT/file-acceptance" "$OUT/file-acceptance.rfs"
