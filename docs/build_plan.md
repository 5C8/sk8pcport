# Skate 1 PC: build plan

How the native build is organised, what the macro set is, how to add things, what is kept out
of the PC build and who owns it. Numbers: `docs/build_status.md` (regenerate with
`python tools/build_status.py`).

## 1. Layout

| path | what |
|---|---|
| `CMakeLists.txt`, `CMakePresets.json` | the build; presets `win32-debug`, `win32-relwithdebinfo` (clang, target `i686-pc-windows-msvc`, Ninja, `out/build/<preset>`) |
| `cmake/sk8_compile.cmake` | definitions and compiler options shared by every library |
| `cmake/sk8_include_dirs.cmake` | the include path (curated, ordered) |
| `cmake/excluded_sources.tsv` | sources kept out of the PC build: glob, owning lane, reason |
| `cmake/sources/*.cmake` | generated: one source list per library (`tools/gen_sources.py`) |
| `cmake/sources/tu_map.tsv`, `excluded.tsv` | generated: class and library of every source; every excluded file with its lane |
| `cmake/libs/<lib>.cmake` | optional hand-written per-library settings, included after the target exists |
| `tools/gen_sources.py` | source-list generator |
| `tools/build_status.py` | dashboard: builds with `ninja -k 0`, writes `docs/build_status.md` + `.tsv` |
| `port/xdk_shim/` | PC headers under the Xbox SDK names (`<xtl.h>`, `<xbox.h>`, `<xbdm.h>`, `<xboxmath.h>`); first on the include path |
| `port/compat/ppc/` | `<ppcintrinsics.h>`, `<vectorintrinsics.h>`: VMX128 / PPC intrinsics on SSE (CPU lane) |
| `port/platform/` | library `sk8_platform`: implementations / logged stubs of what the shim declares, one `.cpp` per API family; `include/sk8pc/stub.h` has `SK8_STUB()` |
| `source/` | the game tree. `packages/xenonsdk` is never on the PC include path |

Configure and build:

```
cmake --preset win32-relwithdebinfo
python tools/build_status.py                      # everything, incremental
python tools/build_status.py win32-relwithdebinfo rwcore xcore   # some libraries; prints their errors
```

## 2. Translation units and libraries

The shipped game was built from bulk ("unity") units. `tools/gen_sources.py` reproduces that:

* a source that `#include`s other sources is a **unit** and is compiled (`<module>_lib.cpp`,
  `bb_runtime.*.cpp`, `codegen.cpp`, ...);
* a source included by a unit is a **member** and is never compiled on its own;
* every other source is **direct**: one translation unit per file (the units whose member list
  was not recovered are empty files; their members are the direct files of the directory);
* `cmake/excluded_sources.tsv` removes dead code and platform-bound files.

The scan understands `#if defined(EA_PLATFORM_XENON) ... #elif ... #else ... #endif` inside
units: an include in the Xbox-only branch does not make its target a member on PC, and such a
file is not compiled on its own either (class `xenon-member`).

One static library per package / game module:

