#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -DNS2PSX_PARSE_ONLY -Isrc tests/smb_test.cpp src/psx_smb.cpp -o "$tmp/smb"
"$tmp/smb"
bash tools/cheat_data.sh "$tmp"
for suite in cheats video glass audio joycon xmb search_touch; do
  "${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra -Werror -Isrc "tests/${suite}_test.cpp" -o "$tmp/$suite"
done
"$tmp/cheats" "$tmp/psx-cheats.tsv"
"$tmp/video"
"$tmp/glass"
"$tmp/audio"
"$tmp/joycon"
"$tmp/xmb"
"$tmp/search_touch"
bash tools/core.sh host
if [[ ! -f .work/libsmb2/include/smb2/libsmb2.h ]]; then
  mkdir -p .work/libsmb2
  git -C .work/libsmb2 init -q
  git -C .work/libsmb2 fetch -q --depth 1 https://github.com/sahlberg/libsmb2.git 306b5ddd8d6048d9d77e1ae194b12abe617f156e
  git -C .work/libsmb2 checkout -q --detach FETCH_HEAD
fi
"${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra -Werror -Isrc -I.work/libsmb2/include \
  tests/smb_cache_test.cpp src/psx_smb.cpp -o "$tmp/smb-cache"
(cd "$tmp"; ./smb-cache)
CORE="$PWD/.work/core"
python3 tools/make_fixture.py "$tmp/fixture.exe"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Isrc -I"$CORE/deps/libretro-common/include" \
 tests/core_smoke.cpp src/psx_core.cpp "$CORE/pcsx_rearmed_libretro_ns2host.so" -lm -ldl -Wl,-rpath,"$CORE" -o "$tmp/core"
"$tmp/core" "$tmp/fixture.exe" "$tmp"
python3 tools/make_fixture.py "$tmp/fixture.iso"
"$tmp/core" "$tmp/fixture.iso" "$tmp"
"$tmp/core" "$tmp/fixture.iso" "$tmp" enhanced
