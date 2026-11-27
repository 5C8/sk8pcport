# Skate 1 (sk8_na_zd) source survey: CPU-side portability (x86/x64, later ARM64)

Source root surveyed: `<the decomp source as delivered>`
(7,145 C/C++ files, ~1.78 M lines; `packages/xenonsdk` excluded from every count).
Date: 2026-11-17. All counts are regex greps over `*.h *.cpp *.inl *.c *.hpp`; they are
occurrence counts, not call sites (a macro definition and each use both count).

Important property of this tree: it is a **rewrite flattened to the Xbox 360 configuration**.
Apart from include guards, the only `#if` left in the libraries is `#if defined _MSC_VER` /
`#pragma once`. Every `RW_PLATFORM_*`, `EA_PLATFORM_*`, `_XBOX` switch has already been
resolved to the xbox2 branch, and the non-xbox2 twins of platform headers survive only as
empty 17-19 line guard-only stubs. Consequences:

* there is no build-time switch left to flip; porting means re-introducing one (or a shim
  header) wherever a stub sits;
* the per-package numbers below are the *actual* 360-specific surface, not an upper bound.

---

## 1. VMX128 / PowerPC intrinsics

### 1.1 Per intrinsic family (occurrences, files)

| occurrences | files | intrinsic family |
|---:|---:|---|
| 2716 | 84 | `__vector4` (type) |
| 1400 | 33 | `__vmulfp` / `__vmaddfp` / `__vmaddcfp` / `__vnmsubfp` / `__vmsub*` |
| 603 | 38 | `__vspltw` / `__vsplt*` |
| 435 | 23 | XNA Math `XMVECTOR` / `XMMATRIX` / `XMVector*` / `XMMatrix*` (`<xboxmath.h>`) |
| 368 | 22 | `__vperm*` |
| 340 | 40 | `__dcbt` / `__dcbt128` / `__dcbtst` (prefetch) |
| 320 | 19 | `__lvx` / `__stvx` / `__lvlx` / `__lvrx` / `__stvlx` / `__stvrx` / `__lvewx` / `__lvsl` |
| 286 | 52 | `__restrict` |
| 235 | 24 | `__vaddfp` / `__vadd*` |
| 227 | 22 | `__vsel` |
| 223 | 18 | `__vcfsx` / `__vcfux` / `__vctsxs` / `__vctuxs` / `__vcfpsxws` ... (int<->float) |
| 181 | 13 | `__vpk*` / `__vupk*` (pack/unpack) |
| 173 | 23 | `__vand` / `__vor` / `__vxor` / `__vnor` / `__vandc` |
| 139 | 16 | `__vmrghw` / `__vmrglw` / `__vmrg*` |
| 138 | 29 | `__vzero` / `__vspltisw` / `__vspltisb` / `__vspltish` |
| 127 | 31 | `__forceinline` (harmless on MSVC, needs a define on clang/gcc) |
| 125 | 18 | `__vsubfp` / `__vsub*` |
| 122 | 20 | `__vcmp*` (`__vcmpgtfp`, `__vcmpeqfp`, `__vcmpbfp` ...) |
| 115 | 29 | `__declspec(align(N))` any N |
| 76 | 20 | `__declspec(align(16))` |
| 63 | 10 | `InterlockedXxx` (Win32 API spelling, no leading underscore) |
| 57 | 10 | `__vslw` / `__vsrw` / `__vsl` / `__vsr` / `__vsraw` ... (shifts) |
| 43 | 12 | `__lwsync` |
| 42 | 11 | `__fsel` / `__fsels` |
| 41 | 8 | `__vsldoi` |
| 32 | 7 | `__vmaxfp` / `__vminfp` / `__vmax*` / `__vmin*` |
| 26 | 12 | `__dcbz` / `__dcbz128` / `__dcbf` / `__dcbst` |
| 26 | 10 | `__declspec(align(128))` |
| 12 | 8 | `__vrefp` / `__vrsqrtefp` / `__vexptefp` / `__vlogefp` (estimates) |
| 10 | 4 | `__fabs` / `__fmadd` / `__fmsub` / `__fnmsub` / `__fsqrt` scalar FPU |
| 9 | 2 | `__vpermwi` / `__vrlw` (VMX128-only forms) |
| 7 | 2 | `__vupkd3d` / `__vpkd3d` (VMX128 D3D pack/unpack) |
| 5 | 3 | `__vrfin` / `__vrfiz` / `__vrfi*` (round) |
| 5 | 4 | `__mftb` / `__mftb32` |
| 4 | 3 | `__vmsum3fp` / `__vmsum4fp` / `__vmsum*` |
| 2 | 1 | `__fctiw` / `__fctiwz` |
| 2 | 1 | `__fcfid` |
| 1 | 1 | `__vrlimi` |
| 11 | 5 | `asm` (all in HLSL shader source `sk8/code/render/shaders/Source/xbox2/*.h` and zlib comments, none in C++) |

**Zero occurrences** (verified by a second independent grep): `__sync`, `__isync`, `__eieio`,
`_Interlocked*` (underscore MSVC intrinsics), `__builtin*`, `__cntlzw`/`__cntlzd`,
`__rlwinm`/`__rlwimi`, `__lwbrx`/`__stwbrx`/`__lhbrx`/`__sthbrx`/`__ldbrx` (no byte-reverse
loads anywhere: endianness is handled with shifts/masks or not at all), `__mulhw*`,
`__mfspr`/`__mtspr`, `__trap`/`__twi`, `__db16cyc`, `__emit`, `__declspec(passinreg)`,
`_ReadWriteBarrier`/`MemoryBarrier`, `__rdtsc` (the 17 hits are `QueryPerformanceCounter`).

