# Third-party code in the audio library: sk8xma (FFmpeg, LGPL 2.1 or later)

`sk8xma.dll` (Windows) / `libsk8xma.so` (Linux, Android) is the game's XMA audio decoder. It is built from
FFmpeg source code and is licensed under the **GNU Lesser General Public License version 2.1 or later**
(`COPYING.LGPLv2.1` in this directory). It is a separate library: the game does not link it, it loads it at
run time (`port/audio/xma/sk8xma_loader.c`), so you may replace it with your own build of the same source or a
modified version, as long as it exports the C API of `port/audio/xma/sk8xma.h` (API version 2).

## What it contains

| Part | Source | Licence |
|---|---|---|
| WMA Pro / XMA frame decoder | FFmpeg 8.0 (git tag `n8.0`), `libavcodec/wmaprodec.c`, compiled unmodified | LGPL-2.1-or-later |
| its helpers | FFmpeg 8.0 `libavcodec/{wma,wma_common,wma_freqs,sinewin,bitstream,vlc}.c` and the `libavutil` files listed in `port/audio/xma/CMakeLists.txt` (MDCT `tx*`, float DSP, memory, logging, frames, ...), unmodified | LGPL-2.1-or-later |
| `sk8xma.c` (XMA packet / frame cutting, the C API) | this project | LGPL-2.1-or-later (part of the library) |
| `ffcfg/config.h` (FFmpeg build configuration, portable C only) | this project | LGPL-2.1-or-later |

No GPL or non-free FFmpeg parts are used (`CONFIG_GPL 0`, `CONFIG_NONFREE 0`); no assembly.

## Source

* FFmpeg: <https://ffmpeg.org/>, source <https://git.ffmpeg.org/ffmpeg.git> tag `n8.0`
  (release tarball <https://ffmpeg.org/releases/ffmpeg-8.0.tar.xz>).
* The library's own files and build: `port/audio/xma/` of this project. Rebuild:

  ```
  cmake -S port/audio -B build-audio -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
        -DCMAKE_C_COMPILER_TARGET=i686-pc-windows-msvc -DCMAKE_CXX_COMPILER_TARGET=i686-pc-windows-msvc
        [-DSK8_FFMPEG_DIR=<an FFmpeg 8.0 tree>]          # without it, CMake fetches tag n8.0
  cmake --build build-audio --target sk8xma
  ```

  and put the resulting `sk8xma.dll` next to the game executable.

Whoever distributes the game with `sk8xma.dll` must ship this notice and the licence text, and offer the
corresponding source of the library (the FFmpeg 8.0 files named above plus `port/audio/xma`), as LGPL 2.1
section 6 requires.
