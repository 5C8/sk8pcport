# sk8pcport

A native PC port of **Skate** (EA Black Box, 2007), the first game of the series, for Windows and Linux.

The port is built from a matching decompilation of the Xbox 360 game: the game's own C++ code, compiled for x86 with
a PC platform layer, a Direct3D 12 / Vulkan renderer and a converter for the game data. It is not an emulator and it
does not run the console executable.

**No game files are included.** You need your own copy of Skate for Xbox 360 or PlayStation 3. On the first start the
game converts that copy for the PC.

## Credits

The decompiled Skate source code that this port is built on comes from
**zombiedestroyer29** (<https://github.com/zombiedestroyer29>).

Third-party code and its licences are listed in [THIRD_PARTY.md](THIRD_PARTY.md).

## Features

- Native 32-bit x86 build of the game code for Windows and Linux.
- Renderers: Direct3D 12 (default) and Vulkan on Windows (environment variable `SK8_RHI=vulkan` picks Vulkan; if the
  chosen one does not start the other one is tried), Vulkan on Linux.
- Video settings in the game's own options menus: window or borderless full screen, resolution, render scale, any
  aspect ratio (HUD placed at the screen edges on wide screens), MSAA off / 2x / 4x / 8x, vsync, frame rate limit,
  anisotropic filtering. They are saved in `video.ini`.
- Controllers: Xbox pads (XInput) and, through SDL 3, DualSense / DualShock 4, Switch and other pads, with rumble.
  The game is played with a controller.
- Game data from an Xbox 360 copy (disc image `.iso` or the game folder) or a PlayStation 3 copy (disc image `.iso`,
  decrypted or with its `.dkey`, or the extracted disc folder). The first-run window checks and converts it.
- Saves are plain files in your documents folder.
  Xbox 360 skater saves can be brought over with `python tools/saves/xbox_save_to_pc.py <save>`
  (docs/saves_xbox_import.md).
- Two optional mods, compiled in and switchable in the game (SETTINGS > MODS):
  - **OffBoard**: Skate 3's off-board controls in Skate 1. Y gets off the board (stand, walk, run, jump), Y gets back on.
    The carried board is gripped with Skate 3's hand poses, the world (streaming, traffic, pedestrians) follows the
    walking skater, and his collision fits through gates as in Skate 3.
  - **High Cam**: Skate 3's high on-board camera, matched to retail Skate 3 (drop predictor, collision, grind shots;
    air spins do not turn the camera).

  Both mods use animations, graphs and sounds from Skate 3, so they need your own copy of Skate 3 for Xbox 360 (retail,
  May 2010). Without it they stay off and the game plays as stock Skate.
- Online multiplayer on Windows and Linux. Open **Online** from the main menu and sign in. Use **Lobby Browser**
  to join a public game or **Custom Match** to host one. Press **T** in a game to chat.

## Playing

1. Download the zip for your system from the Releases page and extract it to a folder you can write to.
2. Start the game: `sk8.exe` on Windows, `./sk8` on Linux.
3. On the first start a small window asks for your copy of Skate. Pick the disc image (`.iso`) or the game folder.
   The conversion takes a few minutes and needs about 8 GB of free disk space in the game folder. Then the game starts.
4. After the import the window offers the optional Skate 3 step for the mods. Pick your Skate 3 (Xbox 360) disc image
   or game folder, or skip it. You can add it later with `sk8.exe --skate3-data` (Linux: `./sk8 --skate3-data`).

Requirements:

- A CPU with AVX2 and FMA3 (Intel Haswell / AMD Excavator or newer).
- Windows 10 or 11 (64-bit) with a Direct3D 12 or Vulkan 1.1 GPU driver.
- Linux: x86-64 with the 32-bit (i386) runtime: glibc 2.35 or newer, `libvulkan1:i386` and a 32-bit Vulkan driver
  (Mesa `mesa-vulkan-drivers:i386`, or the NVIDIA 32-bit libraries), and for sound the 32-bit PulseAudio or PipeWire
  client library. `README_linux.txt` in the zip lists the Debian / Ubuntu packages.
- A controller.

`sk8 --help` lists the command line options (window size, renderer, MSAA, the data, settings and save folders).

## Folders

The install folder holds the programs and, after the first start, `data/` (the converted game data). Everything else
goes to your user folders:

| | Windows | Linux |
|---|---|---|
| Game data | `<install>\data` | `<install>/data` |
| Settings (`video.ini`, `input.ini`, `mods.ini`) | `%APPDATA%\Skate` | `~/.config/Skate` (`$XDG_CONFIG_HOME`) |
| Saves | `Documents\My Games\Skate\Saves` | `~/.local/share/Skate/Saves` (`$XDG_DATA_HOME`) |
| Shader / pipeline cache | `%LOCALAPPDATA%\Skate\cache` | `~/.cache/Skate` (`$XDG_CACHE_HOME`) |
| Log and crash reports | `%LOCALAPPDATA%\Skate\logs`, `...\crashes` | `~/.local/state/Skate` (`$XDG_STATE_HOME`) |