### 1.2 Per package (total intrinsic occurrences, all families above incl. `__vector4`/`__restrict`)

| total | package | notes |
|---:|---|---|
| 2096 | packages/rwphysics_base | 693 `__vector4`, 398 vmul/vmadd, 246 vsplt, 201 vperm, 87 vsel, 59 lvx/stvx; 38 k LOC package |
| 1197 | packages/rwaudiocore | 332 XNA `XM*` (XMA hardware decoder API, see below), 169 lvx/stvx, 116 vmadd, 111 `__restrict`, 109 `__vector4`, 20 align(128); 87 k LOC |
| 826 | packages/animcommandsystem | 327 `__vector4`, 99 dcbt, 80 vsplt, 60 vmadd, 59 vmrg, 7 `__vupkd3d`; 9 k LOC |
| 763 | packages/imageoperate_base | 241 `__vector4`, 135 vmadd, 98 vsplt, 63 vcfsx/vcts; all in DXT compress + blend; 53 k LOC |
| 676 | sk8/code/ropa | 290 `__vector4`, 120 vmadd, 52 vsplt, 51 vsel; cloth solver; 3.5 k LOC |
| 650 | packages/scaffold | 215 `__vector4`, 204 vmadd: almost all in `core/math/Trig.cpp` (608 hits, vectorised sin/cos/atan tables) |
| 595 | packages/vp6 | 128 `__vector4`, 97 vpk/vupk, 93 `__restrict`, 65 vadd: VP6 video decoder `decode/xenon/*.inl` |
| 505 | packages/colourcube | 240 vmadd, 199 `__vector4`: `fastblend.h` colour grading |
| 496 | sk8/code/anim | 219 `__vector4`, 87 vmadd: `animcmd/extractpacked.cpp`, `shared/quatcompress.h` |
| 293 | sk8/code/render | 130 `__vector4`: skinning headers, `frustum.cpp`, `cac/morph.cpp` |
| 276 | packages/rwmath | 134 `__vector4`, 24 `XM*`, 17 `__fsel`, 16 vmrg, 15 vcmp, 10 vperm (thin: the operations live in 211 `RW_MATH_VPU_*` macros, see section 2) |
| 50 | sk8/code/net | 41 `XM*` in `NetMassive.cpp` |
| 45 | packages/eathread | 36 `InterlockedXxx`, 8 `__lwsync` (`powerpc/eathread_atomic_powerpc.h`) |
| 45 | packages/renderengine_base | `xbox2/renderengine/drvvertexiterator.h` vertex packing |
| 45 | _types | `__declspec(align)`, `D3DVECTOR4` aliases in `global.h` |
| 28 | packages/rwmovie | dcbt/dcbz in `videodecoder_vp6.cpp` |
| 20 | sk8/code/physics | 11 dcbt, 2 align(128) (`physdata.h`), 2 vsplt |
| 20 | packages/xcore | `__restrict`, `__mftb` |
| 19 | sk8/code/livingworld | `util/geotests.cpp` |
| 18 | sk8/code/presentation | dcbt only |
| 17 | packages/rwfilesystem | 16 `__lwsync` (`rwasync.cpp`) |
| 14 / 10 | packages/job_util / job_manager | `Interlocked*` |
| 2 | **packages/Lion** | two `__fsel` in `maths/c/qtrig_c.inl`. Lion is *not* intrinsic-heavy. |

Everything else (Apt, EASTL, lua, dirtysdk, PlasmaSDK, ...) is <= 17 and consists of
`__declspec(align)`, `__fsel` in EASTL/PlasmaSDK `fixed_pool.h`, or `__debugbreak`.

### 1.3 Worst files (hits / LOC)

| hits | LOC | file |
|---:|---:|---|
| 608 | 722 | packages/scaffold/dev/scaffold/core/math/Trig.cpp |
| 558 | 1287 | sk8/code/ropa/ConstraintsSets.cpp |
| 473 | 2351 | packages/imageoperate_base/5.01.00/source/filter/modules/dxtcompress/dxtcommon.cpp |
| 429 | 451 | packages/colourcube/dev/source/fastblend.h |
| 429 | 1044 | sk8/code/anim/animcmd/extractpacked.cpp |
| 393 | 1065 | packages/rwaudiocore/3.02.00/source/decoders/deceaxma.cpp (XMA hardware decoder: `XMAEnableContext`, `XMADisableContext`, `XMAIsInputBuffer0Valid` ... the 332 "XM" hits are XMA API, **not** XNA math) |
| 377 | 370 | packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwphorus.cpp |
| 356 | 380 | packages/animcommandsystem/0.00.01/include/animcmd/vectorutilities_xenon.h |
| 276 | 367 | packages/rwphysics_base/.../solver/host/xbox2/rwpjointjacobian.cpp |
| 269 | 1285 | packages/imageoperate_base/5.01.00/source/filter/modules/blend/blend.cpp |
| 253 | 152 | packages/rwphysics_base/.../solver/host/xbox2/rwpcontactjacobian.cpp |
| 250 | 177 | packages/rwphysics_base/.../solver/host/xbox2/rwpcontactbatchcompiler.cpp |
| 240 | 831 | packages/vp6/2.01.00/source/decode/xenon/xenonidct.inl |
| 224 | 349 | packages/animcommandsystem/0.00.01/source/animlib/xbox360/vmxposeops.h |
| 193 | 804 | packages/rwphysics_base/5.01.00/include/cmn/rw/collision/clusteredmesh.h |
| 185 | 327 | packages/rwaudiocore/3.02.00/source/cmn/fastfirengineprocess.cpp |
| 161 | 2072 | packages/vp6/2.01.00/source/decode/xenon/xenonreconstruct.inl |
| 144 | 188 | packages/rwphysics_base/.../solver/host/xbox2/rwpanubis.cpp |
| 120 | 145 | packages/rwphysics_base/.../solver/host/xbox2/rwpisis.cpp |
| 119 | 141 | packages/rwphysics_base/.../solver/host/xbox2/rwposiris.cpp |
| 111 | 1571 | sk8/code/ropa/Effect.cpp |
| 107 | 796 | packages/vp6/2.01.00/source/decode/xenon/xenonfilter.inl |
| 106 | 200 | packages/rwaudiocore/3.02.00/source/cmn/mixwithgainramp.cpp |
| 105 | 288 | packages/rwphysics_base/5.01.00/include/native/xbox2/rw/physics/contactmethods.h |
| 103 | 321 | sk8/code/render/skinning/vectorskinning_sk8vertexformats.h |
| 92 | 986 | packages/rwaudiocore/3.02.00/source/plugins/timestretchprocess.cpp |
| 86 | 205 | sk8/code/render/skinning/vectorskinning.h |
| 79 | 746 | packages/rwphysics_base/5.01.00/include/native/xbox2/rw/physics/rigidbodymethods.h |
| 75 | 1380 | packages/rwmath/1.04.00/include/rw/math/vpu/detail/xbox2/vector_intrinsic_operation_macros.h |

