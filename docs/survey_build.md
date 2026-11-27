# Skate 1 (sk8_na_zd) source survey for a native CMake build

Surveyed tree: `<the decomp source as delivered>`
(read-only). Date: 2026-11-17.

Layout: `sk8/code` = game, `packages/*` = EA/RenderWare packages (one or more
`<pkg>/<version>/` dirs each), `_nosource` = bulk-build translation units recreated
from the PDB + types without a source header, `_nosource/vcproj` = package bulk units
whose original project files are lost, `_types` = PDB-only types (`global.h` includes
the whole XDK).

Companion material in `docs/survey/`:

| file | what |
|---|---|
| `tu_survey.py` | classifies every .cpp/.c as direct / via-bulk / bulk-unit; writes `tu_classification.tsv` |
| `incdirs.py` | derives the include-directory set from every `#include` in the tree; writes `include_dirs.txt`, `system_includes.tsv` |
| `constructs.py` / `constructs.txt` | the compiler-construct census of section 4 (full per-file top lists) |
| `tu_classification.tsv` | 3046 rows: file, class, number of sources it #includes, who includes it |

All scripts take the source root as argv[1] (and an output dir as argv[2]) and have no
dependencies beyond Python 3.

---

## 1. Translation-unit organisation

### 1.1 Numbers

| set | .cpp | .c | .h/.hpp/.inl |
|---|---|---|---|
| `sk8/code` | 1214 | 0 | 1531 |
| `packages/*` (excl. xenonsdk) | 1443 | 145 | 2477 |
| `packages/xenonsdk` (XDK headers + libs, no source) | 0 | 0 | 168 (+16 .lib) |
| `_nosource` | 122 | 0 | 58 |
| `_types` | 0 | 0 | 33 |

Classification of the 3046 .cpp/.c files (`tu_classification.tsv`):

| class | count | meaning |
|---|---|---|
| `nosource-unit` | 122 | the recreated bulk units in `_nosource` (96) and `_nosource/vcproj` (26) |
| `via-nosource-bulk` | 1542 | sources `#include`d by a `_nosource` unit (not compiled on their own) |
| `via-inner-bulk` | 182 | sources `#include`d by another source inside `sk8`/`packages` (see 1.3) |
| `direct` | 1200 | sources no other file includes: they are translation units of their own *or* members of a bulk unit whose member list was not recovered (see 1.4) |

Include resolution: 0 unresolved `#include "...cpp"`; exactly one source is included
by more than one unit (`packages/sk8generated/dev/generated/attribsys/classes/scoring_trick.cpp`
is pulled in by `_nosource/be/be_lib.cpp`, `_nosource/script/script_lib.cpp` and
`sk8generated/.../codegen.cpp`; it is an 11-line recreated stub, so harmless).

### 1.2 How the original build was organised (from the unit headers)

The shipped binary was built almost entirely from **bulk-build units** ("unity"
files), two kinds:

* **Game libs** `<section>_lib.cpp` (`ai_lib.obj`, `be_lib.obj`, `fe_lib.obj`, ...):
  one unit per `sk8/code/<section>` directory, sometimes several per directory
  (`audio_lib` + `audioobjs_lib` + `audiostates_lib`; `presentation_lib` +
  `gamepresentation_lib` + `particlepresentation_lib` + `vd_lib`; `state_lib` +
  `state2_lib`; `livingworld_lib` + `livingworldentity/model/presentation/rain_lib`).
  Game modules compiled with `/Yu` against `sk8/code/pch.h` (`Pch.obj` -> `sk8_na_zd.pch`);
  the PCH was force-included: only 1 of 1214 game sources names `pch.h`.
* **Package bulk units** `BB_runtime*.cpp` (EA "chaosrwbuilder" `xenon-vc-dev-debug-opt`
  configuration) and `<pkg>_lib.cpp` for the EA packages.

The recreated units in `_nosource` come in two flavours:

* **48 units with an explicit `#include` list** (ordered as the binary shows; e.g.
  `_nosource/be/be_lib.cpp` 149 includes, `fe_lib.cpp` 136, `rwaudiocore/BB_runtime.rwaudiocore.cpp`
  378, `messages/messagedefs.cpp` 222, `Singletons_lib.cpp` 87, `flow_lib.cpp` 54,
  `Apt/Apt-xenon-BulkBuild.cpp` 54, `script_lib.cpp` 41, `state_lib.cpp` 37,
  `main_lib.cpp` 23, ...) plus **24 such units in `_nosource/vcproj`**
  (`BB_runtime.imageoperatebase.cpp` 114, `BB_runtime.JuiceConsole.cpp` 39,
  `BB_runtime.rwcore.cpp` 37, `scaffold_lib.cpp` 37, `pegasus_lib.cpp` 30, ...).
  These are real, compilable TUs.
* **50 units with no `#include` list at all** (48 in `_nosource`, 2 in `vcproj`: `ai_lib.cpp`, `audio_lib.cpp`,
  `camera_lib.cpp`, `net_lib.cpp`, `presentation_lib.cpp`, `ice_lib.cpp`, ...,
  the 14 `_nosource/lib/*.cpp.cpp` realmemcard units, `vcproj/netdriver_lib.cpp`,
  `vcproj/receffectresolver.cpp`, `vcproj/xcore_lib.cpp`). They hold only a
  comment list of the compiler-generated functions the PDB attributes to the unit
  (and, in `xcore_lib.cpp`, one data definition). Their member list was *not*
  recovered; the members are the `direct` files of the matching directory.
  `_nosource/globals.cpp` is a real one-off TU (two CRT/kernel globals).

Mapping of include-less game units to the `direct` sources they must have held:

