#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
out="${1:-$root/.work/romfs}"
src="$root/.work/cheats-src"
pin=ede7f0e392cc58af98e9755363bafa3e0bc6bc01
mkdir -p "$src" "$out"
if [[ ! -e "$src/.git" ]]; then git init -q "$src"; fi
if ! git -C "$src" cat-file -e "$pin^{commit}" 2>/dev/null; then
 git -C "$src" fetch --quiet --depth 1 https://github.com/libretro/libretro-database.git "$pin"
fi
git -C "$src" restore --source="$pin" --staged --worktree -- 'cht/Sony - PlayStation' 'metadat/redump/Sony - PlayStation.dat' LICENSE
python3 "$root/tools/cheat_catalog.py" "$src" "$out/psx-cheats.tsv"
cp "$src/LICENSE" "$out/psx-cheats-LICENSE.txt"
cp "$root/assets/psx-cheats-NOTICE.txt" "$out/psx-cheats-NOTICE.txt"
