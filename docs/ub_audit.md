# Undefined-behaviour audit (2026-11-19)

Why: boot blockers 3, 7 and 12 (docs/boot_log.md) were UB that the Xbox compiler (cl 15.00.8153
for PowerPC) tolerated and clang miscompiled: a full-width shift, a branch on an indeterminate
byte, an unsequenced `a[n].x = n++`. This audit looks for the rest before they become gameplay bugs.

## How

- **Static**: build dir `out/build/ubcheck` (preset win32-relwithdebinfo) with
  `SK8_WARNING_FLAGS="-Wno-everything -Wunsequenced -Wshift-count-overflow -Wshift-count-negative
  -Wshift-op-parentheses -Wshift-negative-value -Wuninitialized -Wsometimes-uninitialized
  -Wconditional-uninitialized -Wuninitialized-const-reference -Wtautological-undefined-compare
  -Wundefined-bool-conversion -Wnull-dereference -Wnull-pointer-arithmetic -Wundefined-reinterpret-cast
  -Wcast-align -Wreturn-type -Wimplicit-fallthrough -Warray-bounds -Warray-bounds-pointer-arithmetic
  -Wfor-loop-analysis -Wdangling -Wreturn-stack-address -Winteger-overflow -Wdivision-by-zero -Wvarargs
  -Wdelete-non-abstract-non-virtual-dtor -Wdelete-incomplete -Wmismatched-new-delete -Wnonnull
  -Wbitwise-op-parentheses -Wfortify-source -Wsizeof-pointer-memaccess -Wdynamic-class-memaccess
  -Wnontrivial-memcall"`, all libraries + sk8pc. `python tools/ub_audit.py out/ubcheck_build.log
  [--flag=-Wx] [--list]` de-duplicates (file, line, flag). Note: many files use `#line` (original
  line numbers), so a reported line is the `#line`-adjusted one, not the physical one.
- **Runtime**: build dir `out/build/ubsan` with `SK8_EXTRA_FLAGS="-fsanitize=shift,signed-integer-overflow,
  integer-divide-by-zero,vla-bound,bool,enum,builtin,array-bounds,pointer-overflow,null,float-cast-overflow
  -fsanitize-minimal-runtime -fsanitize-recover=all -fno-sanitize-link-runtime -DSK8_UBSAN=1"` and
  `CMAKE_EXE_LINKER_FLAGS="-Xlinker /NODEFAULTLIB:clang_rt.ubsan_standalone.lib -Xlinker
  /NODEFAULTLIB:clang_rt.ubsan_standalone_cxx.lib"`. LLVM has no i386 UBSan runtime for Windows:
  port/platform/ubsan_win32.cpp (compiled only with SK8_UBSAN) is a recovering minimal runtime
  that logs each distinct (check, site) once as `[ubsan] <check> at sk8pc.exe+0x<rva>`. Symbolize
  with `llvm-symbolizer --obj=sk8pc.exe` at 0x400000 + rva - 1. Run: the boot lane's method
  (`--data out\boot_root_dbg` debug-FE auto start, `--offscreen`, own PID), ~2 min, into free skate.
- **Xbox compiler reference** (<XDK 9328> cl.exe /O2 /FAs): `(unsigned)f` and `(unsigned char)f`
  are `fctidz` + the low word/byte (wraps, 64-bit truncation); `(int)f` is `fctiwz` (saturates);
  `v >> s` is `sraw`, `1 << s` is `slw` (count = low 6 bits; 32..63 give 0, or the sign fill).

## Static results (distinct sites)