| unit (no include list) | directory | direct .cpp |
|---|---|---|
| `ai_lib` | `sk8/code/ai` | 49 |
| `audio_lib`, `audioobjs_lib`, `audiostates_lib` | `sk8/code/audio` | 88 |
| `livingworldpresentation_lib`, `livingworldrain_lib` (+5 via `livingworldmodel/entity/_lib`) | `sk8/code/livingworld` | 56 |
| `livingworld_ai_lib` | `sk8/code/livingworld_ai` | 48 |
| `presentation_lib`, `gamepresentation_lib`, `particlepresentation_lib`, `vd_lib` | `sk8/code/presentation` | 47 |
| `ice_lib` | `sk8/code/ice` | 38 |
| `camera_lib` | `sk8/code/camera` | 27 |
| `net_lib` | `sk8/code/net` | 27 |
| `challenge_lib` (+12 via `activity_lib`) | `sk8/code/challenge` | 16 |
| `entity_lib` | `sk8/code/entity` | 16 |
| `assets_lib` | `sk8/code/assets` | 14 |
| `debug_lib` | `sk8/code/debug` | 9 |
| `tests_lib` | `sk8/code/tests` | 9 |
| `sim_lib` | `sk8/code/sim` | 7 |
| `input_lib` | `sk8/code/input` | 5 |
| `ui_lib` | `sk8/code/ui` | 4 |
| `unlockable_lib` | `sk8/code/unlockable` | 1 |

Directories with direct sources that also have a listed unit for *part* of the
directory: `render` (42 direct; `render_lib.cpp` lists only 2), `physics` (21 direct,
66 via `physics_lib`), `util` (49 direct; `utility_lib.cpp` lists 1), `score` (15
direct, 12 via `score_lib`; `score2_lib` has no list), `main` (1 direct), `job` (1).
Units whose matching directory lives in packages, not `sk8/code`: `collision`,
`procedural`, `query`, `spatialmaps`, `volume` (rwphysics_base collision sources,
45 direct), `events` (sk8generated), `attribsys/codegen` (sk8generated), `systems`,
`score2`, `skateboard`, `skeleton`, `simpres`, `states`, `trigger`, `output`,
`command`, `ghost`, `ropa`, `juice` (the `sk8/code` sources for these live under
other directories, e.g. `main/simpres`, `main/flow`, `score/score2`, `anim/skeleton`).

### 1.3 Inner bulk units (sources that include sources, outside `_nosource`)

| file | includes | note |
|---|---|---|
| `packages/sk8generated/dev/generated/attribsys/codegen.cpp` | 147 generated `classes/*.cpp` | real TU (`codegen.obj`); all 147 class sources are 11-line recreated stubs (header include only) |
| `packages/sk8generated/dev/generated/eventsys/Events/eventdefs.cpp` | 2 | real TU (`eventdefs.obj`) |
| `packages/eathread/1.10.00/source/eathread{,_mutex,_semaphore,_thread}.cpp` | 1 each (`pc/*_pc.cpp`) | EAThread's own layout; the four are themselves members of the eathread BB_runtime unit |
| `packages/lua/5.1.rc4/etc/all.c` | 30 `src/*.c` | Lua's convenience amalgamation, **not** part of the game build: compile `src/*.c` individually instead (minus `lua.c`, `luac.c`, `print.c`, which are the standalone interpreter/compiler) and ignore `etc/` |

### 1.4 Compiled vs. not compiled

* **Compiled through a recreated unit**: 1542 + (147 + 2) = ~1690 sources, via the
  72 listed `_nosource` units + `codegen.cpp` + `eventdefs.cpp`.
* **Compiled, member list lost**: the 1200 `direct` files minus the dead ones below
  (~1170). They are complete on their own: only 4 of 1214 game sources have no
  `#include` line (`be/beMemoryCard/dev/source/datakey/signkeyx360.cpp`,
  `livingworld/collision/lwpropcollision.cpp`, `render/rpostfx/visualfx_animator.cpp`,
  `score/score2/types/timedarclengthscorable.cpp`, all recreated empty stubs), so
  compiling them one-by-one is viable.
* **Dead / not part of the game** (keep out of the build):
  `packages/lua/5.1.rc4/etc/*.c` (3), `src/lua.c`, `src/luac.c`, `src/print.c`;
  `packages/xceedzip/5.0.0-12/source/contrib/**` (12 files: asm386, delphi2, iostream
  tests with their own `main()`, minizip, untgz); `packages/EASTL/1.05.01` has 7 source
  files and PlasmaSDK carries its own copy of EASTL (`PlasmaSDK/3.5.0.0/packages/eastl`,
  7 sources + headers) which must not be compiled twice (see include ambiguity, 1.6).
  `sk8/code/tests/*` (9) and `sk8/code/ai/skater/tests/*` (2) are in-game unit tests
  that *were* linked (tests_lib.obj), so keep them.
