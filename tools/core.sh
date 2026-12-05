#!/usr/bin/env bash
# Build the pinned upstream PCSX ReARMed core without dynamic recompilation.
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
core="$root/.work/core"
pin=921faa093e588c892d702b96419af2196f3d08dc
url=https://github.com/libretro/pcsx_rearmed.git
mode=${1:-switch2}
jobs=${JOBS:-4}

case "$mode" in
    switch2|host) ;;
    *) echo "Usage: $0 [switch2|host]" >&2; exit 2 ;;
esac
mkdir -p "$core"
if [[ ! -e "$core/.git" ]]; then
    git -C "$core" init -q
fi
if ! git -C "$core" cat-file -e "$pin^{commit}" 2>/dev/null; then
    git -C "$core" fetch --no-tags --depth=1 "$url" "$pin"
fi
if [[ $(git -C "$core" rev-parse --verify HEAD 2>/dev/null || true) != "$pin" ]]; then
    git -C "$core" checkout --detach "$pin"
fi
if [[ -n $(git -C "$core" status --porcelain --untracked-files=no) ]]; then
    echo "Tracked modifications in the pinned core; refusing to build." >&2
    exit 1
fi

common=(-C "$core" -f Makefile.libretro -j "$jobs" DYNAREC=0 USE_ASYNC_CDROM=0
        USE_ASYNC_GPU=0 USE_ASYNC_SPU=0 HAVE_PHYSICAL_CDROM=0)
if [[ "$mode" == host ]]; then
    if [[ "$root/tools/core-host.exports" -nt "$core/pcsx_rearmed_libretro_ns2host.so" ]]; then
        rm -f "$core/pcsx_rearmed_libretro_ns2host.so"
    fi
    make "${common[@]}" platform=unix NO_UNDEF_CHECK=1 TARGET=pcsx_rearmed_libretro_ns2host.so "EXTRA_LDFLAGS=-Wl,--no-undefined,-version-script=$root/tools/core-host.exports"
    printf '%s\n' "$core/pcsx_rearmed_libretro_ns2host.so"
else
    fallback="$root/../enhanced-work/sdk/root/opt/devkitpro"
    if [[ -z ${DEVKITPRO:-} ]]; then
        if [[ -d /opt/devkitpro/libounce ]]; then DEVKITPRO=/opt/devkitpro; else DEVKITPRO=$fallback; fi
    fi
    export DEVKITPRO
    export DEVKITA64="${DEVKITA64:-$DEVKITPRO/devkitA64}"
    export PATH="$DEVKITA64/bin:$DEVKITPRO/tools/bin:$PATH"
    if [[ ! -f "$DEVKITPRO/libounce/switch2_rules" || ! -x "$DEVKITA64/bin/aarch64-none-elf-gcc" ]]; then
        echo 'A devkitPro SDK with libounce and devkitA64 is required; set DEVKITPRO.' >&2
        exit 1
    fi
    flags="-DNO_DYLIB -D__SWITCH__ -D__SWITCH2__ -I$DEVKITPRO/libounce/include"
    flags+=" -I$DEVKITPRO/portlibs/switch2/include -I$DEVKITPRO/portlibs/switch/include"
    flags+=" -mcpu=cortex-a78c+crypto -mtp=soft -fPIE"
    make "${common[@]}" platform=libounce STATIC_LINKING=1 EXTRA_TARGETS= \
        OBJDIR=obj/s2xpcsx-libounce-static-nodylib TARGET=pcsx_rearmed_libretro_libounce.a "CPPFLAGS=$flags"
    printf '%s\n' "$core/pcsx_rearmed_libretro_libounce.a"
fi
