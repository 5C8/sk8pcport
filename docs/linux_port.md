# Linux port

Status log and design of the Linux build of Skate1PC (branch `linux-port`). Newest status first in
"Status"; the survey of what was Windows-only is kept below as the reference for further work.

## Status

See the bottom of this file ("Status log") for the dated entries.

## Decisions

| Decision | Why |
|---|---|
| **The Linux build is 32-bit x86 (i686), like the Windows one.** It runs on any x86-64 Linux with the i386 runtime libraries (glibc, libstdc++, the Vulkan loader + driver, X11 / Wayland client libraries: what Steam's runtime already installs). | The game is 32-bit code: the decomp keeps the Xbox 360 / PDB data layouts (32-bit pointers), ~650 pointer -> 32-bit integer sites in ~180 files (docs/survey_cpu.md section 6), RW4w32 arenas with 32-bit pointers. x86-64 needs the RW4w64 work (docs/DECISIONS.md 2026-11-18) on both Windows and Linux first: see "64-bit" below. |
| **The game keeps its Windows personality.** Game code is compiled exactly as on Windows (`EA_PLATFORM_WINDOWS`, `rwHOST_WIN32`, `_MSC_VER` 1944, `_M_IX86`), with the MSVC x86 data layouts (`-fshort-wchar -malign-double -mms-bitfields -mlong-double-64`). The Win32 / MSVC CRT / Winsock subset it calls is implemented on POSIX in `port/compat/win32` (a small "Winelib"). | No game source changes per platform (other lanes' branches merge cleanly); the code paths the Windows build tested run on Linux too. The alternative (an `EA_PLATFORM_LINUX` build) would need Linux branches in hundreds of EA package files that never had them. |
| `_WIN32` keeps meaning "the host is Windows". | The platform layer, the RHI, SDL and the converter decide with it; on Linux they take their POSIX / SDL paths. |
| clang 23 (the Windows build's version), official LLVM release on the build machine. | `-fno-strict-bool` (cmake/sk8_compile.cmake) exists from clang 23; Ubuntu 26.04 ships 20-22. |
| Window, input, audio: SDL3 (the same tree the Windows build uses for pads). | One portable dependency; X11 + Wayland; PipeWire / PulseAudio / ALSA loaded at run time. |
| Renderer: the Vulkan back end of port/rhi (the only one compiled off Windows). | D3D12 is Windows-only. docs/vulkan_status.md has the back end's state and numbers. |
| Paths (XDG, the existing POSIX branches of options.cpp / saves_paths.cpp): settings `~/.config/Skate` (`video.ini`, `input.ini`), cache (pipeline cache) `~/.cache/Skate`, logs and crash reports `~/.local/state/Skate`, saves `~/.local/share/Skate/Saves/<gamertag>/`. Each honours its `XDG_*_HOME`. | The Windows split (%APPDATA% / %LOCALAPPDATA% / Documents\My Games) mapped to the XDG base directories. |
| Crash handling: signals -> log + a text report (`sk8_<date>_<time>_<pid>.txt` in the dump directory) with module+offset frames; no minidumps. Asserts (`DebugBreak`) are logged and continue, as on Windows. | `llvm-symbolizer --obj=sk8 <offset>` (or addr2line) resolves the frames of the shipped, symbol-stripped binary when its debug file is kept. |

## How it is built

Ubuntu 26.04 (WSL) build machine, no root needed:

```
tools/linux/make_sysroot.sh ~/sysroot32          # i386 headers + libraries from the distribution's packages
export SK8_LLVM_DIR=~/tools/LLVM-23.1.0-Linux-X64 SK8_LINUX_SYSROOT=~/sysroot32
cmake --preset linux-i686-relwithdebinfo   # SDL 3, Vulkan headers / volk / VMA, FFmpeg 8.0, the Linux dxc: pinned
                                            # downloads unless SK8_SDL3_DIR, SK8RHI_VULKAN_DEPS_DIR, SK8_FFMPEG_DIR, RE_PC_DXC are set
cmake --build out/build/linux-i686-relwithdebinfo --target sk8pc
```

On a distribution with multilib packages installed (`gcc-multilib g++-multilib libvulkan-dev:i386 libx11-dev:i386 ...`)
`SK8_LINUX_SYSROOT` stays empty. Presets: `linux-i686-relwithdebinfo`, `linux-i686-release` (-O3, ThinLTO),
`linux-i686-debug` (cmake/toolchains/linux-i686-clang.cmake).

Products: `sk8` (the game), `sk8convert` (first-run converter), `libsk8xma.so` (XMA decoder, LGPL, loaded at run time),
next to each other, `data/` beside them after the import.

## The compat layer (port/compat/win32)

* `include/`: `<windows.h>`, `<winsock2.h>`, `<io.h>`, `<direct.h>`, `<tchar.h>` ... answer the names (only on the
  Linux include path). `sk8win32.h` (Win32 types and functions), `sk8win32_crt.h` (MSVC CRT names; force-included by
  the platform prelude), `sk8win32_interlocked.h`, `winsock2.h` (Winsock structures with their Windows layout; the
  functions are bound by asm labels to `sk8ws_*`, so nothing is renamed by macros).
* `src/`: `threads.cpp` (CreateThread with Win32 stack reserve semantics, waits, APCs), `sync.cpp` (events, mutexes,
  semaphores, waitable timers on one lock + per-waiter condition variables; critical sections are recursive futex
  locks of the Win32 x86 size), `files.cpp` (CreateFile & co. on file descriptors, overlapped requests complete at
  once, FindFirstFile on readdir + fnmatch, the CRT `_open` / `fopen` family), `kernel.cpp` (virtual memory with 64 KB
  granularity, time at 10 MHz, modules: `.dll` names -> `.so` next to the executable, environment, string conversion),
  `net.cpp` (Winsock on BSD sockets: option / ioctl / error translation, select on poll, overlapped WSA I/O finished
  by a poller thread), `crt.cpp` (MSVC CRT functions, 16-bit wide strings incl. MSVC-style wide printf), `misc.cpp`.
* Rules learnt on the way:
  * **Never allocate through operator new in this layer**: the game replaces the global operator new with its own
    allocator, whose set-up calls VirtualAlloc / CreateMutex here (MallocAlloc / MallocNew / Persistent<> in
    handles.h). The platform's path filter (fsguard_posix.cpp) follows the same rule.
  * Globals with constructors are made on first use (the game's static initialisers call in before ours run).
  * Paths: every game path goes through `sk8w_path_filter` (the platform's file guard: Xbox devices, save packages,
    allowed directories) and then `\` -> `/` and a per-component case-insensitive match.

## Source changes made for the Linux build (all neutral on Windows)

* Include spellings fixed to the on-disk case and `/` (tools/linux/fix_include_case.py; re-run after merges that add
  includes): ~300 files, one line each.
* Opaque enum declarations (`enum X;`, MSVC extension) got their `int` underlying type on both the declaration and the
  definition (17 enums).
* EABase: `SK8_POSIX` + predefined `EA_PLATFORM_WINDOWS` selects the Windows branch on Linux; `ssize_t` from
  `<sys/types.h>`.
* Hermes (eventsys): member-function registrations keep the object after an 8-byte member function pointer
  (`kObjectSlot`), since pointers to members are 8 bytes in the Itanium ABI.

## Survey: what was Windows-only (2026-11-27)

| Area | Windows | Linux |
|---|---|---|
| Toolchain | clang-cl style (`i686-pc-windows-msvc`), MSVC STL / UCRT, lld-link, .rc resources | clang `i686-linux-gnu`, libstdc++ / glibc, lld; MS compiler identity predefined; shader containers embedded with `.incbin` (generated/sk8_shaders_incbin.S) |
| Win32 API in game code (~110 kernel32 functions, ~35 Winsock functions, ~60 MSVC CRT names) | system DLLs | port/compat/win32 |
| Platform layer (port/platform) | crash_win32 (vectored handlers, dbghelp, minidumps), fsguard_win32 (IAT hooks), guardalloc_win32, ubsan_win32, window Win32 bits, XInput | crash_posix.cpp, fsguard_posix.cpp; guardalloc / ubsan: Windows-only debug tools (not built); XInput driver off (SDL drives Xbox pads) |
| Window | rhi window_win32.cpp, borderless full screen by hand | rhi window_sdl3.cpp (SDL3, X11 / Wayland), SDL full screen (desktop mode), Alt+Enter; `--offscreen` = SDL's offscreen video driver (headless Vulkan surface) |
| Renderer | D3D12 (default) or Vulkan | Vulkan only (re_pc_core picks it), VkSurface from SDL_Vulkan_CreateSurface |
| Audio out | XAudio2 2.9 | SDL3 audio stream (audiosink_sdl3.cpp): PipeWire / PulseAudio / ALSA |
| Frame limiter | high-resolution waitable timer | clock_nanosleep absolute + short spin (re_pc_core.cpp) |
| XMA decoder | sk8xma.dll | libsk8xma.so (same FFmpeg 8.0 sources) |
| Converter | sk8convert.exe, shaders as RCDATA | sk8convert; shaders `.incbin`; the `--pc-shaders` tree is matched case-insensitively |
| Paths | %APPDATA% / %LOCALAPPDATA% / Documents | XDG (above) |
| Case sensitivity | none | includes fixed in the source; data paths resolved per component at run time (files.cpp) |

## 64-bit (x86-64)

Not done; the Linux build is i686 for the same reasons as the Windows one. What x64 needs (both OSes):
* RW4w64 arenas (pointer-widened; converter + runtime fixups) and every `_types` struct read from data audited
  (docs/survey_build.md item 7, docs/survey_cpu.md section 6: ~650 pointer -> u32 sites).
* `long` is 64-bit on Linux x86-64 (LP64) but 32-bit on Windows x64 (LLP64): the Linux x64 build would also need
  `long` audited in data structures (the compat layer's DWORD = unsigned long would become 64-bit: DWORD must then be
  `unsigned int`).
* The Itanium-ABI points above (member function pointers, tail padding) apply unchanged.

## Release packaging (Linux zip)

* Contents: `sk8`, `sk8convert`, `libsk8xma.so`, `gamecontrollerdb.txt` (optional), licences (FFmpeg LGPL notice,
  SDL zlib), a `README-Linux.txt`.
* Link: SDL3 static (as on Windows); libstdc++ / libgcc dynamic (or `-static-libstdc++ -static-libgcc` to drop
  the i386 libstdc++ requirement); everything else from the system: glibc (i386), `libvulkan.so.1` (i386) and a
  Vulkan driver with i386 ICDs (Mesa's `mesa-vulkan-drivers:i386`, NVIDIA's 32-bit libraries), X11 / Wayland /
  PulseAudio / PipeWire client libraries (dlopen'ed by SDL; missing ones only disable that backend).
* glibc baseline: the binary needs the glibc it was linked against or newer (time64 symbols: glibc 2.34+). Build on
  the oldest distribution to support (e.g. an Ubuntu 22.04 / Steam runtime sniper container) for a wide baseline.
* `RUNPATH=$ORIGIN` so `libsk8xma.so` and an optional bundled `libstdc++.so.6` load from the game folder.

## Status log

### 2026-11-27 (first day)

* **Builds:** every game library, the platform layer, the RHI (Vulkan), renderengine_pc, sk8xma (FFmpeg 8.0),
  sk8convert and `sk8` compile and link for i686 Linux with clang 23 (official LLVM release) against an i386 sysroot
  made without root rights (tools/linux/make_sysroot.sh). The branch also has linux-vulkan merged (Vulkan back end
  parity + 5.5x speed-up, SDL surface hook: docs/vulkan_status.md).
* **Converter on Linux:** `sk8convert import <Xbox 360 folder> <out>` converts the whole disc (8548 files, 9.2 GB in,
  ~8 min in WSL from an exFAT drive); the .big archives it writes are **byte-identical** to the Windows converter's
  (anim, miscload, miscboot, scene: same MD5 as <converted PC data>). One .sp pending, as on Windows.
* **Game on Linux (WSLg, lavapipe / llvmpipe, `--offscreen`):** boots (static init, allocator, file system, d: mapping,
  file guard, crash handler, SDL pads thread, Vulkan device + swap chain on a headless surface), loads the boot
  data, plays the EA / EAHD / Skate intro movies (VP6, ~90 fps on llvmpipe at 1280x720 4x MSAA; screenshots via
  RE_PC_SCREENSHOT match the movie) and enters StateBootFlow.
* **Open blocker: heap corruption at ~15 s** (right after the intro movies, while the simulation workspace is built
  and anim.big / miscload.big are mounted). Symptoms vary with timing: the xcore DynamicSmallObjectAllocator's
  free lists hold a bogus pointer (a page's `FreeBlock` = 0x00800090 / 0x00900090 -> SIGSEGV at 0x800010 / 0x900010 in
  `DynamicSmallOjbectAllocator::Alloc`), or the BigHandler streamed decompressor asserts ("Internal error in
  decompressor") and the rwfilesys thread returns into string bytes. Reproduces almost every run when pinned to two
  CPUs (`taskset -c 0-1`), ~50 % unpinned, not under lldb unpinned. Ruled out: the compat critical sections (stress
  test passes), operator-new re-entrancy (fixed), small thread stacks (fixed: Win32 1 MB reserve), the converted data
  (identical), the renderengine_pc / compat / XMA interfaces under `-malign-double` (same layouts), the BigHandler
  temp-buffer size theory (watched: not hit). Next steps: (1) find the first write of the bad value with a
  watchpoint on the page header (deterministic with `settings set target.disable-aslr true` + taskset; the page
  differs between runs, so first log the DSOA page addresses), (2) check the Windows build pinned to 2 cores for the
  same crash (a game race the Windows timing hides), (3) record_layouts.py diff (279 records differ in size, mostly
  smaller on Linux: Itanium tail-padding reuse; larger ones have member-function pointers: Flow states, collision
  GPInstance/VolumeMethods, eastl mem_fun) for any hand-sized pool among them.
* Not yet tested on Linux: audio output (SDL3 sink builds; WSLg's PulseAudio needs the i386 libpulse plugins on the
  library path), pads, saves, free skate.

### 2026-11-27 (second session): playable to free skate

* **Heap corruption found and fixed** (a0843c5f): with 16-bit `wchar_t`, LLVM's loop-idiom pass turned hand-written
  16-bit string loops (`LocalizerManager::StringLength`, the compat `sk8w_wcslen`) into calls of glibc's `wcslen`, which
  counts 32-bit characters. Too-short lengths gave undersized buffers, and the "(c) 2007 Electronic Arts" text overwrote
  the small-object allocator's free lists. Fix: `-fno-builtin-wcs*/wmem*` for every 16-bit-wchar TU (verify with
  `llvm-nm -u` that no game archive references glibc `wcs*`). Found with the new `SK8_DSOA_VALIDATE=all`, which names the
  block in front of a stomp.
* Other Linux-only ABI traps fixed on the way:
  * libstdc++'s `std::wstring` instantiations are 32-bit: the extern templates of `basic_string` are off.
  * The game's global `operator new` is the process' one on Linux, so shared libraries' threads (llvmpipe) allocate
    through it and take eathread dynamic thread handles. The table is 256 on POSIX (16 overflowed into an assert
    recursion), and the compat layer marks foreign threads finished when they exit.
  * MSVC printf length prefixes (`%I64x` ...) are rewritten for glibc (the character schema's asset names crashed the
    world load). `<cstdio>` must come before the macros.
  * Save-package searches map the whole spec and report console names (sk8pc_saves_test: 0 failures on Linux).
* **Verified on Linux (WSLg, lavapipe):**
  * Front end: title, press START, memcard flows, the name keyboard (pad), the autosave question.
  * Main menu (StateMainMenu).
  * **Free skate** via the debug FE quick start (data/startup.ini `kbDebugFE=1` + data/debugfe.ini, docs/boot_log.md):
    BAM, skater pushing on the left stick.
  * **Audio** through SDL3 → PulseAudio (WSLg's server). Test runs need the sysroot's `pulseaudio` library dir on
    `LD_LIBRARY_PATH`; a normal install has it in the system.
  * **Saves:** `ALIAS_<name>.sav` + `.info` written to `~/.local/share/Skate/Saves` (tests: `--saves <dir>`).
* **Not verified on Linux:** physical pads. WSL has no HID passthrough without usbipd, so pads were driven by
  `--autopress` only. The SDL driver itself starts ("SDL 3.5.0 gamepads").
* Test-input note: the title screen ignores START once its attract timer restarts the intro. Scripted runs should
  press START several times, 2 s apart.
* **Test zip on an old glibc baseline:**
  * Built against the Ubuntu 22.04 i386 sysroot (`make_sysroot.sh` with `SUITE=jammy`) with
    `-DSK8_LINUX_STATIC_CXX=ON`, then packed with `tools/linux/package_linux.py <build dir> <zip>`. The script refuses
    an ELF that needs libstdc++/libgcc_s, lacks RUNPATH `$ORIGIN`, or uses GLIBC symbols newer than 2.35.
  * Result: `sk8` and `sk8convert` need only libc, libm and the standard `/lib/ld-linux.so.2`. SDL3 is linked in;
    Vulkan, X11, Wayland and PulseAudio are opened at run time.
  * From a clean folder with fresh XDG dirs on the newer userland, the zip boots straight into debug-FE free skate
    and runs for 125 s with no assert and no crash.
  * On the 22.04 userland itself it boots, loads the front end and starts the world load. Then, about 20 s in, every
    llvmpipe raster thread calls a null function from JIT code: Ubuntu 22.04's lavapipe (Mesa 23.2, LLVM 15) fails on
    one of the world's fragment shaders. The same happens with a real X11 swap chain (private Xvfb), so the game's
    off-screen path is not involved.
  * That lavapipe also lacks `VK_EXT_headless_surface`, so `--offscreen` there renders with no swap chain (supported).
  * GPU drivers on 22.04 are untested; WSL has none.

### 2026-11-27: on release-integration (with the PS3 converter and the mods)

* Merged into `release-integration`; log and tests in docs/release_integration.md ("merge of linux-port").
* The first-run window now runs on Linux too: before, it was switched on from `WinMain` only. The Linux test ran
  end to end: Skate 1 import, then the mods' Skate 3 step. The step's helper is `sk8convert` next to `sk8` (no `.exe`).
* `port/shaders/out` must be complete before the first configure. Otherwise the post-FX TUs silently compile the
  Xbox microcode fallback, which floods the log with `FloatShaderStateIterator` asserts in the world.
* OffBoard on Linux: dismount, run, mount work.