| sources under | library |
|---|---|
| `packages/<pkg>/...` | `<pkg>` |
| `packages/chaosrwbuilder/dev/build/<grp>/<pkg>/...` (EA's bulk units) | `<pkg>` |
| `build/<grp>/<pkg>/...` | `<pkg>` |
| `sk8/code/<section>/...` | `sk8_<section>` |
| `port/platform/*.cpp` | `sk8_platform` |

Header-only packages (EABase, coreallocator, endian, sk8extern, ...) have no library; their
directories are on the global include path.

Game modules (`sk8_*`) were compiled with `/Yu` against `sk8/code/pch.h`; the build
force-includes that header for them (`-include`). `-DSK8_USE_PCH=ON` precompiles it for real;
leave it OFF until the header itself compiles, otherwise one PCH error hides every TU's own
errors.

### Adding things

* **A source file**: put it in the tree, add its `#include` to the owning unit if it is a unit
  member, run `python tools/gen_sources.py`, commit the regenerated `cmake/sources`.
* **A PC twin of an Xbox file** (policy: never delete the Xbox file; sibling directory named by
  the package's convention, e.g. `host/win32`, `target/win32`, `source/pc`, `x86/`):
  * member of a unit: select it inside the unit,
    `#if defined(EA_PLATFORM_XENON)` / `#include ".../xbox2/x.cpp"` /
    `#elif defined(EA_PLATFORM_WINDOWS)` / `#include ".../win32/x.cpp"` / `#else` / `#error`;
  * direct file: add a row for the Xbox file to `cmake/excluded_sources.tsv` with lane `xenon`;
  * then delete the row that excluded the Xbox file for your lane, regenerate.
* **A library**: nothing to do; a new `packages/<pkg>` or `sk8/code/<section>` directory with
  sources becomes a library at the next generator run. Per-library include order, definitions
  or PC-only sources go in `cmake/libs/<lib>.cmake` (`${lib}` is the target).
* **An include directory**: `cmake/sk8_include_dirs.cmake`. Do not add a directory that holds a
  file named like a C library header (`assert.h`, `math.h`, `string.h`, `memory.h`, `float.h`,
  `locale.h`): `-I` directories also answer `<...>` includes.
* **An Xbox SDK function**: declare it in the matching `port/xdk_shim` header with the XDK's
  signature, implement it in `port/platform/<family>.cpp`. A function without a real
  implementation calls `SK8_STUB()` (logs once per call site: `[sk8 stub] Name (file:line)`),
  then returns the value that means "not available" on the console.

## 3. Macro set

Replaces the Xbox build's `_XBOX`, `XBOX`, `_XBOX_VER=200` (never defined on PC; `_M_PPC` is
not defined either). Passed on the command line by `cmake/sk8_compile.cmake`:

| macro | meaning |
|---|---|
| `EA_PLATFORM_WINDOWS=1` | EABase platform. Pre-defined so bulk units can test it before any header is included; EABase derives the rest: `EA_PLATFORM_MICROSOFT`, `EA_PLATFORM_DESKTOP`, `EA_PLATFORM_WIN32`, `EA_PROCESSOR_X86`, `EA_SYSTEM_LITTLE_ENDIAN`, `EA_PLATFORM_PTR_SIZE 4`, `EA_PLATFORM_WORD_SIZE 4`, `EA_CACHE_LINE_SIZE 64` |
| `rwHOST_WIN32=1`, `rwTARGET_WIN32=1` | RenderWare host / target (the tree's family: `rwHOST_XBOX2`, `rwTARGET_XBOX2`); also defined by `include/win32/rw/core/base/{detail/hosttype,targtype}.h` together with `rwHOST_ENDIAN` / `rwTARGET_ENDIAN` = `rwLIENDIAN`, pointer sizes |
| `EA_DEBUG=1`, `RWDEBUG=1` | the "zd" (Debug-Opt) flavour: asserts and debug features stay in. `_DEBUG` / `NDEBUG` are left to the CMake configuration (they only select the C runtime; the tree never tests them) |
| `SK8_VMX_FMA=1` | VMX compat layer: `__vmaddfp` / `__vnmsubfp` fused like the console |
| `SK8_PC=1` | for port-only code without an EA-era macro |
| `WIN32`, `_WINDOWS`, `WIN32_LEAN_AND_MEAN`, `NOMINMAX`, `_CRT_SECURE_NO_WARNINGS`, `_CRT_NONSTDC_NO_*`, `_USE_MATH_DEFINES`, ... | Windows / CRT hygiene |

Every TU force-includes `port/xdk_shim/sk8_platform_prelude.h` first (EABase's configuration from line 1;
C TUs get the macro-only config headers), so `#if defined(EA_...)` never sees an undefined EABase macro;
`tools/check_branches.py` (part of the dashboard) guards it. Audit: `docs/branch_audit.md`.

Rules for code:

* Xbox-only code stays, behind `EA_PLATFORM_XENON` (or the package's own family, e.g.
  `rwHOST_XBOX2`).
* Windows-only code (Win32 API) goes behind `EA_PLATFORM_WINDOWS` / `EA_PLATFORM_MICROSOFT`.
* Anything that is merely "not Xbox" is written portable and keyed on what it depends on:
  `EA_SYSTEM_LITTLE_ENDIAN` / `EA_SYSTEM_BIG_ENDIAN`, `EA_PROCESSOR_X86` / `_X86_64` /
  `_POWERPC` / `_ARM`, `EA_PLATFORM_PTR_SIZE`, `EA_PLATFORM_UNIX`, `EA_COMPILER_MICROSOFT`.
  EABase now also recognises Linux and Android.

Compiler options: C++14 (the oldest the current Microsoft STL accepts), `-fms-compatibility
-fms-extensions -fdelayed-template-parsing` (VC8's lenient templates), `-fno-strict-aliasing`,
`-ffp-contract=off` (only the explicit intrinsics fuse), `-mavx2 -mfma` (FMA3 is the minimum
CPU; `SK8_ARCH_FLAGS`), C sources as gnu90. Warnings are off (`-w`); a list of VC8-isms that
clang treats as errors is downgraded in `sk8_compile.cmake`. `-ferror-limit` is
`SK8_ERROR_LIMIT` (40) so the dashboard sees more than the first error.

EABase type notes: with a C++11 compiler `char16_t` / `char32_t` are the native types (not
`wchar_t` as on the XDK compiler) and `EA_CHAR16("x")` is `u"x"`; only PlasmaSDK uses them.

## 4. What was ported in the foundation pass

| package | change |
|---|---|
| EABase | `eaplatform.h` / `eacompiler.h` / `eacompilertraits.h` / `eabase.h` multi-platform again: Xenon, Windows (x86, x64, ARM), Linux, Android; VC++, clang, GCC |
| eathread | `x86/eathread_atomic_x86.h` (Interlocked on Microsoft platforms, `__atomic` builtins elsewhere), `x86/eathread_sync_x86.h`; `eathread_atomic.h` / `eathread_sync.h` select by `EA_PROCESSOR_*`; `AtomicPointer` is pointer-sized on 64-bit; 22 headers that included `powerpc/eathread_atomic_powerpc.h` directly now include `eathread_atomic.h`; the `% 6` hardware-thread placement is Xenon-only, elsewhere an ideal-processor hint |
| rwcore | `include/win32` (host / target types: little-endian, `uintptr_t` host pointers) and `host/win32`, `target/win32` sources beside the xbox2 ones, selected in `bb_runtime.rwcore.cpp`; `RWENDIANSWAP*` swap when host and target byte order differ; `ConvertBig` / `ConvertLittle` / `make_id32` / `PutBig` / `GetBig` have little-endian branches |
| endian | `little/endian.h` |
| rwstdc | `host/generic/rwmemcpy.cpp`; a union member name fixed in the two `ConvertfToA` |
| ppmalloc | `source/pc/eageneralallocatordebugpc.cpp` (call stack capture) |
| xcore | heaps on `VirtualAlloc`; physical heaps through the platform layer's `XPhysicalAlloc`; `XALLOCATOR_IS_PHYSICAL` asks `Sk8IsPhysicalAddress()` off the console; the measured physical amount is capped at 384 MB |
| rwmath | the xbox2 `vpu` detail compiles unchanged on the VMX compat layer + the `xboxmath.h` shim |

Decisions taken here that an owner may want to revisit:

1. **rwcore win32 target = authentic PC RW4 base resources** (user decision, DECISIONS.md
   2026-11-18), see section 4a.
2. **Physical memory budget on PC = 384 MB** (`kPCPhysicalMemoryLimit` in `xallocator.cpp`).
3. **`xboxmath.h` shim is partial and uses the C library for trig**: not bit-identical to the
   console's polynomial versions. Reproducing xboxmath is CPU-lane work.
4. **Native `char16_t`** instead of `wchar_t` (above).
5. **Utility drive: mount fails** (`XMountUtilityDrive` stub), so the game runs without the
   `cache:` install step.

## 4a. Base-resource classes on PC (RW4w32)

`packages/rwcore/1.01.00/include/win32/rw/core/resource/resourcetarget.h`:

| index | PC | Xbox 360 (`include/xbox2`) |
|---|---|---|
| 0 | `BASERESOURCE_MAINMEMORY` | MAINMEMORY |
| 1 | `BASERESOURCE_DISPOSABLE` (type id 0x10030; holds all GPU data on PC) | DISPOSABLE |
| 2 | `BASERESOURCE_UNINITIALIZED` | PHYSICAL (0x10031) |
| 3 | `BASERESOURCE_DISPOSABLE_UNINITIALIZED` | UNINITIALIZED |
| 4 | - | DISPOSABLE_UNINITIALIZED |
| count | `BASERESOURCE_NUMBEROFBASERESOURCETYPES = 4` | 5 |

`BASERESOURCE_PHYSICAL` = `BASERESOURCE_DISPOSABLE` on PC, so the `Xbox2GetPhysical*`
accessors and `Xbox2PhysicalResource*` types return / describe the class-1 block; type-name
table has 4 entries. `rw::BASERESOURCE_PHYSICAL_IS_SEPARATE` (true on xbox2, false on win32)
lets code that handles "disposable" and "physical" as two blocks skip the second on PC.

Audit of the users (all 28 files that name `BASERESOURCE_PHYSICAL`, `Xbox2GetPhysical*`,
`IsBaseResourceTypePhysical` or loop over the classes):

| site | verdict on PC |
|---|---|
| rwarena_base (loader, sections, base resources, `arena.h` structs) | all loops bound by `BASERESOURCE_NUMBEROFBASERESOURCETYPES`; class index <-> type id is `0x10030 + index - 1`, so class 1 = 0x10030 as decided; `ResourceDescriptor` / `TargetResource` / Arena members size themselves from the constant (descriptor 32 bytes, target resource 4 pointers). No literal 5 or index 2. |
| `rwcore .../target/win32/native/rwresourceallocatortarget.cpp` | `IsBaseResourceTypePhysical(1)` is true: the class-1 block goes to the "physically contiguous" allocator (plain aligned memory on PC). OK |
| `xcore/xallocator.cpp` DoAllocate / DoFree | would have had duplicate `case` labels; on PC class 1 goes to the physical heap (GPU data), DISPOSABLE case is Xenon-only. Fixed |
| `assman/assetinfo.h` `AssetSize`, `sk8/code/assets/collectionrequest.cpp` byte count | added disposable + physical: double count on PC. Fixed with `BASERESOURCE_PHYSICAL_IS_SEPARATE` (same line count) |
| `assman/assetmanager.cpp` Refpack scatter list | would have decompressed into class 1 twice. Fixed the same way |
| `assman/assetmanager.cpp` uncompressed copy, `assetloader.cpp`, `processarenaasset.cpp`, `arenastatsman.cpp` | loop over the constant. OK |
| `receffects/stateshadow.h` | sets the physical (= class 1) descriptor to 0x64000. OK |
| renderengine `include/xbox2` + `target/xbox2` (13 files) | PC twins `include/pc` + `source/*/target/pc` use class 1 (the GPU-data resource) directly |

Open for the converter / arena lane: DECISIONS.md speaks of "4 descriptors and 5 target
resources" for PC (Xbox 5/6), while this tree's `rw::TargetResource` holds exactly
`BASERESOURCE_NUMBEROFBASERESOURCETYPES` pointers (5 on the Xbox build, 4 on PC). If the RW4
file has one more target-resource slot than descriptors, that slot is outside `TargetResource`
(arena header/dictionary level) and must be checked against `rwarena_base`'s `Arena` struct
before the first PC arena is loaded.

## 5. Sources excluded from the PC build

Source of truth: `cmake/excluded_sources.tsv` (rules) and `cmake/sources/excluded.tsv` (every
file). Lanes:

| lane | what | PC twin to write |
|---|---|---|
| dead | `lua/etc`, `lua.c`, `luac.c`, `print.c`, `xceedzip/source/contrib` | none |
| xenon | Xbox files that already have a PC twin (rwcore xbox2 host/target, ppmalloc xenon, rwstdc xenon memcpy) | done |
| graphics | (none left: renderengine_base `include/pc`, `source/core/target/pc`, `helpers/target/pc`, `imageopadapter/target/pc` are the PC twins, selected in the two bulk units; the `target/xbox2` files are lane `xenon`; `xbox2graphicsman.cpp` compiles on the D3D shim) | PC GraphicsMan variant (window / settings) later |
| audio | (none left: `plugins/pc/dac_pc.cpp` and `decoders/pc/deceaxma_pc.cpp` are selected in the bulk unit, `usermusicarbiter.cpp` compiles on the `<xmp.h>` shim; docs/audio_video_plan.md section 0) | done |
| video | vp6 `decode/xenon/criticalpath.c` (VMX macroblock path; lane xenon) | done: `decode/pc/criticalpath_pc.cpp` |
| network | dirtysdk `xenon` / `xbox` / `voip`, PlasmaSDK `xb360*` and `threadsxb360`, massive `*X360*`, trap2 `xenon`, `sk8/code/net/xbox2`, `sk8/code/fe/online/xbox2` | offline stubs first, real PC layers later |
| save | (none left: realmemcard_xenon and `XenonMemcardManager.cpp` compile as they are on the XContent layer of `port/platform/xcontent.cpp`; section 9) | done |
| platform | (none left: scaffold `pcmain.cpp`, `pcpad.cpp`, `profiling/impl/PC`, rwfilesystem `source/pc/rwpcdriver.cpp`, JuiceConsole `juiceexceptionpc.cpp` are selected in their units; section 9) | done |

Members excluded this way are guarded inside their units with
`#if defined(EA_PLATFORM_XENON)`. Include directories that still point at an Xbox platform
directory (marked in `sk8_include_dirs.cmake`):
`rwphysics_base/include/native/xbox2` (physics: the VMX solver compiles on the compat layer),
`realmemcard_xenon/include` (save: the package is platform code on PC too, over the XContent shim).

Shim headers still missing (the dashboard lists them as `'x.h' file not found`): owned by the
lane that owns the API. Graphics: done; `<d3d9*.h>`, `<xgraphics.h>`, `<d3dx9*.h>` in
`port/xdk_shim` all reach `port/renderengine_pc/include/re_pc_d3d9_compat.h` (Xbox values; the
Windows SDK desktop D3D9 headers are shadowed on purpose). Audio: `xaudio.h` / `xauddefs.h`
(placeholders with the types `plugins/dac.h` names),
`xmadecoder.h`, `xmp.h`, `xhv.h`. Network: `xonline.h`, `winsockx.h`. Platform: `pmcpb*.h`,
`tracerecording.h`, `xinputdefs.h`, `xobjbase.h`.

## 6. Follow-up work packages known before the landscape

* **VMX byte-view audit** (CPU lane; `port/compat/README.md`): 438 load/store and pointer-cast
  sites in 13 files need the `sk8_vmx_bytes` / `sk8_vmx_halves` helpers because they treat
  vector memory as bytes or 16-bit values: vp6, colourcube `fastblend.h`, imageoperate blend,
  rwaudiocore `deceaxma.cpp` and `quantize.c`, rwphysics `clusteredmesh.h`,
  `anim/animcmd/extractpacked.cpp`, animcommandsystem vector utilities. The compat headers are
  C++ only: `.c` files that use VMX intrinsics (rwaudiocore `quantize.c`) must be compiled as
  C++ (`set_source_files_properties(... LANGUAGE CXX)` in `cmake/libs/<lib>.cmake`).
* **xboxmath** (CPU lane): 22 files use it; the shim covers rwmath only.
* **Dangling includes from the `_nosource` relocation**: units that still include a removed
  `_nosource` helper header (one found and fixed in eathread's `bb_runtime.cpp`).
* **Runtime review of what only compiles**: ppmalloc `VirtualAlloc` core blocks, rwcore
  `eaosglobal.cpp`, xcore `cacheharddrive.cpp`, rwcore's physically contiguous allocator.

## 7. Dashboard (2026-11-18, win32-relwithdebinfo)

**1270 TUs: 482 pass, 788 fail.** 47 of 99 libraries fully green. Bottom of the stack all
green: EABase (header), EASTL 7/7, coreallocator (header), eaassert 1/1, eathread 1/1,
rwstdc 15/15, rwcore 1/1 (37-file bulk unit), endian (header), ppmalloc 12/12, xcore 16/16,
rwmath 2/2, sk8_platform 5/5. Also green: rwarena_base, rwfilesystem, rwbigfile, rwcodec,
rwxml, rwtimer, rwphysics_base 46/46 (VMX solver on the compat layer), rwmovie 76/76,
vp6 36/36, lua, xceedzip, job_manager, job_util, realmemcard_core, ICE, attribsys, Localizer,
Nicotine, spch, unit, ...

Ranked first errors (TUs blocked): renderengine `include/xbox2` headers (D3D types,
`d3d9gpu.h`) 670 (every game module through `pch.h`, plus materialman, receffects, scope,
tga, lionrec, sk8generated); XNet types (`XNKID`/`XNADDR`/`XNKEY`) 55 (PlasmaSDK, dirtysdk,
sk8network, trap2); Lion recreated-header gaps (`cVector`, `sParticleNucleus`) 35; massive
class/header mismatches 16; single TUs: Apt (`IAptMemoryLimitCallback`), animcommandsystem
(`_XMMATRIX`: xboxmath), assman (`rw::core::codec` include), colourcube (`std` before
`<cstddef>`), imageoperate (explicit specialization order), JuiceConsole (xbdm types).

## 8. Proposed split of the remaining compile work

1. **Graphics headers (critical path, 670 TUs)**: a `renderengine_base/include/win32` twin of
   `include/xbox2` (types only at first: `Device`, buffers, textures, program buffers, states
   over the RHI handles of `docs/design_render_pc.md`) + switch the include dir in
   `sk8_include_dirs.cmake`. Unblocks `pch.h`, i.e. all 22 `sk8_*` libraries; the next layer
   of game errors only becomes visible after it.
2. **Network types (55 TUs)**: `winsockx.h` XNet types and constants (`XNADDR`, `XNKID`,
   `XNKEY`, `XNetStartupParams`, `IPPROTO_VDP`) as declarations + `port/platform/xnet.cpp`
   stubs; dirtysdk `dirtysock/pc` made a real Winsock layer; PlasmaSDK, trap2, sk8network,
   massive (plus massive's header/class mismatches).
3. **Decomp repair in packages** (recreated headers that lost declarations; no platform
   work): Lion (35), Apt, assman, imageoperate_base, colourcube, JuiceConsole.
4. **CPU lane**: complete `xboxmath.h` (animcommandsystem, rwaudiocore DSP, scaffold Trig, the
   game's 9 users) and the VMX byte-view audit (section 6).
5. **After 1 lands, per game module groups** by dashboard error class: e.g. (a) render +
   presentation + livingworld, (b) ai + livingworld_ai + physics + anim + ropa, (c) audio
   (with the audio lane's shim: `xaudio.h`, `xmp.h`, ...), (d) fe + be + main + state + net,
   (e) the rest (util, camera, entity, ice, score, challenge, tests, ...).
6. **Platform lane**: done (section 9).


## 9. Platform layer (entry point, threads, input, files)

| piece | where | notes |
|---|---|---|
| entry | `scaffold/core/appman/pcmain.cpp` (`main`), `port/sk8pc/sk8pc_exe.cpp` (`WinMain` -> `main`) | `sk8pc::PlatformStartup` first: options, log, crash handler, paths, input, window; then the console's `systemInit` and `AppMan::Run` on a `PCExecutionMan` with the game's own arguments |
| command line | `port/platform/options.cpp` (`sk8pc/options.h`) | the port's options start with `--` and are removed: `--data <dir>` (d: root, default `<exe>\data`; a folder that is itself the data folder is accepted), `--cache`, `--log`, `--no-log`, `--dumps`, `--windowed` / `--fullscreen`, `--size WxH`, `--console`, `--no-activate`, the input options (`--input`, `--input-set k=v`, `--no-rumble`, `--config`, ...: `port/platform/README.md`), `--help`; everything else goes to the game |
| execution manager | `PCExecutionMan` in `pcmain.cpp` | the console's pacing loop unchanged on a high-resolution waitable timer (fixed 60 Hz, `timeBeginPeriod(1)`); hardware threads 5 / 2 / 5 are ideal-processor hints; `Update` pumps the window, `Wait` uses `MsgWaitForMultipleObjects` on the main thread; window close -> `AppMan::RequestExitGame` + 15 s exit watchdog |
| window | `port/platform/window.cpp` (`sk8pc/window.h`) | an `rhi::Window` (port/rhi) created before `AppMan::Run`, owned by the main thread; the renderer takes `GetGameWindow()->native()` for its swap chain and polls `GetGameWindowSize()` (atomic, with a resize generation) from the render thread; further listeners via `AddWindowListener`; Alt+Enter borderless full screen |
| log | `port/platform/log.cpp` | the executable's `OutputDebugStringA/W` imports are redirected to the sink (every print channel ends there): log file (unbuffered, time-stamped lines), debugger, `--console` stdout |
| crash handler | `port/platform/crash_win32.cpp` (`sk8pc/crash.h`) | unhandled exceptions, purecall, invalid parameter, `abort`: report with symbolised stack in the log + minidump in `--dumps`; JuiceConsole's own filter chains to it |
| timer | `rwtimer/source/stopwatch.cpp` | stopwatch = `QueryPerformanceFrequency`; CPU cycles = counter ticks x the whole coefficient closest to 3.192 GHz |
| input | `port/platform/input_system.cpp` + drivers `input_sdl.cpp` (SDL3: PlayStation / Switch / generic pads, hot-plug, rumble, LEDs), `input_xinput.cpp` (no keyboard + mouse pad: removed 2026-11-19), `input.cpp` (keystrokes, TEST autopress), `xinput.cpp`; `scaffold/core/input/pcpad.cpp` | drivers merged into the 4 user slots as rexglue's input system (sk83); settings in `%APPDATA%\Skate1PC\input.ini` + command line (`port/platform/README.md`); `cPCPadDevice` keeps the console's dead zone and button slots; `XInputGetKeystroke(KEYBOARD)` serves window key presses; `sk8pc_input_test` lists pads and prints live state |
| files | `rwfilesystem/source/pc/rwpcdriver.cpp`, `port/platform/paths.cpp` | D: / game: -> data root, CACHE: -> cache dir, NET: unmapped; NOBUFFERING dropped; every failed open logged; Xbox container names fall back to the PC names (logged); `FixFopenPath` maps d: for the CRT `fopen` users; case-insensitive resolution for POSIX hosts in `paths.cpp` |
| PC container names | `assmanex/platformfileext.h` | `.rw4 .csf .csm .css .cst .cmm` (the converter's names) in the 13 game files that build Xbox names and in `assman::XenonStream*Ext()` |
| X* shims | `port/platform/xsystem.cpp` | `XGetGameRegion` (NA, `SK8_REGION`), launch data in memory; language / user / XLaunchNewImage: network lane (`xonline.h`); `XGetVideoMode`: graphics lane |
| profiling | `scaffold/profiling/impl/PC` | performance-counter ticks + allocation channels, PMC channels 0; trace recording has no PC twin |
| link status | `tools/link_status.py` -> `docs/link_status.md` | links every compiled object into `sk8pc.exe`; undefined symbols by owner lane and why (TU fails / excluded / no definition in the tree) |
| file guard | `port/platform/fsguard_win32.cpp` (`sk8pc/fsguard.h`) | the executable's imports of the CRT / Win32 file entry points (fopen family, _open family, remove / rename / unlink, mkdir / rmdir, _access, CreateFileA/W/2, DeleteFile, MoveFile(Ex), CopyFile, Create/RemoveDirectory, FindFirstFile(Ex), Get/SetFileAttributes(Ex)) go through one check: inside the data root / cache / log file / dump dir passes (exe dir and Windows dir read-only); an Xbox device path (d: game: dvd: e: devkit: hdd: xe: cache: z:), a relative or root-relative path is mapped to the data root / cache and logged once ("needs a twin"); a file of a mounted save package (`rmcsave:\\...`) goes into the package in the saves dir (read + write allowed root); anything else (other drives, UNC, net: / remote: / unmounted content roots, `..` escapes, writes to read-only dirs) is refused with EACCES / ERROR_ACCESS_DENIED and logged. System DLLs keep their own imports |
| console-path twins | `FIXFOPEN_PATH()` (`scaffold/util/fixfilepath.h`), `sk8pc::MapFopenPath` | direct CRT / Win32 calls with console paths: `NetTest` (`d:\ots_stats.xml`), ICE `FileOpen` (`d:\` + name), `ShotDefinitionFileXbox2::OpenFile` (ShotEditor's `d:\data\script\`), xcore `XMemLog::SyncSave`; the 12 calls in 10 files that already build their path with `FixFopenPath`; the rwfilesystem users (sync logs, `d:\logs`, `CACHE:\`, FileLoader saves) go through the PC driver. Library code with caller-given or relative names (Lua io/os, VP6 encoder first-pass files, zlib gzio, ppmalloc allocation recorder, rwaudiocore AIFF writer, sk8rhi pipeline-key log) is left to the guard |
| saves | `port/platform/xcontent.cpp`, `xprofile.cpp`, `saves_paths.cpp` (`sk8pc/saves.h`; XDK names in `port/xdk_shim/xcontent.h`, included at the end of `xonline.h`; docs/saves.md) | the game's memory card layer (realmemcard_xenon, `XenonMemcardManager`, the memcard flow states) runs unchanged on a real XContent: one storage device (HDD, id 1) = `--saves <dir>` (default `Documents\My Games\Skate\Saves`, the Documents known folder; POSIX `$XDG_DATA_HOME/Skate/Saves`; `--no-saves`: no device, the game's "no device / continue without saving" flow). Plain PC files: `<saves>\<gamertag>\<package>.sav` (the game's save file, e.g. `ALIAS_<skater>.sav`), `<package>.info` (text: display name, type, creator XUID; the package exists while it does), `<package>.png` (thumbnail), `profile.ini`; the game's own `CreateFileA("rmcsave:\<file>")` / `FindFirstFileA` reach the `.sav` through the file guard (writes go to hidden `.staging\`, committed per file with `MoveFileEx` at `XContentClose`: a crash keeps the old save; searches report the console name). Saves of earlier builds (`%APPDATA%\Skate1PC\saves\<XUID>\...`) are imported once when the profile has no folder yet (old folder untouched). Device selector = no UI, picks device 1 (cancelled when it is too small); sizes capped below 4 GB; console error codes (missing package `ERROR_PATH_NOT_FOUND`, unreadable `.info` `ERROR_FILE_CORRUPT`, no device `ERROR_DEVICE_NOT_CONNECTED`, bad enumerator device `E_INVALIDARG`). Profile settings (`XUserRead/WriteProfileSettings`) in `profile.ini`, dashboard defaults otherwise. Test: `sk8pc_saves_test` drives `RealmcIface::XenonUtil` through first boot, create / write / enumerate / read / overwrite / delete, corrupt, full, removed and no device, import |
| smoke test | `sk8pc_platform_test` (`port/platform/test`) | options, path mapping, window, 60 Hz pacing, the file guard (`d:\` write lands in the data root and not on the host D:, refusals); `--crash` checks the report and the minidump |

Open: saves have no POSIX backend yet (xcontent.cpp is Win32); iostreams inside msvcp140.dll are not routed (the compiled game has no
fstream user); POSIX backends for the crash handler, file driver and file guard (input: SDL3 is portable, the mouse capture is Win32).

## Building a clean tree

`cmake --preset win32-release` (or another preset) on a fresh clone downloads the pinned dependencies and builds the PC
shaders into `port/shaders/out` at configure time (`cmake/sk8_deps.cmake`); README.md has the full instructions.
When you test against converted game data, keep the data folder of each test run separate, and remove a directory
junction with `cmd /c rmdir <junction>` (never a recursive delete through it, which deletes the target's contents).