* **Empty stubs**: 195 of 2924 sources (147 of them the generated attribsys classes,
  20 in `sk8/code`) and 648 of 4008 headers (156 in `sk8/code`, 126 sk8generated, 92
  rwmath, 42 sk8extern) contain nothing but guards/comments ("Recreated (files1) ...
  no function of the binary comes from it"). They compile to nothing but are
  harmless; the empty *headers* are the real risk, because something that includes
  them expects declarations (e.g. `sk8/code/version/version.h`,
  `attribsys/reflection/parser.h` and `user/attribuserinclude.h` are listed in
  `pch.h` as "not in the tree").
* Headers only: `packages/EABase`, `coreallocator`, `endian`, `job_util/0.09.00`,
  `rwfilesystem/1.03.00`, `rwstdc/1.01.00`, `rwstdc/1.03.00-beta`, `sk8extern`
  (52 .h), `xenonsdk`.
* Shaders: `sk8/code/render/shaders/Source/xbox2` holds 100 `.psh`, 59 `.vsh`, 2
  `.hlsl`, 7 `.h` (Xenos HLSL with `asm {}` blocks); they are referenced by name from
  `receffects/effectman.cpp` / `render/materials/materialeffects.cpp` and are data,
  not C++ TUs.

### 1.5 Script-ready method to produce the compiled-source list

1. Run `docs/survey/tu_survey.py <root> <outdir>`: it walks `sk8`, `packages`,
   `_nosource`, `_types`, resolves every `#include "*.cpp|*.c"` (relative to the
   including file, then against the tree root, `sk8/code`, and every
   `packages/<pkg>/<ver>[/include|/source|/src|/dev]`), and emits
   `tu_classification.tsv`.
2. The TU list for CMake is
   `class == nosource-unit` (122, drop the 48 include-less ones *or* keep them, they
   compile to nothing) **+** `class == direct` (1200, minus the dead list in 1.4)
   **+** the two inner bulk roots `codegen.cpp`, `eventdefs.cpp` (already `direct`).
   Never add a `via-*` file directly or you get duplicate symbols.
3. `_nosource` units include their members by tree-relative path
   (`"sk8/code/main/sk8appman.cpp"`, `"packages/eathread/1.10.00/source/eathread.cpp"`)
   so the **tree root** must be an include directory; `vcproj/pegasus_lib.cpp` uses
   `"src/..."` (needs `packages/pegasus/0.0.22`), `vcproj/sk8network_lib.cpp` uses
   bare names (needs `packages/sk8network/dev/sk8network`), `vcproj/xcore_lib.cpp`
   needs `packages/xcore/dev`.
4. Run `docs/survey/incdirs.py <root> <outdir>` for the include directories
   (greedy set cover over all quoted includes). Result: 97 directories, of which
   ~85 matter; the first 45 by use count:

```
sk8/code                                     packages/sk8generated/dev
.  (tree root, for _nosource and _types)      packages/rwmath/1.04.00/include
packages/rwaudiocore/3.02.00/include         packages/scaffold/dev
packages/EASTL/1.05.01/include               packages/xcore/dev/include
packages/PlasmaSDK/3.5.0.0/include           packages/PlasmaSDK/3.5.0.0/source/include
packages/Lion/dev/include                    packages/imageoperate_base/5.01.00/include/cmn
packages/rwcore/1.01.00/include/cmn          packages/rwcore/1.01.00/include/xbox2
packages/rwphysics_base/5.01.00/include/cmn  packages/rwphysics_base/5.01.00/include/native/xbox2
packages/ICE/2.95.00                         packages/eventsys/1.02.03.01
packages/Apt/2.03.00/include/Apt             packages/Apt/2.03.00/source/Apt
packages/JuiceConsole/1.7.6a/include         packages/eathread/1.10.00/include
packages/attribsys/1.1.0.0                   packages/pegasus/0.0.22/include
packages/rwstdc/1.02.00/include              packages/renderengine_base/1.01.04/include/xbox2
packages/renderengine_base/1.01.04/include/cmn  packages/dirtysdk/5.4.1/core/include
packages/assman/dev/include                  packages/rwarena_base/1.00.01/include/cmn
packages/rwfilesystem/1.04.00-pr01-skate/include  packages/sk8network/dev/sk8network
packages/rwmovie/2.03.00-skate/include       packages/rwmovie/2.03.00-skate/include/3rdparty/jpeg
packages/coreallocator/1.02.04/include       packages/eaassert/1.00.02/include
packages/job_manager/2.00.04/include         packages/EABase/2.0.13/include/common
packages/realmemcard_core/1.00.03-pr02/include  packages/sk8extern/dev
packages/challenge/0.00.02                   packages/dataman/dev/include
packages/vp6/2.01.00/include/common          packages/receffects/dev/include
packages/lua/5.1.rc4/src                     packages/Localizer/1.2.0/include
```
   (full list with counts: `docs/survey/include_dirs.txt`; entries such as
   `scaffold/core/math`, `rwcore/include/cmn/rw/core`, `util/menu/menuitem` only exist
   because the script also matched `<math.h>`/`<string.h>` against tree files and
   should be dropped). 5466 includes resolve relative to the including file and need
   no directory. Only one quoted include is missing from the tree:
   `iceusereventlist.hxx` (ICE).

### 1.6 Include ambiguities to decide in CMake

94 include strings resolve from more than one root: every `EASTL/*.h`
(`packages/EASTL/1.05.01` vs `PlasmaSDK/3.5.0.0/packages/eastl`), `rw/core/filesys/*`
(rwfilesystem 1.03.00 vs 1.04.00-pr01-skate), `rw/core/stdc/*` (rwstdc 1.01.00 / 1.02.00 /
1.03.00-beta). Use the versions the bulk units compile (EASTL 1.05.01, rwfilesystem
1.04.00-pr01-skate, rwstdc 1.02.00); give PlasmaSDK its own include order if its
EASTL copy differs (it mostly duplicates 1.05.01; 7 sources, 49 headers vs 7/49).

---

## 2. Packages: source vs. prebuilt

### 2.1 Prebuilt / no source

Only **`packages/xenonsdk/2.0.5632.2-non-proxy`**: 168 XDK headers
(`installed/include/xbox`) and 16 `.lib` (`d3d9d, d3dx9d, libcMTd, libcpMTd, libpmcpbd,
oldnames, xapilib, xapilibd, xaudiod, xbdm, xboxkrnl, xgraphicsd, xhvd, xmpd, xnetd,
xonlined`). Everything the game links from these (D3D9/Xenos, XAudio, XHV, XNet/XOnline,
XAM/Xapi, XBDM, the CRT) has to be re-implemented or shimmed on PC.
`_nosource/globals.cpp` defines two globals of these libs (`RtlpHeapStopOn`,
`__env_initialized`).

Header-only packages: EABase 2.0.13 (5 headers, Xenon-only stub, see section 3),
coreallocator, endian, sk8extern (52 headers of game types), job_util/0.09.00,
rwfilesystem/1.03.00, rwstdc/1.01.00 and 1.03.00-beta.

### 2.2 Source packages (69 directories, 1443 .cpp + 145 .c, 1.12 M lines incl. headers)

Large ones (lines of .cpp/.c): PlasmaSDK 71k, rwaudiocore 69k, imageoperate_base 44k,
Apt 36k, rwmovie 31k, Lion 28k, dirtysdk 25k, rwphysics_base 24k, vp6 18k, massive 15k,
ppmalloc 15k, ICE 14k, lua 14k, JuiceConsole 13k, rwcore 13k, xceedzip 11k,
renderengine_base 10k, scaffold 10k. Full table in section 5.

### 2.3 Platform split inside the packages (what already looks PC-capable)

| package | PC-capable pieces present | Xenon-only pieces present |
|---|---|---|
| `dirtysdk/5.4.1` | `core/source/dirtysock/pc/dirtylibwin.c`, `dirtynetwin.c` (Winsock) | `dirtysock/xenon/{dirtyerrxenon,dirtylspxenon,netconnxenon}.c`, `dirtysock/xbox/dirtyaddrxbox.c`, `proto/xenon/protopingxenon.c`, `voip/xbox/*`, `voip/xenon/voipxenon.cpp` |
| `eathread/1.10.00` | `source/pc/eathread{,_mutex,_semaphore,_thread}_pc.cpp` (Win32 API; this *is* what the Xenon build compiled) | `include/eathread/powerpc/eathread_{atomic,sync}_powerpc.h` (`_Interlocked*`, `__lwsync`) |
| `renderengine_base/1.01.04` | `source/core/target/generic/` (rwggpuprofiler), `include/cmn` | `include/xbox2`, `source/core/target/xbox2{,/native}` (D3D9 Xenon device: rwgdevice.cpp 131 D3D hits), `helpers/target/xbox2`, `imageopadapter/target/xbox2` |
| `rwcore/1.01.00` | `include/cmn`, `source/core/memory/host/generic` | `include/xbox2`, `source/core/{debug,memory_drv,resource}/*/xbox2` |
| `rwmath/1.04.00` | `fpu/` scalar path exists (152 headers, 2 sources) | `vpu/detail/xbox2` + `fpu/detail/xbox2` VMX intrinsics (134 `__vector4` uses) |
| `rwphysics_base/5.01.00` | `include/cmn`, generic collision | 16 `source/physics/core/{solver,rigidbody}/host/xbox2/*.cpp` (VMX solver: 1254 vmx intrinsic hits), `include/native/xbox2` |
| `vp6/2.01.00`, `rwmovie` | `source/decode/cmn` (36 files), `vp6/common` | `source/decode/xenon/*.inl` (VMX IDCT/filter/reconstruct) |
| `ppmalloc/1.11.03`, `rwstdc/1.02.00`, `rwfilesystem/1.04.00-pr01-skate`, `trap2`, `scaffold` | `cmn`/`common` sources | one `xenon/` file each (rwfilesystem: `rwxenondriver.cpp`, `rwasync.cpp`) ; `scaffold/core/appman/xbox2main.cpp` = the program entry (`int main(int, char**)` at 0x83744928, runs `AppMan::Run` on an `XBox2ExecutionMan`) |
| `Lion/dev` | `source/ext-source/Common` | `include/ext-include/{common,maths}/xenon` |
| `realmemcard_xenon/5.00.02-pr02` | — (whole package is the Xbox save-game layer; `realmemcard_core` is generic) | 15 sources |
| `PlasmaSDK/3.5.0.0` | mostly portable sockets code | `gamemanager/xb360session.cpp`, `fesl/xboxtypes.h`, 26 files include `<xtl.h>` |
| `sk8/code` | — | `fe/online/xbox2`, `net/xbox2`, `render/shaders/Source/xbox2`, `render/xbox2graphicsman.cpp` |

Files that include an XDK header (`<xtl.h>`, `<xbox.h>`, `<d3d9*.h>`, `<xonline.h>`,
`<ppcintrinsics.h>`, `<vectorintrinsics.h>`, `<xboxmath.h>`, ...) directly: 132 in
`sk8/code`, 39 PlasmaSDK, 28 renderengine_base, 18 rwaudiocore, 18 dirtysdk, 15 scaffold,
14 rwmath, 13 animcommandsystem, 12 JuiceConsole, 9 eathread, 7 xcore/vp6/job_manager,
6 ppmalloc/massive, 5 rwcore, ... (378 files, 581 include lines in total;
`<xtl.h>` alone 222 times). `_types/global.h` (57.9k lines) is included by 86 files
(46 Lion, 17 Apt, 13 `sk8/code`, 6 `_nosource`, 5 sk8generated) and itself includes
27 XDK headers.

---

## 3. Preprocessor configuration

### 3.1 Platform / compiler detection (EABase 2.0.13, rewritten)

`packages/EABase/2.0.13/include/common/eabase/config/eaplatform.h` recognises **only**
Xenon: `EA_PLATFORM_XENON || _XENON || _XBOX2 || ((_XBOX || XBOX) && _M_PPC)`; anything
else is `#error`. It then defines `EA_PLATFORM_XENON 1`, `EA_PLATFORM_NAME "Xenon"`,
`EA_PROCESSOR_POWERPC(_64) 1`, `EA_SYSTEM_BIG_ENDIAN 1`, `EA_PLATFORM_CONSOLE 1`,
`EA_PLATFORM_MICROSOFT 1`, `EA_ASM_STYLE_INTEL 1`, `EA_PLATFORM_PTR_SIZE 4`,
`EA_PLATFORM_WORD_SIZE 8`, `EA_MISALIGNED_SUPPORT_LEVEL 1`, `EA_CACHE_LINE_SIZE 128`.
`eacompiler.h` accepts only `_MSC_VER` 1400..1499 (VC8/XDK) else `#error`.
`eacompilertraits.h` defines only `EA_WCHAR_SIZE`; `eabase.h` typedefs `int64_t` etc. via
`__int64`. **Replace the whole package with a real EABase** (the headers say a newer
copy exists in the references) or extend it with Windows/Linux/Android branches
(`EA_PLATFORM_WINDOWS`, `EA_SYSTEM_LITTLE_ENDIAN`, `EA_PLATFORM_PTR_SIZE 4/8`).
Usage of EA platform macros in the game/package code is tiny: `EA_ASSERT` 217,
`EA_DEBUG` 17, `EA_PLATFORM_WORD_SIZE` 4, `EA_PLATFORM_PTR_SIZE` 3,
`EA_PLATFORM_XENON` 3, `EA_SYSTEM_BIG_ENDIAN` 2, `EA_SYSTEM_LITTLE_ENDIAN` 2.

### 3.2 Macros the code tests (excluding xenonsdk and `_types`)

The rewrite baked the configuration in: almost no `#if` on platform or build flavour
remains in `sk8/code`/`packages`. Counts of `#if/#ifdef/#elif` tests:
`EASTL_ASSERT_ENABLED` 58, `EASTL_LIST_SIZE_CACHE` 18, `EASTL_NAME_ENABLED` 8,
`EASTL_DEBUG` 6, `EASTL_DEBUGPARAMS_LEVEL` 5, `EA_DEBUG` 7 (Apt only), `RWDEBUG` 5
(eacore_locale), `RWEXCEPTION` 5, `_M_PPC` 7, `_WIN32` 6, `WIN32` 15 (xceedzip/massive),
`MASSIVE_LIBRARY` 6, `__GNUC__` 7, `__BORLANDC__` 8, the libjpeg `*_SUPPORTED` knobs
(rwmovie 3rdparty), `_MSC_VER` 4035 (all `#pragma once` guards). `_XBOX`/`XBOX` is
tested only inside EABase/EASTL `algorithm.h` (3) and two package files.
`_DEBUG` and `NDEBUG` are not tested anywhere outside xenonsdk/`_types`.

Expected defines for a faithful build, from the unit headers and the stub EABase:
`_XBOX`, `XBOX` (XDK expects them), `_XBOX_VER=200`, `EA_PLATFORM_XENON`, `_DEBUG`
(all packages were "debug-opt": `/Ox /D_DEBUG`, no `/GF`, per
`vcproj/pegasus_lib.cpp` quoting `pkgflags.json`), `EA_DEBUG` (Apt and RenderWare
asserts are in the binary: "This is a debug build (EA_DEBUG): the assert and message
macros are always active"), `RWDEBUG`, EASTL defaults (`EASTL_DEBUG 1`,
`EASTL_ASSERT_ENABLED 1`, `EASTL_NAME_ENABLED 1`, `EASTL_DEBUGPARAMS_LEVEL 2` are the
`config.h` defaults, so nothing to pass). For PC: drop `_XBOX`/`XBOX`/`_M_PPC`,
define `EA_PLATFORM_WINDOWS`/`EA_PLATFORM_LINUX`/`EA_PLATFORM_ANDROID` through the
replacement EABase, and keep `_DEBUG`/`EA_DEBUG`/`RWDEBUG` on (the code has no
non-debug paths left).

### 3.3 What "zd" is

`sk8_na_zd` = North-America "zd" flavour = EA's **Debug-Opt** (optimised code with
asserts/debug features): `sk8/code/main/modules/debugfe.cpp:109`
`const char *kBuildType = "Debug-Opt";`, `juice/skatejuiceextension.cpp:169` appends
`" Opt-Debug"` to the QA build name, the package builds are
`xenon-vc-dev-debug-opt` / `sk8-xbox2-na-opt-debug`, and `main/sk8units.h` notes the
be/fe libraries were compiled unoptimised (`/Od`, 13 mentions) while the rest used
`/Ox`. Module name strings: `"sk8_na_zd.xex"` (juice). `sk8/code/version/version.h` is
an empty recreated stub; `main/sk8std.h` is empty; `main/sk8units.h` defines
`Sk8::kUpdateHz = 60`.