| Class | Sites | Triage |
|---|---|---|
| -Wunsequenced | 0 | (blocker 12 was the only one) - now an error |
| -Wshift-count-overflow / -negative / -negative-value | 0 | constant shifts only; variable ones: runtime + grep below - errors |
| -Wsometimes-uninitialized | 0 | error |
| -Wreturn-type | 1 | LayerMan.cpp DoQuadTreeLookup: endless loop left by returns (false positive); a dead `return` added - error |
| -Wnull-dereference | 3 | **real**: Lion LSA_ASSERT's `*(int *)NULL = 0` was deleted and the failure path became "unreachable" (clang assumed every check true). Now a volatile store - error |
| -Wtautological-undefined-compare | 2 | **real**: `this != NULL` (rwphysics clusteredmesh.h IsValid) and `&ref != NULL` (rwpworld.cpp ContainsAssembly) folded to true; PC passes the address through an empty asm so the test stays - error |
| -Wvarargs | 1 | **real UB**: realmemcard_core locale.cpp `va_arg(args, char)` -> `(char)va_arg(args, int)` - error |
| -Warray-bounds | 4 | Lion ParticleEmitterManager `mPadding[1]` (fixed: addresses mEmitters[0], same word); SFXObj_Contacts `mFeet[eFeet_Both]` x2 (binary bug kept, stays inside the object); languagecmdtranslator `params[5]` (binary bug kept: reads past a local array, garbage on both) |
| -Wconditional-uninitialized | 9 | all false positives (loops that run at least once, out-params always set: grindinvestigator x2, triggervolumemanager, Random, plat-time x2, vp6 encoder x3) |
| -Wuninitialized | 6 | massive MassiveAdObjectDynamic.h: base constructors get the object's own (unset) members instead of the parameters (shipped bug; ads offline) - not promoted |
| -Wfor-loop-analysis | 2 | attribinstance Merge, rwcprimitivepairquery NxM: endless loops kept from the binary (commented) |
| -Wdelete-incomplete | 8 | `delete (void *)`: no destructor, as on MSVC |
| -Wundefined-reinterpret-cast | 45 | type punning: covered by -fno-strict-aliasing |
| -Wnontrivial-memcall / -Wdynamic-class-memaccess | 39 / 7 | memset/memcpy over classes (vtable copied): same layout under clang's MS ABI, same result |
| -Wcast-align | 1030 | x86 scalar loads tolerate it; only vector aligned moves matter (blocker 5 class), not flagged by this warning - report only |
| -Wimplicit-fallthrough | 243 | report only (decomp follows the binary's switch layout) |
| -Wbitwise-/-Wshift-op-parentheses | 3 / 1 | precedence as written is the binary's |
| -Wfortify-source | 2 | massive vsnprintf size 1024 for 256 (binary bug kept, commented), sscanf |

## Runtime results (UBSan, debug-FE auto start into free skate, 98 distinct sites)

| Check | Sites | Triage / fix |
|---|---|---|
| float_cast_overflow | 12 | **real**: negative / large float -> unsigned. fctidz semantics restored through `(unsigned)(long long)f` in LayerMan::GenTileId (x2), Pathogen::MeshStore::GenTileId (x2), PathToRWAudioCore::CreateStreamTrack (the "negated size" idiom), LivingWorldPresentation replay wheel angles (x2), AIPath Node::SetInterpolated (uchar). SFXCTL_3DObjPos `(int)` distance: fctiwz vs cvttss2si differ only beyond 2^31 (not reached) |
| shift_out_of_bounds | 2 | **real**: Nicotine GetQ15FromHundredthsdB `x >> n` with n >= 32 for very quiet levels (x86 masked the count: level far above silence; console 0); SFXObj_Contacts ProximitySpeech `1 << (character - 1)` with character 0 (x86 0x80000000, console 0). Both now compute the slw/sraw result |
| load_invalid_value | 48 | bools holding bytes other than 0/1 (uninitialized members: SpeechInstance::mJustFinished, camera Rig, SFX, BackEndState_FreeSkate...) and enums out of range (Csis Result codes). clang assumes bool is 0/1 (it computed `b ? 7 : 3` as 3 + 4*b): **-fno-strict-bool** makes any non-zero byte true, as cl's `lbz; cmpwi 0`. Enums: clang uses no enum range without -fstrict-enums (off): no effect |
| out_of_bounds | 21 | trailing / table arrays indexed past their declared size (AEMS updatetable/randomshuffle, PATHI events, SpliceSample envelope, PostFX::Init, vpu VecFloatRefIndex lane index), mFeet[2] (kept). Accesses stay inside the allocation; not exploited by the optimizer as seen; left |
| pointer_overflow | 6 | pointer arithmetic with negative offsets through unsigned (IFilter::LocationParams::Advance, iSPCH_InitCsis, ContactGenerator); wraps to the intended address on 32-bit; left |
| type_mismatch (null) | 9 | member access / address-of through NULL (Apt GC pool init, lua close_state, GetGameInfo, ContactGenerator): address computations, the console behaves the same; left |
| signed-integer-overflow | 0 | none hit in this run; -fwrapv makes it the console's wrap anyway |

## -O3 / ThinLTO (2026-11-20)

An -O3 + ThinLTO build (cmake/sk8_optimize.cmake) faulted ~15 s into free skate in LionRECBuilder::DoWork:
`vmovaps 0x7ac(%esp,...)`, a 16-byte aligned load at 12 mod 16 (Windows reports the #GP as a read of
0xFFFFFFFF). Same-file inlining at -O3, not the cross-module step: RenderSprite_2 (via Render_2 and
EmitterRender) reads `pParticle->mRot` / `mSize` through `vpu::Vector3 &` (16-aligned type), while sParticle's
cVectors are `U128 { unsigned int v[4]; }` (4-aligned), and the new frame put EmitterRender's `lParticle[16]` at
4 mod 16. The console moves these vectors with lvx / stvx, so its frames had the arrays 16-aligned. Fix:
`struct alignas(16) sParticle` (record layout dump of all 87 Lion / lionrec TUs: no size or offset changes;
aligning U128 itself would move members of 19 records). Checked under LTO too: -fno-strict-aliasing, -fwrapv,
-fno-strict-bool, -fno-strict-return and -ffp-contract=off are per-TU front-end / IR properties that the bitcode
keeps (the LTO executable has no scalar vfmadd*ss, as the -O2 one; the packed FMAs are the VMX layer's fused
`__vmaddfp`). A debug-FE run stuck in the menu (not an LTO bug: the out-of-tree build dirs had no SDL3, so no
pad, and the auto-start waits for an active pad: set SK8_SDL3_DIR).

## Grep checks (variable shifts)

`x >> (32 - n)` / `(1 << n) - 1` patterns: RotateNTo32 (attribsys, eventsys) already PC-fixed;
rwaudiocore MPEG / EA layer 3 bit readers are guarded (GetBitsSafely(0), loops with n >= 1);
ICE / JuiceReplay only in asserts / debug replay; libjpeg Al < 16. MD5/SHA rotate macros take
constant counts 1..31.

## Build rules adopted (cmake/sk8_compile.cmake)

- Warnings off by `-Wno-everything` (not `-w`, which would also silence promotions); `SK8_UB_ERRORS`:
  `-Werror=` unsequenced, shift-count-overflow, shift-count-negative, shift-negative-value,
  return-type, sometimes-uninitialized, null-dereference, tautological-undefined-compare,
  undefined-bool-conversion, varargs, return-stack-address, dangling, integer-overflow,
  division-by-zero, mismatched-new-delete (all at 0 sites).
- Console semantics flags: `-fwrapv`, `-fno-strict-return`, `-fno-strict-bool` (and the existing
  `-fno-strict-aliasing`): docs/DECISIONS.md.
- Not adopted: `-ftrivial-auto-var-init=zero` (would have hidden blockers 7 / 13; needs a perf
  measurement first), `-fno-delete-null-pointer-checks` (the 2 real sites are fixed locally).

## Found in play: the challenge variables' number packing (2026-12-01)

`LuaBindUtil::SerializeTable` (challenge/lua/luabindutil.cpp) stores a number in one byte when it is a whole number
that fits a signed char: `smallNumber = (signed char)number; if (number == smallNumber) Packed = 1;` with `number` a
float. Outside -128..127 that conversion is undefined, and clang dropped the range from the test: in the build it was
`vroundss` + `vucomiss` ("a whole number"), then `vcvttss2si` and the low byte stored. The Xbox compiler's
conversion (`fctiwz`, the low byte) made the test fail for large numbers, as intended.

The challenge Lua heap is reset when its pool fills (`cLuaStateManager::ResetHeap`), after every activity's variables
are serialized; they are read back from those bytes. So after a reset every whole number outside -128..127 in a
challenge's variables came back as its low byte: graph timer ids (9645800 as -24), game ticks, scores. A graph then no
longer recognised its own turn or round timer when it ran out (its `TimerID ==` tests failed): offline the challenge
stalled at that turn or round, online the consoles' graphs went apart, one ending the turn or round and
the other not. Each console resets at its own moments, so it came after a while and at random.

Fix: the range is tested before the conversion (`(number >= -128.0f && number <= 127.0f) ? (signed char)number : 0`).
The build now compares with 127.0 and -128.0 (two `cmovb` to 0) before the round trip. A test of the original and the
fixed line built with the game's compile flags: the original stores 9645800, 103389 and 200 as one byte, the fixed
line none of them (and every whole number within -128..127 still as one). The reset is logged (`[challenge] Lua heap
reset`, luastatemanager.cpp). The UBSan run above (free skate) did not report it.