63 files have >= 10 intrinsic hits; together they are **37,340 lines** (of 1.78 M). That is the
entire hand-vectorised surface.

### 1.4 XDK headers pulled in by non-xenonsdk code

`<xtl.h>` 222 files, `<xboxmath.h>` 64, `<d3d9.h>` 38, `<winsockx.h>` 37, `<d3d9types.h>` 30,
`<ppcintrinsics.h>` 22, `<xbox.h>` 21, `<winnt.h>` 21, `<xonline.h>` 17, `<d3d9gpu.h>` 14,
`<vectorintrinsics.h>` 10, `<xgraphics.h>` 9, `<xbdm.h>` 9, `<xaudio.h>` 3, `<xmadecoder.h>` 2,
`<xhv.h>` 2, `<xui*.h>` 3, `<pmcpb.h>` 2.

`_types/global.h` (57,909 lines of PDB-recovered global types) is included by 86 files and itself
includes practically the whole XDK (`xtl.h`, `xaudio.h`, `xui.h`, `d3d9*.h`, `d3dx9*.h`, `xhv.h`,
`xonline.h`, `pmcpb.h`, ...).

### 1.5 Replacement strategy for the intrinsics

The intrinsic uses fall into five buckets with different fixes:

1. **Type `__vector4` + the ~40 `__v*` operations** (about 7,000 of the ~9,500 hits). Provide one
   header, e.g. `xenon_vmx_compat.h`, that defines `__vector4` as a 16-byte aligned union
   (`__m128` / `float32x4_t` / `float[4]`) and each `__v*`, `__lvx`/`__stvx`, `__lvlx`/`__lvrx`,
   `__loadunalignedvector` as `static inline` functions over SSE2/SSSE3 (ARM: NEON). This is
   exactly the Xenia/ReXGlue approach, and it compiles the 37 k lines of hand-written VMX code
   unchanged. Caveats:
   * VMX128 is **big-endian lane order** in `__vperm` byte indices and `__vsldoi` byte shifts: the
     shim must translate byte selectors (index 0 = most significant byte of lane x). rwmath's
     permute constants (`Vector4IntrinsicPermute_X0 = 0x00010203` ...) and the 7 D3D pack
     intrinsics (`__vupkd3d`, `__vpkd3d`) depend on this.
   * `__vcfsx(v, imm)` / `__vctsxs(v, imm)` take immediates: implement as macros or templates.
   * `__vrefp` / `__vrsqrtefp` / `__vexptefp` / `__vlogefp` are 12-bit estimates on Xenon; SSE
     `rcpps`/`rsqrtps` differ in low bits (see section 5).
   * `__vmaddfp` is a true fused multiply-add on Xenon (one rounding). Emulate with
     `_mm_fmadd_ps` when FMA3 is available, otherwise mul+add (two roundings). Decide once per
     build and keep it consistent (see section 5).
   * `__vpkd3d` / `__vupkd3d` (animcommandsystem) and `__vpkshus` etc. (vp6) need care but are few.
2. **Cache / memory-order hints**: `__dcbt*` (340), `__dcbz128` (16), `__dcbf`/`__dcbst`,
   `__lwsync` (43), `__mftb` (5). Define `__dcbt(off, p)` to `_mm_prefetch` or nothing, `__dcbz128`
   to `memset(…,0,128)` (it zeroes a cache line and code relies on that in
   `extractpacked.cpp`, `rwpjointjacobian.cpp`, `copywithgainramp.cpp`), `__lwsync` to
   `std::atomic_thread_fence(release)` / `_ReadWriteBarrier`, `__mftb` to `__rdtsc` or
   `QueryPerformanceCounter`.
3. **Scalar FPU intrinsics**: `__fsel` (42, incl. EASTL `fixed_pool.h`, Lion `qtrig_c.inl`,
   rwmath `fpu/scalar.h`), `__fabs`, `__fmadd`, `__fsqrt`, `__fctiw`, `__fcfid`: trivial inline
   replacements (`a >= 0 ? b : c`, `fabsf`, ...). `__fsel` is branch-free select of float on sign,
   keep NaN/-0 semantics in mind (fsel treats -0 as >= 0).