The mods' data is built into `<install>/data/mods`. A new import of Skate replaces `data/`, and the window then offers
the Skate 3 step again.

## Building

The build is CMake + Ninja with clang (the game is 32-bit code: the decomp keeps the console's 32-bit data layouts).
Configure downloads pinned versions of SDL 3, the Vulkan headers, volk, Vulkan Memory Allocator, FFmpeg 8.0 (only the
XMA decoder is compiled) and the DirectX Shader Compiler, checks their SHA-256, and compiles the PC shaders from the
shader sources in this tree (Python 3). `cmake/sk8_deps.cmake` lists them; each can be pointed at a local copy instead
(`SK8_SDL3_DIR`, `SK8RHI_VULKAN_DEPS_DIR`, `SK8_FFMPEG_DIR`, `RE_PC_DXC`) for offline builds. Building needs no game
files.

### Windows

Needs: LLVM 23 (clang, lld, llvm-rc) installed in `C:\Program Files\LLVM` (the presets use that path), Visual Studio
2022 or its Build Tools with the C++ workload and a Windows 10/11 SDK (clang uses their headers and libraries and finds
them itself), CMake 3.25+, Ninja, Python 3.8+.

```
cmake --preset win32-release
cmake --build out/build/win32-release --target sk8pc sk8convert sk8xma
```

Products in
`out/build/win32-release`: `sk8.exe`, `sk8convert.exe`, `sk8xma.dll`. Other presets: `win32-relwithdebinfo` (-O2, no
LTO, faster to build), `win32-debug`. The release zip was built with `win32-release` plus a profile for profile-guided
optimisation (`-DSK8_PGO=USE -DSK8_PGO_PROFILE=<file>`, see `cmake/sk8_optimize.cmake`); the profile is not in the
repository and is not needed.

### Linux

Needs: clang / lld 23 (the official LLVM release works: `SK8_LLVM_DIR`), CMake 3.25+, Ninja, Python 3, and the i386
development files: either the distribution's multilib packages, or a sysroot made by `tools/linux/make_sysroot.sh`
(no root rights needed; `SUITE=jammy` gives the Ubuntu 22.04 baseline the release zip uses).

```
tools/linux/make_sysroot.sh ~/sysroot32-jammy          # SUITE=jammy for a glibc 2.35 baseline
export SK8_LLVM_DIR=~/LLVM-23.1.0-Linux-X64 SK8_LINUX_SYSROOT=~/sysroot32-jammy
cmake --preset linux-i686-relwithdebinfo -DSK8_LINUX_STATIC_CXX=ON
cmake --build out/build/linux-i686-relwithdebinfo --target sk8pc sk8convert sk8xma
python3 tools/linux/package_linux.py out/build/linux-i686-relwithdebinfo sk8pcport-Linux-x86.zip
```

`docs/linux_port.md` explains the Linux build (a small Win32 compatibility layer, SDL 3 window / audio / input, the
Vulkan renderer).

### Developer notes

`docs/` holds the design notes of the port: `build_plan.md` (structure of the build), `design_render_pc.md` (renderer),
`first_run_import.md` (the import window and converter), `ps3_source.md` (PS3 data), `saves.md`, `video_settings.md`,
`linux_port.md`, `DECISIONS.md` (decision log). `port/converter/README.md` documents `sk8convert`, the data converter
the game runs on the first start (it also works as a command line tool).

## Removing the mods

The mods live in `mods/` and hook into the game through marked one-line hooks.

- In the game: SETTINGS > MODS, or `sk8 --mod offboard=off` / `--mod highcam=off` for one run.
- From the build: `-DSK8_MOD_OFFBOARD=OFF` and / or `-DSK8_MOD_HIGHCAM=OFF` builds stock Skate.
- From the source: remove OffBoard first (`git apply -R mods/offboard/skate1_hooks.diff`, then delete
  `mods/offboard/`), then High Cam (`git apply -R mods/highcam/skate1_hooks.no_offboard.diff` when OffBoard is already
  gone, `mods/highcam/skate1_hooks.diff` otherwise; then delete `mods/highcam/`). A hook left behind is a compile error.
  `mods/offboard/README.md` and `mods/highcam/README.md` have the details. Without mods the first-run window does not
  offer the Skate 3 step.

## Known limitations

- Online play requires matching client and server versions.
- The PlayStation button prompt style keeps the Xbox wording in a few tutorial texts (the button art follows the
  style); the table of PlayStation texts is made from game files and is not part of this repository.
- The mods only accept the retail Skate 3 for Xbox 360 (May 2010) with unmodified data files.

## Legal

This is a fan project. It is not affiliated with, endorsed or sponsored by Electronic Arts. Skate is a trademark of
Electronic Arts Inc. You need your own legally obtained copy of the game; this repository and its releases contain no
game data or game files.
