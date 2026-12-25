# Third-party code

## In this repository

| Part | Where | Origin | Licence |
|---|---|---|---|
| Skate (2007) game code and the EA libraries it was built with | `source/` | decompiled from the Xbox 360 game by zombiedestroyer29 (<https://github.com/zombiedestroyer29>); EA's code | no licence stated (see the note below) |
| Libraries inside the game code | `source/packages/lua` (Lua 5.1), `source/packages/xceedzip` (zlib inside Xceed Zip), `source/packages/rwmovie/.../3rdparty/jpeg` (IJG libjpeg), `source/sk8/code/render/half` (OpenEXR `half`), `source/packages/massive` (parts of LibTomCrypt) | as shipped in the game | their notices are kept in the files |
| OffBoard mod: Skate 3 (2010) game code | `mods/offboard/src/port` | hand-decompiled from Skate 3 (Xbox 360) for this port | EA's code, no licence stated |
| RHI (D3D12 / Vulkan device layer) | `port/rhi` | adapted from rexglue-skate3 (Tom Clay; portions Xenia, Ben Vanik and contributors) | BSD 3-Clause, `port/rhi/THIRD_PARTY/rexglue-skate3-LICENSE.txt` |
| Controller input system and SDL driver | `port/platform/input_system.cpp`, `input_sdl.cpp` | adapted from rexglue / Xenia | BSD 3-Clause, `port/platform/THIRD_PARTY/LICENSE.rexglue-xenia.txt` |
| XMA decoder library build files | `port/audio/xma` | this project, around FFmpeg | LGPL-2.1-or-later, `port/audio/THIRD_PARTY/` |
| Online play's netcode: transport, encryption, replay-frame codec, protocol, client and server | `port/online/rust` | adapted from the Skate 2 PC port's online code (`skate2-net`) | GPL-3.0-only, `port/online/rust/LICENSE` |

The rest of `port/`, `mods/`, `cmake/` and `tools/` is this project's own code. A build with online play (`SK8_ONLINE`,
on by default) links `sk1net-ffi` from `port/online/rust` into `sk8`.

## Downloaded at build time (pinned in `cmake/sk8_deps.cmake`)

| Part | Version | Licence | In the release binaries |
|---|---|---|---|
| SDL 3 | libsdl-org/SDL 8bf3b72 (3.4 branch) | zlib | statically linked into `sk8` and `sk8convert` |
| Vulkan-Headers | v1.4.343 | Apache-2.0 / MIT | headers only |
| volk | 1.4.304 (0b17a76) | MIT | linked into `sk8` |
| Vulkan Memory Allocator | 1d8f600 | MIT | linked into `sk8` |
| FFmpeg | 8.0 | LGPL-2.1-or-later | `sk8xma.dll` / `libsk8xma.so`, a separate library the game loads at run time (replaceable) |
| DirectX Shader Compiler | v1.9.2609 | University of Illinois/NCSA (LLVM) + MIT | build tool only; compiles the PC shaders |

The release zips carry these licence texts in `licenses/`.

## Note on the game code

The decompiled game code is Electronic Arts' work. This repository publishes it so that people who own the game can
build and play it on PC; it contains no game data. The only game art is sk8.exe's icon
(`port/sk8pc/res/sk8pc.ico`), the game's Xbox 360 title image (Skate logo, (c) Electronic Arts). Electronic Arts
does not endorse this project.