4. **Atomics**: there are **no `_Interlocked*` intrinsics**; `packages/eathread` is already its
   `source/pc/` implementation (`eathread_thread_pc.cpp`, `eathread_semaphore_pc.cpp`,
   `eathread_mutex_pc.cpp` using Win32 `InterlockedXxx`), only the atomic header is the
   `powerpc/eathread_atomic_powerpc.h` variant (Win32 Interlocked + `__lwsync`). On x86 Win32
   the Interlocked calls compile as-is; drop `__lwsync` or map to a fence. `job_util/atomic.cpp`
   and `job_manager` likewise use `InterlockedXxx`. ARM64/clang needs a small Interlocked shim or
   a port to `<atomic>`.
5. **XNA Math (`<xboxmath.h>`)**: 64 includers but only ~100 real API calls (`XMVectorSin` 11,
   `XMVectorSetInt` 9, `XMVectorReplicate` 9, `XMVectorMultiply` 9, `XMVectorCos` 7,
   `XMVector3TransformCoord` 5, `XMMatrixRotation*`, `XMVector4InBoundsR` ...). Replace with
   DirectXMath (API-compatible superset) on MSVC/clang/ARM64; `XMVECTOR` must then alias the same
   `__vector4` type the shim defines, because rwmath casts between them.

Hardware-only code that cannot be shimmed and must be replaced by a software path:
`rwaudiocore/.../deceaxma.cpp` (XMA hardware decoder contexts: route to FFmpeg/libxma or
pre-transcode), `renderengine_base/.../target/xbox2/*` (D3D9 Xenos device, a separate renderer
survey), `xenon/` DirtySDK/VoIP/XHV/XUI. These are out of scope here but gate "compile the whole
game".

---

## 2. rwmath: is there a generic (fpu) path?

Layout (`packages/rwmath/1.04.00/include/rw/math`): `fpu/`, `vpl/`, `vpu/`, each with
`detail/` and `detail/xbox2/`. Of the 150 headers, **93 are guard-only stubs** (18-19 lines);
real code is 24,509 LOC in total.

* **`vpl/` is entirely stubbed** (all 14 headers). The build never used the vpl layer.
* **`fpu/` is only partially real**: `fpu/vector3.h` (153), `fpu/vector4.h` (191),
  `fpu/vector3_operation.h` (595), `fpu/vector4_operation.h` (607), `fpu/scalar.h` (302),
  `fpu/trig.h` (170), `fpu/constants.h` (51). These are plain `float x,y,z(,w)` templates
  (`Vector3Template<T>`) used for storage/IO and for conversion to/from vpu types. The fpu
  `matrix33/44/44affine`, `quaternion`, `quatpos`, `plane`, `mask*`, `vector2`, `vec_float` are
  all stubs. So **there is no complete fpu implementation of the vpu API** in this tree.
  `fpu/scalar.h` itself uses `__fsel` (10 hits) and `fpu/trig.h` 4 PowerPC intrinsics.
* **`vpu/` is the real math library** (Vector2/3/3plus/4, Quaternion, QuatPos, Matrix33/44/44affine,
  Mask3/4/Scalar, VecFloat, ~17 k LOC). Its platform layer is thin and well isolated:
  * `vpu/detail/vector_intrinsic_operation_inline.h` (771 lines): `typedef __vector4 VectorIntrinsic;`
    plus ~70 `_asmXxx()` inline wrappers that each expand one macro.
  * `vpu/detail/xbox2/vector_intrinsic_operation_macros.h` (1,380 lines): the **211 distinct
    `RW_MATH_VPU_*` macros** (`RW_MATH_VPU_MultAdd`, `_Subtract`, `_GetZero`, `_Permute*`, `_Splat*`,
    compares, select, swizzle-store constants) written in `__v*` intrinsics, plus
    `vector4i_vector4_union` for permute controls.
  * `vpu/detail/xbox2/{scalar,matrix33,matrix44affine}_operation_platform_inline.h` and
    `xbox2/trig_operation_inline.h` (~1,250 lines) contain direct `__v*` code.
  * `vpu/detail/vec_float_*` (4,300 lines) and the `*_type_inline.h` headers use `__vector4`
    directly for `VecFloat` (a scalar replicated in all 4 lanes) and `__vmrghw`/`__vcmp*` in a
    few places (10-16 hits per file; the rest goes through the macros).
* No `RWMATH_*`/`RW_MATH_*` configuration switch chooses fpu vs vpu: `math.h` includes both fpu
  vector3/4 and the vpu set unconditionally, and `vpu/detail/*` include `xbox2/` directly
  (`math.h:54: #include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"`). The only
  configuration macros present are `RWMATH_VPU_DETAIL_*`, `RWMATH_VPU_VMX128_*` (internal) and
  `RW_MATH_ENABLE_ASSERTS`.

**Conclusion for rwmath:** we cannot "compile the game against the fpu path" because the fpu path
does not exist for 80 % of the types the game uses (Matrix44Affine, Quaternion, VecFloat, Mask*).
The practical route is the opposite and cheaper: keep `vpu/` and re-target its intrinsic layer.
Either (a) the generic `__vector4` shim of section 1.5 (zero rwmath edits), or (b) a new
`vpu/detail/sse/vector_intrinsic_operation_macros.h` implementing the 211 `RW_MATH_VPU_*` macros
over `__m128` directly (cleaner code, ~1,400 lines of work, plus the four `xbox2/*_platform_inline.h`
files and the handful of direct `__vmrghw`/`__vcmp` uses in `vec_float_type_inline.h`,
`vector{2,3,4}.h`, `quaternion.h`, `mask*.h`). The original RenderWare 1.04 shipped exactly such
`detail/sse`/`detail/fpu` twins, which is why the stub files exist; they were dropped from this
rewrite, not never written.

Risks either way (not specific to fpu vs vpu):
* float results change in the last bits (FMA vs separate mul/add, estimate instructions, trig
  polynomial tables in `scaffold/core/math/Trig.cpp` and `rwmath/vpu/detail/xbox2/trig_operation_inline.h`);
