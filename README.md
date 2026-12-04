# NS2xPCSX

A PlayStation emulator for **Nintendo Switch 2** homebrew. NS2xPCSX brings PCSX ReARMed to a controller- and touch-friendly library with local covers, memory cards, and read-only NAS access.

**Current build: v0.1.1, hardware test build.** Game performance and compatibility on the actual Switch 2 have not yet been verified. This build uses the interpreter; it does not use a JIT.

## Quick start

1. Copy `NS2xPCSX.nro` to `/switch/NS2xPCSX/` on the SD card.
2. Put your own 512 KiB PlayStation BIOS dump in `/switch/NS2xPCSX/bios/`. Recommended filenames: `scph5500.bin`, `scph5501.bin`, or `scph5502.bin`.
3. Put your own discs in `/roms/ps1/`. The library accepts **CHD, CUE/BIN, PBP, and ISO**. For CUE/BIN, keep the CUE and its tracks together, and launch the CUE.
4. Launch from the homebrew menu. Test one local disc before trying the NAS.

No game images or BIOS files are included.

## Controls

| Input | Action |
| --- | --- |
| A / double-tap | Launch selected game |
| D-pad / left stick | Browse |
| L / R | Page, or hold to page quickly |
| ZL / ZR | Switch category |
| + | Toggle List / Grid |
| Tap Search / − | Search with the Switch keyboard |
| X / Y | Refresh SD library / Settings |
| L + R + Plus in game | Pause menu |
| B twice in library | Exit |

In-game button positions match the original PS1 pad: **Switch B = Cross**, **A = Circle**, **Y = Square**, and **X = Triangle**. This build uses one digital controller.

## In-game cheats and display

Open **L + R + Plus → Cheats**, then press **A** to toggle a code. **L/R** page through the list. The offline catalog contains 27,252 format-checked code groups across 1,057 disc serials; not all games, regions, or disc revisions are covered. Codes are matched by the serial inside the disc, not its filename, and start off each time you launch a game.

Turning off a code stops it from writing, but it does not undo changes already made in the game. To protect your regular progress, enabling the first code flushes your normal memory card, then disables memory-card and save-state writes for the rest of that play session. Return to the library and launch the game again to play and save normally. Cheat effects have not been verified across retail games.

OLED Black is the default for new installs. Existing theme selections are preserved. Version 0.1.1 reduces the cost of drawing frames and can catch up after short display stalls without changing the game's target speed. For an on-console reading, play continuously for at least 8 seconds, then look for the measured and target FPS line in `/switch/NS2xPCSX/launch.log`.

## Cover art and saves

Put a PNG or JPEG up to 1024 × 1024 in `/switch/NS2xPCSX/covers/`, named like the disc without its extension. Cover images are local; no scraper or account is required.

The pause menu has screen sizing, save/load state, reset, and return to library. Per-game memory cards and save states stay on the SD card. Save states are not a replacement for normal in-game saves.

<details>
<summary>Play from your NAS (SMB2/3)</summary>

Create `/switch/NS2xPCSX/smb.conf`:

```ini
host=192.168.1.10
share=Games
folder=ROMs/PS1
user=YOUR_READ_ONLY_USER
password=YOUR_PASSWORD
```

Use the NAS IPv4 address and a dedicated read-only account. Leave `folder=` blank for the share root. Keep the file private; it stores a password.

Select **Y → Refresh NAS library**, then switch to the **NAS** category. The app copies one standalone **CHD or PBP** of up to **900 MiB** to SD before starting it. Keep enough free space for the whole disc. **B** cancels a transfer. The app never writes to the NAS.

</details>

## Build and verification

With devkitA64, libounce, the Switch portlibs, CMake, Git, and Python 3 available:

```sh
bash tools/build.sh
bash tools/test.sh
```

The build produces `dist/NS2xPCSX.nro`. The host checks use an original synthetic PS-X program and do not need a BIOS or commercial disc.

On hardware, check one local disc, controller/audio, a memory-card save after restart, and one NAS CHD or PBP. If a launch fails, save `/switch/NS2xPCSX/launch.log` before trying another game.

## Credits and licenses

- [PCSX ReARMed](https://github.com/libretro/pcsx_rearmed/tree/921faa093e588c892d702b96419af2196f3d08dc) and its upstream PCSX contributors: the PlayStation core.
- [Libretro Database / Redump](https://github.com/libretro/libretro-database/tree/ede7f0e392cc58af98e9755363bafa3e0bc6bc01): cheat and disc metadata, distributed as standalone CC BY-SA 4.0 data.
- [libsmb2](https://github.com/sahlberg/libsmb2), stb, and Roboto: SMB, cover decoding, and fonts.
- SwitchNest: the NS2xPCSX interface, controls, and launcher art.

See [LICENSE](LICENSE) and the bundled third-party notices. Build scripts pin upstream sources.
