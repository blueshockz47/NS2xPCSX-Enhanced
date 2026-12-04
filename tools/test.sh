#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -DNS2PSX_PARSE_ONLY -Isrc tests/smb_test.cpp src/psx_smb.cpp -o "$tmp/smb"
"$tmp/smb"
bash tools/cheat_data.sh "$tmp"
for suite in cheats video; do
  "${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra -Werror -Isrc "tests/${suite}_test.cpp" -o "$tmp/$suite"
done
"$tmp/cheats" "$tmp/psx-cheats.tsv"
"$tmp/video"
bash tools/core.sh host
CORE="$PWD/.work/core"
python3 tools/make_fixture.py "$tmp/fixture.exe"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Isrc -I"$CORE/deps/libretro-common/include" \
 tests/core_smoke.cpp src/psx_core.cpp "$CORE/pcsx_rearmed_libretro_ns2host.so" -lm -ldl -Wl,-rpath,"$CORE" -o "$tmp/core"
"$tmp/core" "$tmp/fixture.exe" "$tmp"
python3 tools/make_fixture.py "$tmp/fixture.iso"
"$tmp/core" "$tmp/fixture.iso" "$tmp"