---

## 4. Compiler-specific constructs (counts exclude `packages/xenonsdk`; full per-file lists in `docs/survey/constructs.txt`)

| construct | hits | files | where |
|---|---|---|---|
| `__declspec(passinfo)` | 0 | 0 | — |
| `__vectorcall`, `__fastcall`, `__thiscall`, `__super`, `__if_exists`, `__unaligned`, `__ptr32/64`, `__emit`, `__assume`, `__w64`, `__uuidof` | 0 | 0 | — |
| `__cdecl` | 11 | 7 | `sk8/code` factory headers (6), `_nosource` (4) |
| `__stdcall` | 3 | 2 | `eathread_thread_pc.cpp`, `eaassert.h` (fine on Win32, needs a macro elsewhere) |
| `__restrict` | 286 | 52 | rwaudiocore 111, vp6 93 (`decode/xenon/*.inl`), animcommandsystem 46, `sk8/code` 19, xcore 10 — MSVC and clang both accept `__restrict` |
| `__forceinline` | 127 | 31 | scaffold `FastString.h` 34, vp6 31, rwaudiocore 30, rwphysics 13 — clang accepts it in MS mode; GCC needs a macro |
| `__inline` | 1 | 1 | rwcore `hosttype.h` |
| `__declspec(align(n))` | 115 | 29 | rwaudiocore 22, rwphysics `xenonconstants.h` 20, scaffold `Trig.cpp` 18, colourcube 14, `_types` 9, `sk8/code` 8, EASTL 7 |
| `__declspec(thread)` | 4 | 3 | xcore `xallocator.cpp`, `main/XMLProfiler.cpp`, scaffold `profileimpl.h` |
| `__declspec(selectany)` | 1 | 1 | `_nosource/render/render_lib.cpp` |
| `__declspec(dllexport/dllimport)` | 13 | 5 | `render/half/half.h` (4), xceedzip `zconf.h`, lua `luaconf.h` |
| `__attribute__` | 2 | 2 | lua, massive (guarded by `__GNUC__`) |
| `__asm` / `asm {}` | 7 | 3 | only in the Xenos shader headers `render/shaders/Source/xbox2/*.h` (not C++ TUs) — **no inline asm in C++** |
| `__try/__except` (SEH) | 4 | 2 | `eathread_thread_pc.cpp`, `JuiceThreadManager.cpp` |
| **`__vector4` (VMX128 vector type)** | **2716** | **84** | rwphysics_base 693, `sk8/code` 649 (`ropa/ConstraintsSets.cpp` 257, `anim/animcmd/extractpacked.cpp` 172), animcommandsystem 327 (`vectorutilities_xenon.h` 142), imageoperate_base 241, scaffold `Trig.cpp` 215, colourcube `fastblend.h` 199, rwmath 134, vp6 128 |
| **VMX intrinsics `__vmx128*`, `__vspltw`, `__vperm`, `__vmaddfp`, `__lvx`/`__stvx`, `__vrlimi`, `__vpkd3d`, ...** | **4056** | **59** | rwphysics_base 1254 (xbox2 solver), `sk8/code` 675, imageoperate_base 495 (`dxtcommon.cpp` 344), rwaudiocore 493 (`deceaxma.cpp` 257), scaffold 311, animcommandsystem 308, colourcube 278, vp6 152 |
| `__dcbt/__dcbz/__dcbz128/__dcbst/__dcbf` (cache hints) | 366 | 44 | animcommandsystem 100 (`userCmdsCmdBuff.cpp` 48), rwaudiocore 70, `sk8/code` 68 (`presentation/cac/morph.cpp` 18), rwphysics 56, vp6 32, rwmovie 23, scaffold 16 |
| `__lwsync/__sync/__isync/__eieio` | 43 | 12 | rwfilesystem `rwasync.cpp` 12, assman `assetloader.cpp` 8, eathread pc 6, `sk8/code` 8 |
| PPC scalar intrinsics (`__fsel`, `__fsqrt`, `__fres`, `__frsqrte`, `__fctiw`, `__cntlzw`, `__rlwinm`, `__mftb`, `__lwbrx`, ...) | 57 | 15 | rwmath `fpu/scalar.h` 11 + `scalar_operation_platform_inline.h` 9 + `trig.h` 7, EASTL `algorithm.h` 7 (and PlasmaSDK's copy 7), `sk8/code` 5 |
| `_Interlocked*` | 60 | 9 | eathread `eathread_atomic_powerpc.h` 27, job_util `atomic.cpp` 12, eathread pc 8, Apt 6, job_manager 5 |
| `_byteswap_*` / `__loadwordbytereverse` | 1 | 1 | GameTalk |
| `__int64` | 6484 | 953 | `sk8/code` 2012, sk8generated 1158, PlasmaSDK 800, `_types` 761, attribsys 403 — MSVC/clang-cl fine; GCC/clang-gnu need `#define __int64 long long` |
| `__alignof` | 42 | 14 | `presentation/visualdirector/vdwriter.cpp` 21, `util/ptrutil.h`, `util/synclog.h` |
| `__debugbreak` | 36 | 22 | asserts (xcore, eaassert, rwcore, scaffold) |
| `__COUNTER__/__FUNCTION__/__FUNCSIG__` | 180 | 37 | massive 103, path 42, JuiceConsole 12 |
| `#pragma once` | 3985 | 3985 | always wrapped in `#if defined _MSC_VER` |
| `#pragma warning` | 39 | 10 | rwcore `stltypes.h` 10, Apt `basic_string.h` 6 |
| `#pragma pack` | 446 | 4 | **all in `_types`** (`global.h` 432) |
| **`#pragma bitfield_order`** | **294** | **5** | **all in `_types`** (`global.h` 122, `XGRAPHICS.h` 86, `D3DXShader.h` 60, `XAUDIO.h` 14, `D3D.h` 12) |
| `#pragma optimize` | 6 | 3 | `StateOnlineUpload.cpp`, `optimizedcollision_shared.cpp`, ppmalloc |
| other `#pragma` | 31 | 7 | xceedzip `zconf.h` 23 (Borland), `_types/global.h` 2, job_manager 1 |
| "PDB bit position" fillers | 162 | 15 | `_types` 148 (`global.h` 62, `XGRAPHICS.h` 43, `D3DXShader.h` 30), rwaudiocore 8, rwmovie jpeg 4, `sk8/code` 1, eventsys 1 |
| unnamed bitfield fillers (`unsigned : N;`) | 1557 | 7 | `_types/global.h` 1538, `_types/D3D.h` 11, `sk8/code` 2 (`anim/animtree/channelblend.h`, `main/sk8appman.h`) |
| XDK API calls `X*()` (XMemAlloc, XGetVideoMode, XInput*, XContent*, XShowUI*, XNet*, XUser*, ...) | 428 | 94 | PlasmaSDK 94, `sk8/code` 74 (`net/xbox2/NetUtil.cpp` 19), dirtysdk 67 (`netconnxenon.c` 41), rwaudiocore 64 (`deceaxma.cpp` 33 = XMA decoder), animcommandsystem 47, realmemcard_xenon 23, xcore 21 |
| D3D9 types/calls (`IDirect3D*`, `D3DDevice*`, `D3D[A-Z]*`) | 2408 | 51 | `_types` 1844, renderengine_base 491 (`rwgdevice.cpp` 131, `rwgtexture.cpp` 68, `rwgstates.cpp` 41), `sk8/code` 53 (viewman, simpledraw, shadowmap_csm, rpostfx, meshDebug, gpuprofile, xbox2graphicsman) |
| Xenos GPU regs (`GPU_*`, `XG*`) | 415 | 56 | renderengine_base 167, `_types` 138, `sk8/code` 84 (`fe/missioncmdtrans/xgamescmdtranslator.cpp` 20 is a false positive on `XGames*`) |
| Kernel `Ke*/Ex*/Rtl*/Nt*/Xex*/Xam*` calls | 22 | 9 | JuiceConsole 16 (thread info, error manager), `sk8/code/juice` 3, eathread pc 2 |
| Win32/XTL types (`HANDLE`, `DWORD`, `LPVOID`, `HRESULT`, `CRITICAL_SECTION`, ...) | 1674 | 95 | `_types` 1376, dirtysdk 45, renderengine_base 40, `sk8/code` 36, eathread 33 |

Bit-field order: `_types/global.h` header says register unions list bitfields from the
most significant bit down (Xbox 360 compiler default) with unnamed fillers at the PDB
bit positions, and every such union is wrapped in `#pragma bitfield_order(push, lsb_to_msb)`
/ `(msb_to_lsb)` (294 pragmas, 1557 fillers, all in `_types`). MSVC x64/clang ignore an
unknown `#pragma bitfield_order` with a warning (`-Wunknown-pragmas`); the layout then
becomes LSB-first and the register structs are wrong — but those structs describe Xenos
GPU/XMA hardware and only matter to the native renderer/audio that will be replaced.
Endianness: no `_byteswap` idioms; big-endian assumptions are implicit in the data
loaders (RenderWare arenas, bigfiles) and in `rw/core/endian`.

---

## 5. Line counts (wc -l over .cpp/.c/.h/.hpp/.inl)

| area | all lines | source (.cpp/.c) lines |
|---|---|---|
| `sk8/code` | 710,535 | 497,652 |
| `_nosource` | 11,305 | 8,655 |
| `_types` | 79,091 | 0 |
| `packages/xenonsdk` | 171,212 | 0 |
| PlasmaSDK 3.5.0.0 | 127,842 | 71,304 |
| sk8generated | 94,787 | 13,779 |
| rwaudiocore 3.02.00 | 86,812 | 69,382 |
| Apt 2.03.00 | 55,019 | 35,919 |
| imageoperate_base 5.01.00 | 53,332 | 43,625 |
| rwmovie 2.03.00-skate | 38,542 | 31,236 |
| rwphysics_base 5.01.00 | 38,288 | 24,223 |
| Lion | 37,955 | 28,010 |
| dirtysdk 5.4.1 | 27,432 | 25,131 |
| vp6 2.01.00 | 26,013 | 17,840 |
| EASTL 1.05.01 | 24,863 | 920 |
| rwmath 1.04.00 | 24,509 | 297 |
| rwcore 1.01.00 | 23,699 | 13,354 |
| massive 3.3.0.17 | 21,695 | 15,412 |
| ICE 2.95.00 | 21,261 | 14,171 |
| renderengine_base 1.01.04 | 19,127 | 10,356 |
| ppmalloc 1.11.03 | 18,927 | 14,704 |
| scaffold | 17,109 | 10,472 |
| JuiceConsole 1.7.6a | 17,089 | 13,469 |
| lua 5.1.rc4 | 17,042 | 13,937 |
| xceedzip 5.0.0-12 | 13,912 | 10,785 |
| pegasus 0.0.22 | 11,331 | 6,816 |
| path 5.03.00-sk8 | 10,913 | 8,783 |
| rwarena_base 1.00.01 | 10,076 | 6,854 |
| xcore | 9,711 | 5,667 |
| eventsys 1.02.03.01 | 9,426 | 6,772 |
| animcommandsystem 0.00.01 | 9,150 | 4,968 |
| realmemcard_xenon 5.00.02-pr02 | 7,948 | 4,537 |
| rwfilesystem (both) | 7,909 | 5,866 |
| Nicotine 1.01.00 | 7,867 | 6,228 |
| attribsys 1.1.0.0 | 7,859 | 4,337 |
| rwstdc (three) | 7,197 | 6,790 |
| spch 3.21.00 | 5,946 | 5,172 |
| eathread 1.10.00 | 5,847 | 3,382 |
| dataman | 5,351 | 3,498 |
| sk8network | 5,151 | 1,919 |
| challenge 0.00.02 | 4,989 | 3,884 |
| job_manager 2.00.04 | 4,083 | 2,122 |
| lionrec | 3,703 | 3,042 |
| receffects | 3,646 | 1,754 |
| trap2 | 3,279 | 2,585 |
| realmemcard_core | 3,151 | 1,591 |
| Localizer 1.2.0 | 2,975 | 2,379 |
| csiscore 2.11.00 | 2,745 | 2,142 |
| assman | 2,065 | 1,201 |
| rwcodec | 2,022 | 1,435 |
| GameTalk 1.8.0 | 2,009 | 1,488 |
| rwbigfile 1.01.01 | 1,994 | 1,707 |
| netdriver | 1,594 | 1,400 |
| unit 1.04.00 | 1,556 | 934 |
| scope | 1,478 | 610 |
| job_util (both) | 1,338 | 880 |
| rwxml 1.01.00 | 1,302 | 985 |
| sk8extern | 1,159 | 0 |
| materialman | 1,144 | 463 |
| colourcube | 948 | 299 |
| GrainPlayer | 707 | 478 |
| rwtimer | 666 | 451 |
| receffectmaterialresolver | 477 | 305 |
| tga | 457 | 405 |
| eacore_locale | 418 | 356 |
| endian | 321 | 0 |
| EABase | 257 | 0 |
| assmanex | 171 | 38 |
| eaassert | 136 | 45 |
| coreallocator | 84 | 0 |
| **packages total (excl. xenonsdk)** | **~1,120,000** | **~630,000** |
| **whole tree (excl. xenonsdk)** | **~1,920,000** | **~1,136,000** |

`sk8/code` by section (all lines): be 78k, fe 69k, audio 67k, main 64k, physics 57k,
render 49k, livingworld 35k, ai 28k, presentation 26k, livingworld_ai 22k, challenge
21k, camera 20k, net 19k, state 17k, util 15k, anim 14k, juice 14k, script 13k, ice 11k,
score 10k, assets 10k, scene 9k, entity 8k, recipes 7k, debug 5k, sim 4k, ropa 4k,
input 3k, trigger 3k, interfaces 2k, command/ui/tests/ghost ~1.5k each, singletons/job
<1k, unlockable 376, event 294, reflect 120, version 17.

### Xbox address comments

Format confirmed: a line comment of the form `// 0x8XXXXXXX` (8 hex digits, code at
0x82..0x83, data at 0x84) directly above each function definition, e.g.
`// 0x83744928` above `int main(...)`; 61,536 such lines in 4,610 files. The same
addresses also appear inline in prose comments (`(0x8203B9C8)`, `.data 0x84623C20`,
`// 0x827EE6A8: Foo::~Foo (compiler-generated)` lists in the `_nosource` units;
66,020 occurrences in total). They are comments only; the few `0x8...` literals that are
code are genuine 64-bit hashes (`0x8e7b8d05e04c7bdfull`) or 32-bit masks
(`0x80000000`), not addresses.

---

## 6. Recommended translation-unit strategy for CMake

1. **Keep the recorded bulk units as the TUs they were.** The 72 `_nosource` units
   with include lists (and `codegen.cpp`, `eventdefs.cpp`) are compilable, their
   include *order* was recovered from the binary and several members rely on it
   (notes such as "this file is included there because its literal sits between ...").
   Add them to CMake as sources; add the tree root and `sk8/code` to the include path.
   Give each a per-source `COMPILE_OPTIONS`/PCH as needed. Do **not** also add their
   members (use `tu_classification.tsv` class `via-*` as the exclusion list).
2. **Compile the ~1170 `direct` files one per TU**, grouped into static libraries by
   directory (`sk8_ai`, `sk8_audio`, `rwphysics_base`, `Lion`, ...). They are
   self-contained (only 4 game sources lack includes, all stubs), so there is no need
   to guess the lost unit membership; unity-building them later is an optimisation
   that CMake's `UNITY_BUILD` can do per target once they compile. Collision risk if
   you unity-build: 397 game sources define file-scope `static`s, 49 use anonymous
   namespaces, 177 have file-scope `#define`s, 29 `using namespace`.
3. **Exclude the dead set**: `lua/etc/*`, `lua/src/{lua,luac,print}.c`,
   `xceedzip/source/contrib/**`, `PlasmaSDK/packages/eastl/source/*` (duplicate EASTL;
   decide on one copy), `packages/xenonsdk` entirely.
4. **Precompiled header**: `sk8/code/pch.h` is the recreated 769-header PCH (it
   includes `<xtl.h>`, `<pmcpbsetup.h>`, `<tracerecording.h>`, `<xmadecoder.h>` first).
   Make a PC `pch.h` that force-includes a shim `xtl.h` and use
   `target_precompile_headers` with a force-include (`/FI`, `-include`) for the
   `sk8/code` targets, since the sources do not include it themselves.
5. **Shim layer before anything compiles**: a replacement EABase (PC platform
   detection, `__int64`/`__forceinline`/`__restrict`/`__declspec(align)` macros for
   non-MSVC), a PC `xtl.h`/XDK subset (378 files include XDK headers directly; the
   Win32 types and `_Interlocked*`/`CRITICAL_SECTION` parts come free on Windows), a
   `ppcintrinsics.h`/`vectorintrinsics.h` emulation (`__vector4` + ~4k VMX intrinsic
   uses in 59 files, `__dcbt` family 366 uses as no-ops, `__lwsync` 43 as fences,
   `__fsel`/`__frsqrte`/`__cntlzw` 57 scalar), and `#pragma bitfield_order` silenced
   (only matters for `_types` hardware unions). The heavy VMX users are isolated:
   rwphysics `host/xbox2` solver (16 files), rwmath `vpu` (headers), animcommandsystem,
   imageoperate dxtcompress, rwaudiocore XMA decoder, scaffold `Trig.cpp`, colourcube,
   vp6 `decode/xenon`, `ropa/ConstraintsSets.cpp`, `anim/animcmd/extractpacked.cpp`,
   `presentation/cac/morph.cpp`; rwmath already has the `fpu` scalar path to switch to.
6. **Platform directories to swap**: replace `*/xbox2`, `*/xenon`, `*/xbox` sources
   (renderengine_base D3D9-Xenon device, rwcore xbox2, rwfilesystem `rwxenondriver`,
   dirtysdk xenon/xbox, realmemcard_xenon, PlasmaSDK `xb360session`, `sk8/code/net/xbox2`,
   `fe/online/xbox2`, `render/xbox2graphicsman.cpp`, `scaffold/core/appman/xbox2main.cpp`)
   with PC counterparts; dirtysdk `dirtysock/pc` and eathread `source/pc` are the
   existing PC paths. `main()` is `scaffold/core/appman/xbox2main.cpp`.
7. **32- vs 64-bit**: `EA_PLATFORM_PTR_SIZE 4` is baked into the stub EABase; the
   `_types` structs are PDB-exact Xenon layouts (32-bit pointers, 128-byte cache
   lines), and 6484 `__int64` uses assume MSVC spelling. A 32-bit (x86) first build
   matches the original layouts (pointer size, `long` = 32 bit) and avoids pointer
   truncation in serialized RenderWare arenas; 64-bit needs an audit of
   `rw/core/base/rwptr/ptrcross32to64.h` users and every `_types` struct that is
   read from data.