* `VecFloat::VecFloat(VectorIntrinsic)` asserts all four lanes are bit-identical
  (`vec_float_type_platform_inline.h:33`), which an SSE shim satisfies if splats are exact;
* `detail::VectorIntrinsicUnion` reads lanes through memory with `scalarUInt[4]`,
  `scalarUShort[8]`, `scalarUChar[16]` members: lane order is fine on little-endian for 32-bit
  lanes, but the 8- and 16-bit views assume big-endian byte order inside each lane.

## 3. Lion maths

`packages/Lion/dev/include/ext-include/maths/`: `vector.h` (360), `quat.h` (275), `matrix.h` (98),
`qtrig.h` + `c/qtrig_c.inl` (182), `c/matrix_c.inl` (448), `inlinemathsutils.h` (47),
`mathsconstants.h`. The `c/` implementations are the live ones (plain float, scalar C). The
`xenon/inlinemathsutils.h`, `xenon/eautils.h`, `common/endian.h`, `c/vector_c.inl`, `c/quat_c.inl`
files are 17-line stubs (the vector/quat bodies are inline in the headers). Only PowerPC-specific
things: two `__fsel` in `qtrig_c.inl` (lines 106, 141) and `#include <ppcintrinsics.h>`.
Lion otherwise has 573 `offsetof` uses (parser tables in `LionParticleParser.cpp` 206,
`LionGeomParser.cpp` 177, `Gropers.cpp` 69) which are portable as long as struct layout is
not pinned. **Lion already is the generic path.**

## 4. Endianness assumptions in code

### 4.1 Explicit endian macros and helpers

* `EA_SYSTEM_BIG_ENDIAN` / `EA_SYSTEM_LITTLE_ENDIAN`: 2 occurrences each, only in
  `packages/endian/0.5.2/include/endian/endian_select.inl` and EABase. `packages/endian` ships only
  `big/endian.h` (237 lines: `little_endian()`, `big_endian()`, `big_get`/`big_put`,
  `little_get`, `make_id32`); the `little/endian.h` twin is missing. Users: rwmovie, imageoperate,
  Localizer, netdriver, pegasus, eacore_locale, `sk8/code/pch.h`.
* `RW_BIG_ENDIAN` / `__BIG_ENDIAN`: none. `INTERNALFLAG_ISBIGENDIAN` (7) in imageoperate_base
  describes image data, not the host.
