#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
W="$ROOT/.work"
export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
export DEVKITA64="${DEVKITA64:-$DEVKITPRO/devkitA64}"
export PATH="$DEVKITA64/bin:$DEVKITPRO/tools/bin:$PATH"
JOBS="${JOBS:-6}"
mkdir -p "$W/romfs" "$W/include" "$ROOT/dist"
test -f "$DEVKITPRO/libounce/cmake/Switch2.cmake" || { echo 'Install devkitA64 and libounce SDK first.' >&2; exit 1; }
bash "$ROOT/tools/core.sh" switch2
bash "$ROOT/tools/cheat_data.sh" "$W/romfs"
PIN=306b5ddd8d6048d9d77e1ae194b12abe617f156e
SMB="$W/libsmb2"
if [ ! -e "$SMB/.git" ]; then git init -q "$SMB"; fi
if ! git -C "$SMB" cat-file -e "$PIN^{commit}" 2>/dev/null; then
 git -C "$SMB" fetch --quiet --depth 1 https://github.com/sahlberg/libsmb2.git "$PIN"
fi
git -C "$SMB" checkout --quiet --detach "$PIN"
if [[ -n $(git -C "$SMB" status --porcelain --untracked-files=no) ]]; then exit 1; fi
cmake -S "$SMB" -B "$W/smb-build" -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/libounce/cmake/Switch2.cmake" \
 -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$W/smb-install" -DBUILD_SHARED_LIBS=OFF \
 -DENABLE_GSSAPI=OFF -DENABLE_UTILS=OFF -DENABLE_LIBKRB5=OFF
cmake --build "$W/smb-build" --parallel "$JOBS"
cmake --install "$W/smb-build"
fetch() {
 local url="$1" out="$2"
 if [[ ! -s "$out" ]]; then curl -fLSs --retry 2 "$url" -o "$out.part"; mv "$out.part" "$out"; fi
}
STB=6b5799bae8a1fe3792691ef4b72ae26434c3e799
fetch "https://raw.githubusercontent.com/nothings/stb/$STB/stb_image.h" "$W/include/stb_image.h"
fetch "https://raw.githubusercontent.com/nothings/stb/$STB/LICENSE" "$W/stb-LICENSE"
FONT=39570bea1f6cabad9ffd5fae5e59b05f8cfc79e2
BASE="https://raw.githubusercontent.com/Rodpad/SW2NES/$FONT/hbmenu/romfs"
fetch "$BASE/Roboto-Regular.ttf" "$W/romfs/Roboto-Regular.ttf"
fetch "$BASE/Roboto-Bold.ttf" "$W/romfs/Roboto-Bold.ttf"
fetch "$BASE/licenses/roboto-Apache-2.0.txt" "$W/Roboto-LICENSE"
(cd "$W/romfs"; sha256sum -c <<'END'
b2efabca5ea4bc56eea829713706b5cd0788b82aca153bd4adde9b1573933b4f  Roboto-Regular.ttf
9287925cae90ac480804094ff0876832065e2db116470da1f524d79ed9c18b70  Roboto-Bold.ttf
END
)
base64 -d "$ROOT/assets/icon.jpg.b64" > "$W/icon.jpg"
NX="$DEVKITPRO/libounce"; PL="$DEVKITPRO/portlibs/switch"; P2="$DEVKITPRO/portlibs/switch2"
aarch64-none-elf-g++ -std=gnu++17 -mcpu=cortex-a78c+crypto -mtp=soft -fPIE -O2 \
 -D__SWITCH__ -D__SWITCH2__ -ffunction-sections -fdata-sections -Wl,--gc-sections \
 -I"$NX/include" -I"$P2/include" -I"$PL/include" -I"$PL/include/freetype2" \
 -I"$W/include" -I"$W/smb-install/include" -I"$W/core/deps/libretro-common/include" \
 -specs="$NX/switch.specs" "$ROOT/src/main.cpp" "$ROOT/src/psx_core.cpp" "$ROOT/src/psx_smb.cpp" \
 -L"$P2/lib" -L"$PL/lib" -L"$NX/lib" -L"$W/smb-install/lib" \
 -Wl,--start-group "$W/core/pcsx_rearmed_libretro_libounce.a" -lsmb2 -lfreetype -lharfbuzz -lpng16 -lbz2 -lz -lnx -lm -Wl,--end-group \
 -o "$W/NS2xPCSX.elf"
nacptool --create 'NS2xPCSX' 'SwitchNest' '0.1.2' "$W/NS2xPCSX.nacp"
elf2nro "$W/NS2xPCSX.elf" "$ROOT/dist/NS2xPCSX.nro" --nacp="$W/NS2xPCSX.nacp" --icon="$W/icon.jpg" --romfsdir="$W/romfs"
(cd "$ROOT/dist"; sha256sum NS2xPCSX.nro > SHA256SUMS)
