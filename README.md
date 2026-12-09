<p align="center"><img src="assets/icon.svg" width="128" height="128" alt="NS2xPCSX launcher icon"></p>

# NS2xPCSX

A PlayStation (PS1) emulator for Nintendo Switch 2, powered by PCSX ReARMed. Designed for a clean, controller-friendly experience with local and NAS game libraries.

**v1.0.0-Stable** · Nintendo Switch 2 · GPL-2.0-or-later

[**Download v1.0.0-Stable (ZIP)**](https://github.com/blueshockz47/NS2xPCSX-Enhanced/releases/download/v1.0.0-Stable/NS2xPCSX-v1.0.0-Stable.zip) · [Release notes](https://github.com/blueshockz47/NS2xPCSX-Enhanced/releases/tag/v1.0.0-Stable) · [Installation](#quick-start) · [NAS setup](#nas-setup)

## Screenshots

<p align="center">
  <a href="2026120907261700-5B6B09D4C1115282F7A4DD81E1281631L.jpeg"><img src="2026120907261700-5B6B09D4C1115282F7A4DD81E1281631L.jpeg" width="48%" alt="NS2xPCSX screenshot 1"></a>
  <a href="2026120907262800-5B6B09D4C1115282F7A4DD81E1281631L.jpeg"><img src="2026120907262800-5B6B09D4C1115282F7A4DD81E1281631L.jpeg" width="48%" alt="NS2xPCSX screenshot 2"></a>
  <a href="2026120907263700-5B6B09D4C1115282F7A4DD81E1281631L.jpeg"><img src="2026120907263700-5B6B09D4C1115282F7A4DD81E1281631L.jpeg" width="48%" alt="NS2xPCSX screenshot 3"></a>
</p>

## Features

- Modern animated XMB-style interface with sharp typography and optional still background.
- PS1 game library with cover art, search, list and grid views.
- CHD, CUE/BIN, PBP and ISO support for local games.
- Memory-card saves, save states and offline cheats.
- Configurable image filtering, FPS counter and game audio.
- Local two-player support with separately paired Joy-Con.
- Read-only SMB NAS library with SD caching for supported games.
- Optional docked 1440p or 4K library interface (not game rendering).

**Compatibility:** Native build and automated checks passed. Touch, Joy-Con pairing, docked 4K and real-game performance still require console validation. Performance varies by game.

## Requirements

- Nintendo Switch 2 with a compatible kaiHEN / hbmenu environment.
- SD card with sufficient free space.
- Your own legally obtained PS1 BIOS and game dumps.

## Quick start

1. Download the install ZIP above and copy its `switch` folder to the SD card root. You can also [build the NRO from source](#build-from-source).
2. Put your own **512 KiB PS1 BIOS dump** in `/switch/NS2xPCSX/bios/`. Recommended filenames: `scph5500.bin`, `scph5501.bin`, or `scph5502.bin`.
3. Put your games in `/roms/ps1/`. The library reads **CHD, CUE/BIN, PBP, and ISO**. Keep CUE/BIN files together and launch the CUE.
4. Open **NS2xPCSX** in hbmenu. Press **A** to play. Try a local game before setting up the NAS.

**Updating?** Replace only `/switch/NS2xPCSX/NS2xPCSX.nro` to keep your saves, covers, and settings. No BIOS files or games are included.

## Controls

| Button | Action |
| --- | --- |
| **A** | Play or select |
| **−** or tap search bar | Search |
| **+** | Switch List/Grid |
| **L/R** | Change library page or Settings tab |
| **ZL/ZR** | Change library category |
| **Y** | Open Settings |
| **B** twice in the library | Exit |
| **L + R + Plus** in-game | Open the pause menu on a full controller |

### Two-player setup

1. Open **Y → Settings → Controls → Pair two Joy-Con**.
2. Hold each controller sideways and press **SL + SR** on each separately, Player 1 first. If the pairing screen doesn’t open, use **HOME → Controllers → Change Grip/Order**.
3. Choose a game's local two-player mode. A left/right pair registered together still counts as one controller.

On a sideways Joy-Con, the stick acts as the D-pad, the four face buttons map by position, **SL/SR** are **L1/R1**, physical **+** or **−** is **Start**, and stick click is **Select**. The original L (or R) and ZL (or ZR) act as L2 and R2. Player 1 can open the in-game menu with **SL + SR + stick click**. This supports two standard digital PS1 ports, not Multitap or online play.

## Cover art, cheats, and playback

- **Cover art:** Put PNG or JPEG files up to 1024 × 1024 in `/switch/NS2xPCSX/covers/`. Use the same base filename as the game, e.g. `Example.png` for `Example.chd`.
- **Offline cheats:** Open **Cheats** from the pause menu. Codes are matched to the disc serial, not the filename, and start off. Turning on a cheat pauses memory-card and save-state writes for that session.
- **Playback:** Native 3D rendering, nearest-neighbor filtering, no frameskip, and game sound are the defaults. **Settings → Playback** offers **2x Bilinear** and **2x Enhanced**. They’re optional and may cost performance. The **FPS counter** is in **Display** and reports emulation speed, not the screen refresh rate.
- **Picture borders:** If a game has a dark strip inside the image, try **Pause → Top crop**, starting at **2%**. Leave it off for games without a border.

## NAS setup

Create `/switch/NS2xPCSX/smb.conf`:

```ini
host=192.168.1.10
share=Games
folder=ROMs/PS1
user=YOUR_READ_ONLY_USER
password=YOUR_PASSWORD
```

Use your NAS IPv4 address and a dedicated read-only SMB 2/3 account. Leave `folder=` blank to use the share root. Keep the file private because it stores the password.

Open **Settings → Library → Refresh NAS library**, then switch to the **NAS** category. NAS play supports standalone **CHD or PBP** files up to **900 MiB**. The disc is copied to SD before play, so leave enough free space. Press **B** to cancel. NS2xPCSX never writes to the NAS.

## Troubleshooting

If a game won’t launch, check the BIOS path and, for CUE/BIN games, that filenames match the CUE. When reporting an issue, include the app version, game, region, format, and relevant lines from `/switch/NS2xPCSX/launch.log`. Remove private paths or account information before sharing a log.

## Build from source

Install devkitA64, libounce, the Switch portlibs, CMake, Git, and Python 3, then run:

```sh
bash tools/build.sh
bash tools/test.sh
```

The build produces `dist/NS2xPCSX.nro`. It uses the PCSX ReARMed interpreter, not a JIT. Host tests use a synthetic PS1 program and don't require a BIOS or commercial game.

To run the optional typography regression on a host with FreeType development headers:

```sh
c++ -std=c++17 -O2 -Isrc tests/typography_test.cpp \
  $(pkg-config --cflags --libs freetype2) -o /tmp/ns2xpcsx-typography
/tmp/ns2xpcsx-typography
```

This checks text widths and grayscale hinting at the standard, 1440p, and 2160p UI scales without booting a game.

## Credits

- **SwitchNest**: NS2xPCSX frontend, Switch 2 integration, and launcher art.
- **[PCSX ReARMed](https://github.com/libretro/pcsx_rearmed)** and upstream **PCSX** contributors: PS1 emulation.
- **[Libretro Database](https://github.com/libretro/libretro-database)**, **Redump**, and original cheat authors: [disc metadata and cheat catalog](assets/psx-cheats-NOTICE.txt). The catalog is shipped separately under CC BY-SA 4.0.
- **[libsmb2](https://github.com/sahlberg/libsmb2)** and **[stb](https://github.com/nothings/stb)**: NAS access and cover decoding. The interface and launcher typography use **Open Sans** ([Apache 2.0](assets/fonts/OpenSans-Apache-2.0.txt), [notice](assets/fonts/NOTICE.txt)).

## License

The NS2xPCSX frontend is licensed under the [GNU General Public License v2.0 or later](LICENSE). Bundled third-party components retain their own licenses and notices.

## Support the project

NS2xPCSX is free. If you’d like to support future development and Switch 2 hardware testing, you can buy me a coffee.

[![Buy me a coffee on Ko-fi](https://img.shields.io/badge/Ko--fi-Buy%20me%20a%20coffee-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/blueshockz47)
