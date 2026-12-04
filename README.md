<p align="center"><img src="assets/icon.svg" width="128" height="128" alt="NS2xPCSX launcher icon"></p>

# NS2xPCSX

PlayStation (PS1) emulator for **Nintendo Switch 2** running in **kaiHEN**. Browse your games from the SD card or NAS with a controller or touchscreen.

**Current test build: v0.1.3.** The Switch 2 build and automated checks passed. Real-game performance, compatibility, and live NAS play still need hardware testing.

## Quick start

1. Copy the `switch` folder from `NS2xPCSX-v0.1.3-test.zip` to the root of your SD card. The app should be at `/switch/NS2xPCSX/NS2xPCSX.nro`. If you already have the app, replace only the `.nro` to keep your saves and settings.
2. Put your own **512 KiB PS1 BIOS dump** in `/switch/NS2xPCSX/bios/`. Recommended filenames: `scph5500.bin`, `scph5501.bin`, or `scph5502.bin`.
3. Put your own game images in `/roms/ps1/`. The library reads **CHD, CUE/BIN, PBP, and ISO**. For CUE/BIN, keep the files together and select the CUE.
4. Open **NS2xPCSX** in kaiHEN. Try one local game before setting up the NAS.

No game images or BIOS files are included. If you don't have the test ZIP, see [Build from source](#build-from-source).

## Using the emulator

- **Library:** Press **A** or double-tap to play. Press **+** to switch between list and grid, **L/R** to page, **ZL/ZR** to change category, and **Y** for settings. Tap **Search** or press **−** to open the keyboard.
- **Pause menu:** Hold **L + R**, then press **+** to change screen size, crop a dark strip at the top, save or load a state, use cheats, reset, or return to the library.
- **Cover art:** Put a PNG or JPEG up to 1024 × 1024 in `/switch/NS2xPCSX/covers/`, using the game's filename without its extension. For example, `Example.chd` uses `Example.png`.
- **Display:** In **Y → Settings**, choose **Game filter → 2x Bilinear** to soften jagged edges or leave it at **Nearest** for crisp pixels. **FPS counter** shows measured emulation speed versus the game's target, not the display refresh rate. Both options are off by default. **3D resolution → 2x Enhanced** renders compatible low-resolution PS1 scenes at twice the internal resolution without switching your screen-size mode. Leave **Game filter** on **Nearest** for a sharper image. This can cost performance and typically won’t improve existing 2D assets or high-resolution modes.
- **Appearance:** OLED Black is the default for new installs. Your saved theme stays unchanged when you update.

<details>
<summary>In-game controls and cheats</summary>

This build uses one digital PS1 controller. Switch **B** = Cross, **A** = Circle, **Y** = Square, and **X** = Triangle. Press **B** twice in the library to exit.

Open the pause menu and select **Cheats**. Press **A** to toggle a code and **L/R** to page through the list. Codes are matched to the disc's internal serial, not the filename. Some discs and revisions have no matching codes.

Cheats start off. Enabling one protects your normal progress by pausing memory-card writes and disabling save-state actions until you relaunch the game. Turning off a code doesn't undo what it already changed.

</details>

<details>
<summary>Play from a NAS (SMB2/3)</summary>

Create `/switch/NS2xPCSX/smb.conf`:

```ini
host=192.168.1.10
share=Games
folder=ROMs/PS1
user=YOUR_READ_ONLY_USER
password=YOUR_PASSWORD
```

Use your NAS IPv4 address and a dedicated read-only account. Leave `folder=` blank to use the share root. Keep the file private: it stores your password.

In the library, open **Y → Refresh NAS library**, then switch to the **NAS** category. The app copies one standalone **CHD or PBP** (up to **900 MiB**) to the SD card before play. Keep enough free space for the whole disc. **B** cancels the copy, and the app never writes to the NAS. Relaunching the same NAS game in one app session can reuse its SD copy after checking that the NAS file still matches. The copy is removed when you exit normally or switch to another NAS game.

</details>

## Troubleshooting

If a game has a dark strip inside the picture, try **Pause → Top crop**, starting at **2%** and increasing only if needed. This trims game pixels from the top edge; leave it off for games without a border. It does not remove bars added by a screen-size mode.

If a game doesn't launch, check the BIOS and game paths above. For CUE/BIN, check that the filenames listed in the CUE match the files on your SD card. If you're reporting a problem, include the game, region, format, and `/switch/NS2xPCSX/launch.log`. To get an FPS reading, play uninterrupted for about eight seconds before checking the log.

## Build from source

Install devkitA64, libounce, the Switch portlibs, CMake, Git, and Python 3, then run:

```sh
bash tools/build.sh
bash tools/test.sh
```

The build produces `dist/NS2xPCSX.nro`. It uses the PCSX ReARMed interpreter, not a JIT. Host tests use a synthetic PS1 program and don't require a BIOS or commercial game.

## Credits

- **SwitchNest**: NS2xPCSX frontend, Switch 2 integration, and launcher art.
- **[PCSX ReARMed](https://github.com/libretro/pcsx_rearmed)** and upstream **PCSX** contributors: PS1 emulation.
- **[Libretro Database](https://github.com/libretro/libretro-database)**, **Redump**, and original cheat authors: [disc metadata and cheat catalog](assets/psx-cheats-NOTICE.txt). The catalog is shipped separately under CC BY-SA 4.0.
- **[libsmb2](https://github.com/sahlberg/libsmb2)**, **[stb](https://github.com/nothings/stb)**, and **Roboto**: NAS access, cover decoding, and the interface font. The launcher wordmark uses **Open Sans** outlines. Thanks to **[Rodpad / SW2NES](https://github.com/Rodpad/SW2NES)** for the Roboto asset source used by the build.

See [LICENSE](LICENSE) and the bundled third-party notices.

## Glass interface test build

The v0.1.4 test build restyles the gallery, search, settings, pause and cheat menus. Open **Y → Settings → Docked library resolution** to choose **Standard (720p)**, **1440p docked**, or **4K docked** for the current session. Higher resolutions are for the library and its settings only; gameplay and the existing scaling controls are unchanged. The high-resolution renderer returns to Standard when unavailable. Native compilation and offscreen rendering passed; real docked operation and performance remain unverified.

## Typography update

v0.1.5 uses Open Sans Regular and Semibold for UI text, with grayscale antialiasing, a clean upright wordmark, rebalanced button labels, and width-aware truncation. The bundled fonts and license are in `assets/fonts/`. Emulation and gameplay rendering are unchanged.

To run the optional typography regression on a host with FreeType development headers:

```sh
c++ -std=c++17 -O2 -Isrc tests/typography_test.cpp $(pkg-config --cflags --libs freetype2) -o /tmp/ns2xpcsx-typography
/tmp/ns2xpcsx-typography
```

This checks text widths and grayscale hinting at the standard, 1440p, and 2160p UI scales without booting a game.

## Playback defaults

v0.1.6 keeps native 3D resolution, nearest scaling and sound on as the fresh-install defaults. 2x enhancement is still optional, and saved preferences are preserved. PCSX ReARMed uses region-native timing, no intentional frameskip, Simple SPU interpolation, and keeps CD audio, XA audio and the upstream reverb default. A phase-continuous stereo resampler and bounded output queue help avoid gaps between audio batches. See the [upstream core options](https://docs.libretro.com/library/pcsx_rearmed/). The host cadence test covers a simulated one-frame stall at 50 and 60 Hz. Docked and handheld performance are not hardware-verified. For a console check, run one local music-heavy game and review the FPS and audio queue diagnostics in `/switch/NS2xPCSX/launch.log`.
