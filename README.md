<p align="center"><img src="assets/icon.svg" width="128" height="128" alt="NS2xPCSX launcher icon"></p>

# NS2xPCSX

PlayStation (PS1) emulator for **Nintendo Switch 2** running in **kaiHEN**. Browse your games from the SD card or NAS with a controller. The search bar also supports touch.

**Current test build: v0.1.10.** The Switch 2 build and automated checks passed. Real-game performance, compatibility, and live NAS play still need hardware testing.

## Quick start

1. Copy the `switch` folder from `NS2xPCSX-v0.1.10-test.zip` to the root of your SD card. The app should be at `/switch/NS2xPCSX/NS2xPCSX.nro`. If you already have the app, replace only the `.nro` to keep your saves and settings.
2. Put your own **512 KiB PS1 BIOS dump** in `/switch/NS2xPCSX/bios/`. Recommended filenames: `scph5500.bin`, `scph5501.bin`, or `scph5502.bin`.
3. Put your own game images in `/roms/ps1/`. The library reads **CHD, CUE/BIN, PBP, and ISO**. For CUE/BIN, keep the files together and select the CUE.
4. Open **NS2xPCSX** in kaiHEN. Try one local game before setting up the NAS.

No game images or BIOS files are included. If you don't have the test ZIP, see [Build from source](#build-from-source).

## Using the emulator

- **Library:** Press **A** to play. Press **+** to switch between list and grid, **L/R** to page, **ZL/ZR** to change category, and **Y** for settings. Tap **Search** or press **−** to open the keyboard. Search is the only touch target and is always enabled; game selection, paging and menus use the controller.
- **Pause menu:** Hold **L + R**, then press **+** to change screen size, crop a dark strip at the top, save or load a state, use cheats, reset, or return to the library.
- **Cover art:** Put a PNG or JPEG up to 1024 × 1024 in `/switch/NS2xPCSX/covers/`, using the game's filename without its extension. For example, `Example.chd` uses `Example.png`.
- **Display:** In **Y → Settings**, go to **Playback** and choose **Game filter → 2x Bilinear** to soften jagged edges or leave it at **Nearest** for crisp pixels. **FPS counter** shows measured emulation speed versus the game's target, not the display refresh rate. Both options are off by default. **3D resolution → 2x Enhanced** renders compatible low-resolution PS1 scenes at twice the internal resolution without switching your screen-size mode. Leave **Game filter** on **Nearest** for a sharper image. This can cost performance and typically won’t improve existing 2D assets or high-resolution modes.
- **Appearance:** OLED Black is the default for new installs. Your saved theme stays unchanged when you update. The library, settings, pause and cheats now use the same frosted glass design, with an ambient backdrop, clearer focus outlines, and Open Sans text rasterized at the actual UI resolution. An original XMB-inspired wave moves behind the library; set **Display → XMB wave motion** to **Still** to stop it. Switch between Display, Playback, Controls, and Library with **L/R**. Long titles and search text are shortened cleanly; supported accented characters are preserved. While docked, choose **Y → Settings → Display → Docked library resolution** to try 1440p or 4K for the library and settings. The library header uses a PlayStation-style controller graphic and leaves the resolution readout in Settings. Higher resolutions are experimental and only apply until you close the app. If the framebuffer cannot be opened, the app returns to 720p. Handheld, game rendering and in-game menu resolution remain unchanged.

<details>
<summary>In-game controls and cheats</summary>

This build supports two digital PS1 controllers. Switch **B** = Cross, **A** = Circle, **Y** = Square, and **X** = Triangle. Press **B** twice in the library to exit.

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

In the library, open **Y → Settings → Library → Refresh NAS library**, then switch to the **NAS** category. The app copies one standalone **CHD or PBP** (up to **900 MiB**) to the SD card before play. Keep enough free space for the whole disc. **B** cancels the copy, and the app never writes to the NAS. Relaunching the same NAS game in one app session can reuse its SD copy after checking that the NAS file still matches. The copy is removed when you exit normally or switch to another NAS game.

</details>

### Local two-player play

Open **Y → Settings → Controls → Pair two Joy-Con**. Detach both controllers and hold them sideways, then press **SL + SR** on each separately, in player order. If the pairing popup cannot open, use **HOME → Controllers → Change Grip/Order** instead. A left/right pair registered as a single controller still counts as one player.

Choose the local two-player mode in a game that supports it. A sideways stick acts as the PS1 D-pad, the four face buttons map by position, SL/SR are L1/R1, the physical + or − button is Start, and stick click is Select. The original L (or R) and ZL (or ZR) act as L2 and R2. **SL + SR + stick click** opens the in-game menu from the controller operating the app (normally Player 1). Full controllers keep their original controls. This uses the two standard digital PS1 ports, not a Multitap or online play.

## Default performance and sound

New installs use native 3D rendering, nearest-neighbor display filtering, no frameskip, and game sound on. Emulation follows each game's PS1 timing; it does not force a 50 Hz title to 60 Hz. Keep 2x Enhanced and 2x Bilinear off to give the emulator the most headroom; saved preferences are preserved when you update.

The [PCSX ReARMed core](https://docs.libretro.com/library/pcsx_rearmed/) uses its lightweight Simple sound interpolation with CD audio and XA decoding enabled. Output uses a continuous stereo resampler and primes a small queue before playback to absorb brief timing stalls. The app samples emulation FPS and logs empty-queue polls, audio buffer overflow, and submit errors in `/switch/NS2xPCSX/launch.log`. Those counters help diagnose stutter; they are not a guarantee of glitch-free audio. Real-game performance and audio still need a console test.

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

See [LICENSE](LICENSE) and the bundled third-party notices.