* rwcore: `rw/core/base/endianswap.h` defines `RWFORCEDENDIANSWAP{16,32,64,128}` to
  `rw::ForcedEndianSwap*` and **`RWENDIANSWAP{16,32,64,128}(_x)` as empty** ("none is needed when
  the data is built for the host itself"). On a little-endian host these must become real swaps
  (or data must be converted offline). `rw/core/endian/detail/endian_inlines.h` provides
  `ConvertLittle()` (swaps: implemented for a big-endian host) and `ConvertBig()` (identity).
  Both need their bodies exchanged for x86.
* Swap-helper identifiers (occurrence counts): `EndianSwap` 132, `ToBigEndian` 77,
  `EndianSwapUnfix` 46, `EndianSwapFixup` 46, `endianswap` 29, `ForcedEndianSwap` 21,
  `ForcedEndianSwap32` 19, `EndianSwapPixelBuffer` 19, `PlatEndianSwap` 18, `DDS_SWAP32` 18,
  `EndianSwapArray` 16, `EndianSwapMode` 14, `CLittleEndianBuffer` 12 (GameTalk), `SwapEndian` 7,
  `RWENDIANSWAP32` 7. Per package (lines): rwcore 115, renderengine_base 114 (texture/vertex
  `EndianSwapFixup/Unfix`), imageoperate_base 80, sk8/code/ropa 76 (`ToBigEndian` on cloth asset
  load), Localizer 28, rwphysics_base 26, rwmath 26, ICE 26, GameTalk 25, scaffold 13, pegasus 9.
  These are the places where a little-endian build must be audited: "swap to big" calls become
  identity, and the "no-op because host is big" sites become swaps.

### 4.2 Implicit assumptions

* **Bitfields.** `_types/global.h` documents: "The register unions list their bitfields from the
  most significant bit down (the Xbox 360 compiler's default bitfield order)". It contains
  10,270 bitfield members in 2,086 types (2,141 unions, 3,738 structs): Xenos GPU registers
  (`RB_*`, `SQ_*`, `PA_SC_*`, `VGT_*`, `TC*`, `CP_*`, 362 names matched), `_PPC_INSTRUCTION` (189
  fields), `_FPSCR`, `_IDE_IDENTIFY_DATA`, `_EEDID`, D3D GPU structs (`D3DSHADERCONSTANTDEF`,
  `GPU_*`). MSVC x86 allocates bitfields LSB-first, so every one of these unions changes bit
  positions. They only matter where the game writes GPU/XDK registers (render code) or parses
  shader microcode; none is needed by CPU-side gameplay. Keep `global.h` out of the port build and
  recreate the few types really used.
  Outside `_types`, bitfield members (`type name : N;`) per package: sk8/physics 123
  (`privatephysdata.h` 72, `physdata.h` 35, `physicalplayer.h` 10), packages/path 101
  (`pathi.h` 101: audio path library packet headers), sk8/presentation 80
  (`PresentationObjects.h` 50), Apt 54 (`AptRenderItem.h`, `AptCIH.h`, `AptValue.h` 9: the Apt
  value type packs type tags into words that **are** serialised in `.apt`/`.const` files),
  sk8/entity 31, dataman 27 (`frameheader.h` 11: telemetry frames), sk8/camera 22, sk8/anim 21,
  animcommandsystem 21 (`userCmds.h` 21: anim command packets built at runtime), sk8/ai 19,
  PlasmaSDK 18, eventsys 13 (`eventsyspipe.h` 11), vp6 10 (`Huffman.h` 7). Runtime-only
  bitfields (physics state flags, camera, anim) are safe; the ones that touch file or network data
  (Apt values, path packets, dataman frames, eventsys pipes, ICE/Plasma protocols) must be audited.
* **float/int bit-trick unions** (`union { float f; u32 i; }` style): 43 total, 17 in `_types`;
  elsewhere `rwmath/detail/base.h` (2, NaN/sign tricks), `lua/luaconf.h` (2, `lua_number2int`),
  `csiscore` (2), `JuiceConsole` (2), `rwstdc` (2, printf float formatting), `sk8/render` (2,
  `half.h`), Apt `_AptFile.h`, eventsys, ICE, Lion, Localizer, pegasus, ppmalloc (1 each).
  These are same-size unions and are endian-neutral on their own; only the ones that overlay
  a `u8[4]`/`u16[2]` are not. Unions in total (outside `_types`): pegasus 14, lua 14, Apt 13,
  imageoperate 12, xceedzip 9, rwaudiocore 9, rwmovie 6, dirtysdk 5, vp6/rwmath/eventsys/csiscore
  4 each.
* **Direct reinterpretation `*(u32*)&x`**: only 12 hits (spch 3, path 2, csiscore 2, render,
  audio, dirtysdk, Lion 1). Low.
* `VectorIntrinsicUnion` (rwmath) and the vp6/imageoperate pack/unpack code view vectors as
  bytes/shorts: lane-internal byte order flips on x86 (section 1.5).

### 4.3 Packages that already have endian-neutral helpers

`packages/endian` (big/little get/put by byte), `packages/rwcore` (`rw::ForcedEndianSwap*`,
`rw::core::endian::ConvertLittle/ConvertBig` for 16/32/64), `rwaudiocore/source/extern/endian.h`
(own 13 `sizeof` checks + swaps), imageoperate_base (`EndianSwapPixelBuffer`, `EndianSwapMode`,
`INTERNALFLAG_ISBIGENDIAN`), renderengine_base (`EndianSwapFixup/Unfix` on resource load),
GameTalk (`CLittleEndianBuffer`), EABase (`EA_SYSTEM_*_ENDIAN` definitions). Everything else
assumes host == data byte order.

## 5. Floating point: FMA / estimates / bit-exactness

Not provable statically; the places with tight tolerances or exact comparisons are:

* Exact float equality in physics/anim: `!= 0.0f` 61, `== 0.0f` 40, `== 1.0f` 5, `== -1.0f` 5
  across `sk8/code/physics`, `anim`, `ropa`, `entity`, `rwphysics_base`, `path`. Worst files:
  `entity/actiongraphinputlistener.cpp` 14, `physics/skeleton/physicsskeleton.cpp` 9,
  `physics/skateboard/toolkit.cpp` 8, `physics/skateboard/mutators.cpp` 5,
  `entity/rumblemanager.cpp` 5, `rwphysics_base/.../rwcbox.cpp` 4, `rwccapsule.cpp` 3,
  `anim/animtree/phaseblend.cpp` 3. Comparisons against 0/1/-1 are usually sentinel checks and
  robust to rounding; they are not bit-pattern dependencies.
* Tiny epsilons (<= 1e-5): 19 comparison sites: `sk8/code/ai/pathcontroller.cpp` 4,
  `physics/skateboard/toolkit.cpp` 2, `physics/systems/headtracking.cpp`,
  `physics/skateboard/physicsskateboard.cpp`, `physics/output/conditioners/physicsconditioner.cpp`,
  `physics/gpqueriesjobstage.cpp`, `physics/collision/grindgeometry.cpp`, `score/.../aircollector.cpp`,
  `ai/aipaths/*`. Constants: `SMALL_FLOAT = 1.52587891e-05f`, `EPSILON = 1.1920929e-07f`,
  `VEC_SMALL_FLOAT(2e-7f)`, `kFalloffEpsilon = 1e-6f`, `PumpingMinAngularSpeed = 9.99999994e-09f`,
  `MIN_FLOAT = 1.17549435e-38f`, `MINIMUM_RECIPROCAL = 2.93873588e-39f` (a denormal: relies on
  denormals *not* being flushed in scalar code, or on the comparison semantics with FTZ).
* `fabs(a-b) < eps` patterns: scaffold 16, Apt 14, rwmath 8, rwphysics 7, sk8/physics 4, ai 4,
  animcommandsystem 3.
* FMA dependence: all VMX code uses `__vmaddfp`/`__vnmsubfp` (1,400 hits) which are fused on
  Xenon; the solver (`rwphorus.cpp`, `rwp*jacobian.cpp`, `rwpanubis/isis/osiris.cpp`), ropa
  cloth (`ConstraintsSets.cpp`) and anim decompression (`extractpacked.cpp`, `quatcompress.h`)
  iterate on these results. Reciprocal / rsqrt use estimates + Newton steps (`__vrefp` 12 hits,
  `fpu/scalar.h` `__fres`-style). Expect last-bit differences; the sim is a 60 Hz fixed-step
  solver so results stay stable but are not bit-reproducible against the 360 (ghost/replay data
  recorded on 360 will drift). The ReXGlue lesson (`-ffp-contract=off` for verifying against
  native) applies if we ever want to A/B against the console: build the shim with explicit
  `_mm_fmadd_ps` for `__vmaddfp` and `-ffp-contract=off` elsewhere so the compiler cannot add or
  remove fusions behind our back.
* Denormals: Xenon VMX is non-IEEE (flushes denormals; `vrefp` etc.), scalar FPU is IEEE. Code
  that mentions denormals: `rwaudiocore` IIR/comb/allpass/delay filters add anti-denormal
  offsets (works on either), `sk8/code/render/half/half.*` and `renderconversions.h` handle half
  denormals explicitly, `ropa/ConstraintsSets.cpp` half-to-float "denormals give -0" (matches a
  VMX pack op; the shim must replicate). Setting FTZ/DAZ (`_MM_SET_FLUSH_ZERO_MODE`) on the sim
  threads mimics VMX for vector code but would also affect scalar code that was IEEE on the 360.
  Recommendation: do not set FTZ globally; implement flush in the shim where the Xenon
  instruction flushes.

## 6. Alignment and size assumptions (64-bit readiness)

* **Compile-time size asserts: none.** No `static_assert`, `COMPILE_TIME_ASSERT`,
  `EA_COMPILETIME_ASSERT`, `RW_STATIC_ASSERT` with `sizeof` anywhere; the only static-assert
  macro is `XCORE_STATIC_ASSERT` (defined in `xcore/impl/assert.h`, 1 use). Runtime
  `sizeof` asserts: 3 (`job_util/batch.h`, `realmemcard_xenon/task_load.cpp`,
  `rwfilesystem/rwfilesysmanager.cpp` `sizeof(Manager) == size`). Hard-coded `sizeof(x) == N`:
  24, 13 of them in `rwaudiocore/source/extern/endian.h`, plus `challenge/lua/luabindutil.cpp:684
  XCORE_ASSERT(sizeof(number) == 4)`, `sk8/code/anim/animatablestore.h` (2), `render/half/half.h` (2).
  So a 64-bit build will not *fail to compile* on size asserts; it will silently change layouts.
* **Layouts pinned to PDB offsets**: comments like "as the PDB offsets show" appear in 46 files;
  outside `_types` (225) and `_nosource` (37) they are in rwaudiocore 27, xcore 3, PlasmaSDK 3,
  Lion 3, sk8/main 3, sk8/physics 2 (`physdata.h:313 __declspec(align(128)) CollisionJobAssemblyData
  assemblyData[15]; // aligned as the PDB offsets show`), sk8/anim 2, sk8/state 2. Explicit
  `pad`/`reserved`/`filler` members: `_types` 96, rwaudiocore 48, renderengine_base 18,
  imageoperate_base 14, spch 13, Lion 11, sk8/anim 5. These are the structs whose on-disk or
  shared-memory layout a 64-bit build would break if they contain pointers.
* **Pointers truncated to 32 bits** (the real 64-bit blocker):
  * C casts `(unsigned int)ptr` / `(u32)ptr` / `(int)ptr`: 311 in 82 files. Worst:
    `vp6/decode/xenon/xenonreconstruct.inl` 34, `vp6/encode/cmn/Transform.c` 32,
    `rwmovie/3rdparty/jpeg/jmemmgr.cpp` 17, `vp6/encode/cmn/mcomp.c` 16, `vp6/decode/cmn/vputil.c`
    14, `ppmalloc/EAAllocationRecorder.cpp` 12, `dirtysdk/lobbytagfield.c` 11,
    `Apt/AptValueGCAllocator.cpp` 8, `dirtysdk/telemetryapi.c` 8. Per package: vp6 101, rwmovie 51,
    ppmalloc 27, dirtysdk 24, sk8/audio 17, Apt 16, animcommandsystem 10 (`animcommandsystem.cpp:449
    unsigned int data = (unsigned int)cmd->GetDataPtr();`, `userCmds.h:492 cmd->SetDataId((unsigned int)pData);`
    -> pointers stored in 32-bit command fields), massive 7, pegasus 7 (`pegasus.h:107
    pAddr = (T *)((unsigned int)pAddr - (unsigned int)pBase)` relocation of arena pointers),
    rwaudiocore 7, eathread 5, Lion 5.
  * `reinterpret_cast<unsigned int/int>(ptr)`: 257 in 92 files. `rwaudiocore/source/9/cmn/saems.cpp`
    44 (function-pointer tables stored as `unsigned int`), rwphysics_base 40
    (`rwpassemblydefinition.cpp` 8, `native/xbox2/rw/physics/{drive,joint}methods.h` 6 each:
    batch descriptors carry pointers as u32), renderengine_base 13, pegasus 10
    (`rollerdescdata.cpp` 8), sk8/presentation 9, eventsys 7 (`hermes.h:128
    registration.Buffer[1] = reinterpret_cast<unsigned int>(that);`), JuiceConsole 7, xcore 7,
    job_util 6, attribsys (`attribhashmap.h:794` hash of address >> lineSize), sk8/juice 5.
  * `static_cast<int>(ptrdiff)` 175 (rwcore string code 94, rwaudiocore 58): pointer differences
    to `int`, fine in practice.
  * `reinterpret_cast<T*>(u32)` back-casts from stored ids/offsets: 19 (rwphysics_base 8:
    `rwctrianglekdtreeprocedural.cpp`, `rwcoctree.cpp`, `rwcsimplemappedarray.cpp`,
    `rwprigidbody.cpp`; `rwcore/rwptr/ptrnative.h:37 reinterpret_cast<T *>(offset)`;
    `renderengine xbox2/rwgindexbuffer.cpp` GPU addresses; `pegasus/arenadictionary.cpp`;
    `livingworld/.../PedestrianAnim.cpp` 4).
  * Alignment masks on 32-bit casts `((unsigned int)p & 0xF)`: 69 in 36 files (ICE 13,
    animcommandsystem 6, Lion 6, rwaudiocore 6, sk8/anim 6, rwcodec 4, rwcore/rwhash.cpp 4).
  * Pointer-sized typedef use already present: `uintptr_t`/`intptr_t`/`ptrdiff_t` 265 in 70 files
    (EASTL 41, PlasmaSDK 36, lua 32, ppmalloc 32, rwmovie 24, eathread 18, Apt 15): these packages
    are 64-bit clean by design (EASTL, ppmalloc, lua, Apt mostly).
  * `sizeof(void *)` 218 uses (Apt 59, PlasmaSDK 23, ppmalloc 21, Lion 17) are correct usage, not
    assumptions; `ppmalloc/EAAllocationRecorder.cpp:391 if (sizeof(void *) == 4)` shows ppmalloc
    is 64-bit aware.
  * 32-bit fields named like addresses (`unsigned int addr/uAddr`): 67, mostly dirtysdk IPv4
    addresses (legit) and `_types/XGRAPHICS.h`, `AnimCmdSys.h`, `rwcore/xbox2/.../hosttype.h` (3).

* **Alignment**: `__declspec(align(16))` 76 and `align(128)` 26 (rwaudiocore mixer buffers
  `mixer.h:32 __declspec(align(128)) float mBuffer[3][16384];`, `mpegl3base.cpp` 16,
  `physdata.h` 2, colourcube `Blender`, EASTL/PlasmaSDK `aligned_buffer<size,128>`). All compile
  on MSVC x86/x64; clang needs `__declspec` -> `alignas` or `-fms-extensions`. Over-aligned
  `new` of these classes needs the allocator (ppmalloc, EASTL `fixed_pool`) to honour 128 B,
  which ppmalloc does.

### 64-bit risk assessment

* Pointer-in-u32 patterns total roughly 311 + 257 + 19 + 69 ≈ 650 sites in ~180 files, heavily
  concentrated: vp6 (the encoder and `xenon/` decoder: ~110), rwmovie/jpeg (~50),
  rwaudiocore (~110, `saems.cpp` tables, pad/offset comments), rwphysics_base (~50, batch
  descriptors in `native/xbox2` headers), ppmalloc/dirtysdk/Apt (~70, mostly debug/recorder or
  already `uintptr_t`-aware), animcommandsystem (~20, command data ids), pegasus arena relocation,
  eventsys hermes registration, attribsys hashing.
* The anim command system (`SetDataId((unsigned int)pData)`), pegasus arenas (serialized
  pointer tables relocated with `(unsigned int)` arithmetic), rwphysics batch descriptors, and the
  Xenos resource code store pointers in 32-bit slots that are also *data formats*; they need a
  handle/offset indirection, not just a cast fix.
* No static size asserts and few sizeof checks means breakage will be silent: struct layouts that
  must match asset files (pegasus arenas, rwphysics clustered meshes, anim `.abin`, Apt) must be
  protected with new `static_assert`s as the port progresses.

Verdict: **x86 32-bit first is realistic and low-risk**; **x64 is medium-high risk early**
(hundreds of truncations in asset-facing code, no asserts to catch them) but tractable later
because the problem is concentrated in ~10 packages, and the big generic libraries (EASTL,
ppmalloc, lua, eathread, Apt) are already pointer-size clean. ARM64 inherits the x64 work plus a
NEON back-end for the same `__vector4` shim and an Interlocked/`__declspec` compatibility layer
for clang.

---

## Summary

1. **Intrinsics**: ~9,500 occurrences, 63 files / 37 k lines of real hand-written VMX in
   rwphysics_base (solver `host/xbox2`, collision `clusteredmesh.h`), rwaudiocore (mixers,
   FIR, XMA), animcommandsystem, imageoperate (DXT/blend), ropa, scaffold `Trig.cpp`, vp6 `xenon/`,
   colourcube, sk8 anim/render. ~40 distinct `__v*` ops + `__lvx/__stvx` + `__dcbt/__dcbz128` +
   `__lwsync` + `__fsel`. No `__sync/__isync`, no `_Interlocked*`, no `__builtin*`, no
   byte-reverse loads, no inline asm. Strategy: one `__vector4` SSE/NEON shim header (lane byte
   order translated for `__vperm`/`__vsldoi`/pack ops; FMA policy chosen explicitly), DirectXMath
   for the ~100 XNA-math calls, trivial scalar replacements for `__fsel`/`__dcb*`/`__mftb`, Win32
   Interlocked kept (eathread already is the `pc` implementation). XMA decoder, Xenos D3D, XHV/XUI
   are hardware and need replacements, not shims.
2. **rwmath**: no complete fpu path (only Vector3/Vector4/scalar/trig; matrices, quaternions,
   VecFloat, masks are stubs) and no fpu/vpu switch. The vpu layer is isolated behind 211
   `RW_MATH_VPU_*` macros in one 1,380-line xbox2 header plus ~1,250 lines of platform inlines:
   re-implement for SSE (or use the generic shim) rather than resurrecting fpu.
3. **Lion**: already generic C maths; 2 `__fsel`.
4. **Endianness**: no byte-reverse intrinsics; rwcore `RWENDIANSWAP*` macros are empty and
   `ConvertLittle/ConvertBig` bodies are big-endian-host; 2,086 MSB-first bitfield types in
   `_types/global.h` (GPU registers, PPC instruction) must stay out of the port; audit Apt values,
   path packets, dataman frames, eventsys pipes, ropa/renderengine/imageoperate `ToBigEndian`/
   `EndianSwapFixup` sites (~480 helper uses in 11 packages).
5. **FP**: no bit-exact float dependencies found beyond sentinel `== 0.0f` checks; FMA/estimate
   differences will make physics non-bit-reproducible vs. 360 but stable.
6. **64-bit**: ~650 pointer->u32 sites in ~180 files, no static size asserts; x86 first, x64
   after adding handle indirection in animcommandsystem, pegasus, rwphysics batch descriptors,
   rwaudiocore, vp6/rwmovie.
