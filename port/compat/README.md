# port/compat - PowerPC / VMX128 intrinsic compatibility layer

Lets the Xbox 360 game source (Skate 1, `sk8_na_zd`) compile unchanged for x86 (32-bit first),
x64 and later ARM64. Header-only, C++14, clang and MSVC.

```
ppc/ppcintrinsics.h     drop-in for the XDK <ppcintrinsics.h>      (includes the two below)
ppc/vectorintrinsics.h  drop-in for the XDK <vectorintrinsics.h>
ppc/vmx128.h            __vector4, the model, back-end selection, XDK macros, porting helpers
ppc/vmx128_names.h      the list of vector intrinsic names every back-end provides
ppc/vmx128_ref.h        scalar reference back-end (namespace sk8vmx_ref) = test oracle
ppc/vmx128_sse.h        SSE back-end (namespace sk8vmx_sse)
ppc/ppc_scalar.h        __dcbt, __dcbz128, __lwsync, __fsel, __mftb, _CountLeadingZeros, ...
tests/vmx_test.cpp      known-answer + differential tests      tests/vmx_kat.inl  the known answers
tests/api_smoke.cpp     public names used the XDK way, per back-end
tests/build_and_run.ps1 builds and runs everything (add -Msvc for cl x86/x64)
```

Use: put `port/compat/ppc` on the include path ahead of the XDK. The intrinsics are ordinary
inline functions in a back-end namespace; `vmx128.h` publishes exactly the intrinsic names
(`vmx128_names.h`) globally with using-declarations, so `__vaddfp(a, b)` and `::__vaddfp(a, b)`
both work and no helper name leaks into game code. C sources that use them
(`vp6/.../quantize.c`) have to be compiled as C++. On non-Windows clang add `-fdeclspec` for the
game's own `__declspec(align(16))`. On a case-sensitive file system an
`#include <VectorIntrinsics.h>` spelling needs a forwarding header.

## The model

`__vector4` has the XDK members (`x,y,z,w` / `v[4]` / `u[4]`), is 16 bytes and 16-byte aligned.
(On x86 it also carries a private `__m128` member: it supplies the alignment, because MSVC x86
rejects by-value parameters of `__declspec(align(16))` types.)

1. **Lanes.** Word element *i* is host lane *i* in host byte order. A `float[4]`/`uint32[4]` in
   PC memory is a valid vector image; `__lvx`/`__stvx` are plain aligned loads/stores.
2. **Inside a word, numbering is big-endian**, as the PowerPC code expects:
   logical byte *j* = `(u[j/4] >> (8*(3-j%4))) & 0xFF`, logical halfword *h* =
   `(u[h/2] >> (16*(1-h%2))) & 0xFFFF`, the 128-bit value = `u[0]<<96 | ... | u[3]`.
   `__vperm`, `__vsldoi`, `__lvsl/__lvsr`, `__vpk*`, `__vupk*`, `__vmrg*`, `__vsplt[bh]`,
   `__vsl/__vsr`, `__vslo/__vsro` and all byte/halfword arithmetic work on that numbering, so
   every result has the element values the console produced. (On a little-endian host logical
   byte *j* sits at memory offset `j^3`, logical halfword *h* at uint16 index `h^1`.)
3. **Memory caveat.** Because of (1), memory that the console code treated as a stream of bytes
   or 16-bit values does not arrive in the logical order of (2): bytes `m0 m1 m2 m3` become
   logical bytes `m3 m2 m1 m0`, uint16 `s0 s1` become logical halves `s1 s0`. This affects every
   load/store and every `(__vector4*)` cast of such data.
   **Implemented interpretation: raw memory image.** `__lvlx(ea)` copies the `16-(ea&15)`
   bytes from `ea` to the start of the 16-byte vector image and zeroes the rest; `__lvrx(ea)`
   copies the `ea&15` bytes below `ea` to the end; `__stvlx/__stvrx` write the same bytes back.
   No access leaves the 16-byte block the hardware would touch.
   Reason: `__vor(__lvlx(p,0), __lvrx(p,16))` must load an unaligned `float[4]` and agree with
   `__lvx`; all 4-byte-aligned partial loads (`__vspltw(__lvlx(&f,0),0)`, 3-float vertices)
   then match the console element for element. A lone `__lvlx`/`__lvrx` at an address that is
   not 4-byte aligned differs from the console.
   For byte / 16-bit data convert at the load or store site: `sk8_vmx_bytes(v)` (byte-reverse
   each word) and `sk8_vmx_halves(v)` (swap the halves of each word) map image <-> logical order
   (both are their own inverse); `sk8_vmx_lvx_u8/_u16`, `sk8_vmx_loadu_u8/_u16`,
   `sk8_vmx_stvx_u8/_u16`, `sk8_vmx_storeu_u8/_u16` combine them with the access.
   Typed element accesses (`__lvebx/__lvehx/__lvewx`, `__stvebx/__stvehx/__stvewx`) know the
   element size and are value- and index-preserving without help.
4. `__lvx/__stvx` ignore the low four address bits like the hardware; the game's
   `__vperm(__lvx(p,0), __lvx(p,15), __lvsl(p,0))` idiom therefore works, and yields the raw
   image when `p` is 4-byte aligned.

## Policy macros

Define identically in every translation unit, before the include.

| macro | default | meaning |
|---|---|---|
| `SK8_VMX_SCALAR` | 0 | 1 = portable scalar reference back-end instead of SSE |
| `SK8_VMX_FMA` | 0 | 0 = `__vmaddfp/__vnmsubfp` multiply then add (two roundings, same on every CPU); 1 = fused (hardware FMA if the TU is built with it, otherwise a correctly rounded software `fmaf` per lane: exact but slow) |
| `SK8_PPC_DCBZ` | 1 | 0 = `__dcbz/__dcbz128` become no-ops |
| `SK8_PPC_LWSYNC_FULL` | 0 | 1 = `__lwsync` is a full barrier instead of an acquire/release fence |

Compiler flags: SSE2 is the baseline; SSSE3 (`pshufb` for `__vperm`, `__lvlx/__lvrx`), SSE4.1
(`roundps`), AVX2 (per-lane shifts) and FMA paths are picked up from the TU's flags. Build with
`-ffp-contract=off` (or `on`), never `fast`: `fast` lets the compiler fuse `__vmulfp` + `__vaddfp`
and the unfused `__vmaddfp` behind the layer's back. GCC defaults to `fast`.

## Implemented intrinsics

All **154 vector functions** the XDK header declares, its 7 alias macros (`__vzero`,
`__vcsxwfp`, `__vcuxwfp`, `__vcfpsxws`, `__vcfpuxws`, `__vdot3fp`, `__vdot4fp`) and its helper
macros (`__loadunalignedvector`, `__storeunalignedvector`, `__loadunalignedvectorelement`,
`VPERMWI_CONST`). The game (everything outside `packages/xenonsdk`) uses 83 of the vector
names (82 functions and the `__vcuxwfp` alias) and 14 of the scalar ones, all implemented; counts are occurrences from a grep over
the tree (`__vector4` itself: 2716).

Vector intrinsics used by the game:

| intrinsic | uses | intrinsic | uses | intrinsic | uses | intrinsic | uses |
|---|---:|---|---:|---|---:|---|---:|
| `__lvehx` | 1 | `__vcmpeqfpR` | 1 | `__vnmsubfp` | 110 | `__vslw` | 24 |
| `__lvewx` | 1 | `__vcmpequw` | 11 | `__vnor` | 3 | `__vspltb` | 1 |
| `__lvlx` | 72 | `__vcmpequwR` | 1 | `__vor` | 81 | `__vsplth` | 1 |
| `__lvrx` | 44 | `__vcmpgefp` | 32 | `__vperm` | 361 | `__vspltisb` | 21 |
| `__lvsl` | 15 | `__vcmpgefpR` | 1 | `__vpermwi` | 7 | `__vspltisw` | 117 |
| `__lvsr` | 3 | `__vcmpgtfp` | 48 | `__vpkd3d` | 6 | `__vspltw` | 463 |
| `__lvx` | 57 | `__vcmpgtfpR` | 2 | `__vpkshus` | 50 | `__vsr` | 5 |
| `__stvewx` | 26 | `__vcmpgtuw` | 5 | `__vpkswss` | 17 | `__vsraw` | 13 |
| `__stvlx` | 40 | `__vctsxs` | 19 | `__vpkuhum` | 5 | `__vsrb` | 1 |
| `__stvrx` | 40 | `__vctuxs` | 24 | `__vpkuwum` | 15 | `__vsrw` | 11 |
| `__stvx` | 21 | `__vcuxwfp` | 4 | `__vpkuwus` | 3 | `__vsubfp` | 93 |
| `__vaddfp` | 160 | `__vmaddfp` | 754 | `__vrefp` | 7 | `__vsubsws` | 22 |
| `__vaddshs` | 38 | `__vmaxfp` | 17 | `__vrfim` | 1 | `__vsububm` | 1 |
| `__vaddsws` | 35 | `__vminfp` | 15 | `__vrfin` | 1 | `__vsubuwm` | 9 |
| `__vadduwm` | 2 | `__vmrghb` | 1 | `__vrfiz` | 3 | `__vupkd3d` | 1 |
| `__vand` | 68 | `__vmrghh` | 11 | `__vrlimi` | 1 | `__vupkhsb` | 3 |
| `__vandc` | 12 | `__vmrghw` | 57 | `__vrlw` | 2 | `__vupkhsh` | 42 |
| `__vcfsx` | 111 | `__vmrglw` | 70 | `__vrsqrtefp` | 5 | `__vupklsb` | 3 |
| `__vcfux` | 65 | `__vmsum3fp` | 3 | `__vsel` | 227 | `__vupklsh` | 36 |
| `__vcmpbfp` | 1 | `__vmsum4fp` | 1 | `__vsl` | 3 | `__vxor` | 9 |
| `__vcmpeqfp` | 20 | `__vmulfp` | 536 | `__vsldoi` | 41 |  |  |

Scalar / system intrinsics used by the game (plus `YieldProcessor` 16, which `<windows.h>`
provides on Windows and this layer elsewhere; `VPACK_FLOAT16_4` 7, `VPACK_64HI` 3, `VPACK_64LO` 3):

| intrinsic | uses | intrinsic | uses | intrinsic | uses |
|---|---:|---|---:|---|---:|
| `_CountLeadingZeros` | 6 | `__fabs` | 7 | `__loadwordbytereverse` | 1 |
| `__dcbf` | 5 | `__fcfid` | 2 | `__lwsync` | 43 |
| `__dcbt` | 340 | `__fctiwz` | 2 | `__mftb` | 3 |
| `__dcbz` | 3 | `__fsel` | 42 | `__mftb32` | 2 |
| `__dcbz128` | 18 | `__fsqrts` | 1 |  |  |

Declared by the XDK, not used by the game, implemented anyway (72 vector functions):
`__lvebx`, `__stvebx`, `__stvehx`, `__vaddcuw`, `__vaddsbs`, `__vaddubm`, `__vaddubs`, `__vadduhm`, `__vadduhs`, `__vadduws`, `__vavgsb`, `__vavgsh`, `__vavgsw`, `__vavgub`, `__vavguh`, `__vavguw`, `__vcmpbfpR`, `__vcmpequb`, `__vcmpequbR`, `__vcmpequh`, `__vcmpequhR`, `__vcmpgtsb`, `__vcmpgtsbR`, `__vcmpgtsh`, `__vcmpgtshR`, `__vcmpgtsw`, `__vcmpgtswR`, `__vcmpgtub`, `__vcmpgtubR`, `__vcmpgtuh`, `__vcmpgtuhR`, `__vcmpgtuwR`, `__vexptefp`, `__vlogefp`, `__vmaxsb`, `__vmaxsh`, `__vmaxsw`, `__vmaxub`, `__vmaxuh`, `__vmaxuw`, `__vminsb`, `__vminsh`, `__vminsw`, `__vminub`, `__vminuh`, `__vminuw`, `__vmrglb`, `__vmrglh`, `__vpkpx`, `__vpkshss`, `__vpkswus`, `__vpkuhus`, `__vrfip`, `__vrlb`, `__vrlh`, `__vslb`, `__vslh`, `__vslo`, `__vspltish`, `__vsrab`, `__vsrah`, `__vsrh`, `__vsro`, `__vsubcuw`, `__vsubsbs`, `__vsubshs`, `__vsububs`, `__vsubuhm`, `__vsubuhs`, `__vsubuws`, `__vupkhpx`, `__vupklpx`.

Scalar extras implemented although unused: `__dcbst`, `__sync`, `__eieio`, `__emit` (only the
sync / lwsync / eieio / yield opcodes; anything else is ignored), `__fsqrt`, `__frsqrte`, `__fres`,
`__fctiw`, `__fctid`, `__fctidz`, `__frnd`, `fpmax`, `fpmin`, `__mulh`, `__umulh` (`__mulhd`,
`__mulhdu`), `_CountLeadingZeros64`, every `__load*/__store*bytereverse` variant, `_byteswap_*`
(off the Microsoft CRT), `MemoryBarrier` (off Windows).

**Declared by the XDK and skipped (none is used by the game):** the load/store-with-update forms
`__loadbyteupdate`, `__loadshortupdate`, `__loadwordupdate`, `__loadfloatupdate`,
`__loaddoubleupdate`, `__loaddoublewordupdate`, `__storebyteupdate`, `__storeshortupdate`,
`__storewordupdate`, `__storefloatupdate`, `__storedoubleupdate`, `__storedoublewordupdate` and
their 12 `load*update`/`store*update` macros (they modify the pointer argument, which a function
cannot do); `__VMXGetReg`/`__VMXSetReg` (register pinning); `__IsIntConst`. `__vpkd3d`/`__vupkd3d`
with `VPACK_NORMPACKED64` return the destination unchanged / zero.

Semantics worth knowing:

* `__vnmsubfp(a, b, c)` = `-(a*b - c)` and `__vmaddfp(a, c, b)` = `a*c + b` (XDK argument order;
  checked against `__vnmsubfp(estimate, v, one)` in the game).
* `__vcmp*R` write the CR6 field in its `mfcr` position: `0x80` all true, `0x20` none true
  (`__vcmpbfpR`: `0x20` = all in bounds), other bits 0. Matches `XM_CRMASK_CR6TRUE/FALSE`.
* `__vspltis[bhw]` sign-extend a 5-bit immediate. Scale immediates of `__vcf*x`/`__vct*xs` are
  0..31. All immediates may be run-time values (they are constants in the game and fold away).
* `__vmaxfp/__vminfp`: NaN in gives NaN out; `max(+0,-0) = +0`, `min(+0,-0) = -0`.
* `__vctsxs/__vctuxs` truncate and saturate; NaN gives 0. `__vcfux` rounds once.
* `__vpkd3d/__vupkd3d` half floats use the Xenos encoding: exponent 31 is an ordinary binade (no
  inf/NaN), denormals flush to signed zero, overflow saturates to `0x7FFF`; `FLOAT16_4` packs
  round to nearest even, `FLOAT16_2` truncates. Mask/shift insertion follows the XDK table.
* `__dcbz128` zeroes the 128-byte block containing the address, `__dcbz` the 32-byte block
  (Xenon's plain `dcbz` is 32 bytes). `__dcbt` is a prefetch, `__dcbf/__dcbst` do nothing.
* `__fsel(a, b, c)` = `a >= 0 ? b : c` (`-0` selects `b`, NaN selects `c`).
* `__fctiwz` returns a double whose bit pattern is the int32 sign-extended to 64 bits, so
  `__fcfid(__fctiwz(x))` truncates (rwmath `fpu/trig.h`).
* `__load*bytereverse/__store*bytereverse` keep their console meaning "little-endian value in
  memory": on a little-endian host they are plain loads/stores, not swaps
  (`GameTalk SwapLE32` becomes the identity, as its comment requires).
* `__mftb` is monotonic at 49,875,000 ticks/s (`SK8_PPC_TIMEBASE_HZ`), derived from
  `std::chrono::steady_clock`; arbitrary origin.
* `__lwsync` is `std::atomic_thread_fence(acq_rel)`: no instruction on x86 (TSO already gives
  what lwsync gives), a real barrier on ARM.

## Tests

`tests/build_and_run.ps1` builds `vmx_test.cpp` and `api_smoke.cpp` with clang for
x86 `-msse2`, `-msse4.2`, `-mavx2`, scalar, `-O0`; x64 SSE2, `-march=x86-64-v3`, scalar; and
`SK8_VMX_FMA=1` on x86 SSE2 (software fma) and x64 v3 (hardware FMA); `-Msvc` adds cl x86/x64.

* 302 known-answer checks (151 per back-end) written from the PowerPC definitions, including
  the game's own idioms (unaligned float loads, `vec_loadsplatword/ushort`, the lvsl idiom,
  FLOAT16_4 pack/unpack, `__stvewx`).
* Differential tests, SSE against the scalar reference, for every vector intrinsic: 20,000
  randomized cases each (specials: NaN, sNaN, infinities, denormals, +-0, ties, 2^23 / 2^31 /
  2^32 neighbours, saturation limits), every scale immediate, every `__vperm` control value in
  every byte, every `__vsldoi`/`__vrlimi`/`__vpermwi`/`__vpkd3d` immediate, loads and stores at
  every alignment. Bit-exact; the only tolerance is that a NaN result may differ in
  sign/payload. The 25 intrinsics the SSE back-end takes from the reference (listed at the end
  of `vmx128_sse.h`: element loads/stores, `__lvsl/__lvsr`, `__stvlx/__stvrx`, byte/halfword
  shifts and rotates, `__vavg[su]w`, pixel packs, `__vexptefp/__vlogefp`) compare trivially;
  they are covered by the known-answer tests only where the game uses them.
* 26 checks of the scalar helpers (`__dcbz128` extent, `__mftb` rate, ...).
* A checksum over all reference results must be identical on every target (the layer is
  deterministic across x86/x64, SSE level and compiler).

Results (2026-11-18, clang 23.1.0, MSVC 2022 cl; every row: 154 vector intrinsics in 152 groups
compared with 0 failures, known-answer and scalar checks all passed):

| build | flags | back-end | known-answer | reference checksum |
|---|---|---|---:|---|
| x86_sse2 | `-m32 -msse2` | SSE2 | 302 / 302 | B061E040 |
| x86_sse42 | `-m32 -msse4.2` | SSE2 + SSSE3 + SSE4.1 | 302 / 302 | B061E040 |
| x86_avx2 | `-m32 -mavx2` | + AVX2 shifts | 302 / 302 | B061E040 |
| x86_scalar | `-m32 -msse2 -DSK8_VMX_SCALAR=1` | scalar reference | 151 / 151 | B061E040 |
| x86_sse2_O0 | `-m32 -msse2 -O0` | SSE2, unoptimised | 302 / 302 | B061E040 |
| x64_sse2 | `-m64` | SSE2 | 302 / 302 | B061E040 |
| x64_v3 | `-march=x86-64-v3` | AVX2 paths | 302 / 302 | B061E040 |
| x64_scalar | `-m64 -DSK8_VMX_SCALAR=1` | scalar reference | 151 / 151 | B061E040 |
| x86_sse2_fma | `-m32 -msse2 -DSK8_VMX_FMA=1` | SSE2, software fma | 302 / 302 | F28D5A7B |
| x64_v3_fma | `-march=x86-64-v3 -DSK8_VMX_FMA=1` | AVX2 + hardware FMA | 302 / 302 | F28D5A7B |
| msvc_x86 | `cl /O2 /W4` (x86) | SSE2 | 302 / 302 | B061E040 |
| msvc_x64 | `cl /O2 /W4` (x64) | SSE2 | 302 / 302 | B061E040 |

`api_smoke` prints the same checksum (MSVC included) with the SSE and the scalar back-end.

**`xboxmath_test.cpp`** checks `port/xdk_shim/xboxmath.h` (all 49 xboxmath names the game uses, written
from the XDK 5632 `_VMX128_INTRINSICS_` bodies on this layer: the console's polynomials, operation
order and special cases) against the XDK's own portable `_NO_INTRINSICS_` xboxmath, compiled in
`xboxmath_xdkref.cpp` from `source/packages/xenonsdk` inside a namespace (skipped when the `.inl`
files are absent). Sweeps of 40k-320k inputs per function; errors are normalised by the argument's
condition (range reduction, poles of tan, |x| near 1 for asin/acos, cancellation in
TransformCoord). Measured max error vs the XDK reference (FMA=1): sin / cos / SinCos 9.5e-7,
ScalarSinCos 0 (bit-exact), tan 1.1e-6, asin 7.9e-7, acos 9.4e-7, atan 1.2e-7, PowEst <= 7.6e-7
(rel.), reciprocal 0, sqrt 1.7e-7, dot3 / dot4 / MatrixMultiply / RotationX-Z 0, RotationAxis
5.4e-7, TransformCoord 1.6e-7; bounds CR values identical. Known answers cover the console's own
results where they differ from libm or the portable path (sin(-0) = +0, rotation by 0 has -0
entries, PowEst(0,-1) = 0x7FC00000, Reciprocal(+0) = +inf). The result checksum (PowEst excluded:
libm exp2f/log2f) is identical on all 8 FMA=0 builds (2D7D137B) and both FMA=1 builds (90B1B210).

**`byteview_test.cpp`** checks the byte-view audit fixes (below), 1351 checks on every target.

**`dec3n_test.cpp`**: PC packed normals. The converter re-encodes Xbox HEND3N (11:11:10) vertex data as
DEC3N (10:10:10, w = 0); on PC the game reads and writes DEC3N through `sk8/code/render/dec3n_pc.h`
(`PackHenDN3` / `UnpackHenDN3` in renderconversions.h, ropa `ConstraintsSets` `UnpackHenDN3`;
`GetVFormatfromREVormat` and meshDebug take `VERTEXFORMAT_DEC3N`, which a converted descriptor reports, as
`VF_11_11_10`) and through animcmd's `vec_fp_constants_norm_11_11_10`, whose PC fields (0/10/20, 10 bits)
make `vec_converter_11_11_10` (skinning) and `vec_put_11_11_10_quartet` (cloth) produce DEC3N. The test
runs the converter's own `hend3n_to_dec3n` (copied out of its source by the script): decoded DEC3N is the
console's HEND3N decode within half a step (max 9.78e-4 = 0.5/511) for every field value; scalar round
trip within one step with console-style truncation; vector pack / unpack / cloth put equal to the scalar
helpers. Runtime descriptors built with `VERTEXFORMAT_HEND3N` become D3DDECLTYPE_DEC3N on PC
(g_rw4DeclTypes), matching the data.
The scalar builds are a self-check of the reference (it is compared with itself), so their
value is the known-answer tests and the cross-target checksum.


## Audit list: call sites that view a vector as bytes of raw memory

Every vector load/store intrinsic (286 sites) and every `(__vector4*)` / `(XMVECTOR*)` pointer cast (152 sites)
in the game source: 438 sites in 36 files (line numbers in
`<the decomp source as delivered>`). The first 13 files (312 sites) handle
non-float32 data or need a look; the rest are float / int32 and need nothing. "data" is a
classification from the pointer types and the code around the call site, not a proof; rows marked
`32-bit` were not traced further than that. The list is grep-derived (the load/store intrinsics and
pointer casts to `__vector4`/`XMVECTOR`): vectors that reach packed data another way, e.g. `__vector4`
struct members inside asset-file layouts such as the packed vertex formats of
`sk8/code/render/skinning/vectorskinning_sk8vertexformats.h`, are not in it.

| file (under `Source.rewrite/`) | data | load/store intrinsic lines | `(__vector4*)` cast lines | note |
|---|---|---|---|---|
| `packages/animcommandsystem/0.00.01/include/animcmd/vectorstreamutilities.h` | 32-bit / check | - | 114, 126-129, 155-157 | Float matrices and vertex streams through casts: fine if the stream elements are float. |
| `packages/animcommandsystem/0.00.01/include/animcmd/vectorutilities_xenon.h` | ok / check | 95-96, 106-107, 117, 127-129, 138 | 349-350 | Typed element loads (`__lvewx`, `__lvehx`) + `__lvsl` rotate: verified by the known-answer tests. The rotate-then-`__stvewx` stores (127-138) assume 4-byte aligned destinations. |
| `packages/colourcube/dev/source/blend.cpp` | bytes | - | 58, 66, 95-96, 103, 134-136, 143, 176-179, 186, 221-225, 232, 269-274, 281 | 8-bit pixel buffers through `(__vector4*)` casts, fed to the fastblend byte permutes. |
| `packages/colourcube/dev/source/fastblend.h` | bytes | 16, 66-69, 95-97, 113-116 | - | `unsigned char[16]` permute-control and constant tables loaded with `__lvx` (lines 21-45): load with `sk8_vmx_lvx_u8`, or re-declare the tables as words. |
| `packages/imageoperate_base/5.01.00/source/filter/modules/blend/blend.cpp` | bytes / check | 57, 61, 77, 81, 91, 100-101 | 76, 90, 99 | RGBA8 texels. If the kernels treat a texel as one 32-bit word (channel = byte of the word) the raw image is right but the channel order in memory is then the PC one; the `__lvsl/__lvsr` rotations (57, 77, 81, 100, 101) are only whole-texel rotations when the address is 4-byte aligned. |
| `packages/imageoperate_base/5.01.00/source/private_vectorutil.h` | check callers | 39 | - | Generic unaligned load helper (line 39): correct for float/int32 data, callers that pass byte or 16-bit pixel data need the conversion. |
| `packages/rwaudiocore/3.02.00/source/decoders/deceaxma.cpp` | 16-bit + raw | 382-397, 409-416, 565-568, 579-586, 604-605, 612-619, 653, 662-677, 716-731, 734-749, 770-777, 797-812, 815-830 | - | `pSourceShort` loads are int16 PCM (lines 550-680, then `__vupk*sh`/`__vcfsx`): wrap in `sk8_vmx_halves`. The `pSource` block copy (382-400) only moves raw bytes and the `pDest*` stores are float: fine. |
| `packages/rwphysics_base/5.01.00/include/cmn/rw/collision/clusteredmesh.h` | 16-bit + 32-bit | 281-283, 288, 296-297, 300, 326-327, 334-336, 339-341, 372, 378-380, 383-385, 430-431, 438-441, 444-447, 483, 489-492, 495-498 | - | `Vertex16` loads (uint16 x,y,z, then `__vmrghh(zero, v)`) need `sk8_vmx_halves` and are at 2-byte-aligned addresses (6-byte stride), so the lvlx/lvrx pair must stay paired. `Vertex32`, offsets and granularity are 32-bit: fine. |
| `packages/vp6/2.01.00/source/decode/cmn/quantize.c` | 16-bit | - | 368-370, 372-374 | int16 dequant tables through `(__vector4*)` casts, read with `__vupkhsh/__vupklsh`. C file: compile as C++. |
| `packages/vp6/2.01.00/source/decode/xenon/xenonfilter.inl` | bytes + 16-bit | 41 | 142, 157-158, 271, 282-283, 287-288, 433, 448-449, 557, 571-572 | uint8 pixels (unaligned load macro, line 41) and int16 filter taps via casts. |
| `packages/vp6/2.01.00/source/decode/xenon/xenonidct.inl` | 16-bit | - | 118-120, 195-196, 322-324, 562-564, 593-594, 643-645, 810, 816 | int16 coefficient / constant tables through `(__vector4*)` casts. |
| `packages/vp6/2.01.00/source/decode/xenon/xenonreconstruct.inl` | bytes + 16-bit | 31, 43-44, 46-47, 56-57, 59-60, 62-63, 65-66 | 231, 482, 976, 1166, 1592-1593, 1829-1830 | uint8 pixel rows (`__lvlx(RefPtr)` + `vPerm_UI8UI16`, `__vpkshus` + `__stvewx` pairs) and int16 coefficient blocks via `(__vector4*)` casts. |
| `sk8/code/anim/animcmd/extractpacked.cpp` | bytes | 327-328 | 371-375 | `VEC_LOAD_UNALIGNED` (line 327) reads the SQT records (LE f32 / u32 words and int16 translations after conversion, at 2 mod 4 addresses) with the lvx+lvsl idiom: **done**, PC uses `sk8_vmx_loadu_raw(ptr)` (not `sk8_vmx_loadu_u8`, which expects big-endian bytes) and `__vupkhsh(sk8_vmx_halves(t))` for translations (abin contract, DECISIONS.md). Line 328 uses `__lvsl` on a number (not memory): fine. The casts (371-375) are float tables. |
| `packages/renderengine_base/1.01.04/include/xbox2/renderengine/drvvertexiterator.h` | 32-bit | 125-126, 142-144, 176-179 | - | `__stvewx` of float elements to `float*`: the element index follows the address, as on the console. |
| `packages/rwaudiocore/3.02.00/source/cmn/compressorlimiter1process.cpp` | 32-bit | 103, 105, 171-178 | - | float / int32 data: no change needed. |
| `packages/rwaudiocore/3.02.00/source/plugins/gainfaderprocess.cpp` | 32-bit | - | 121, 124 | float / int32 data: no change needed. |
| `packages/rwaudiocore/3.02.00/source/plugins/timestretchprocess.cpp` | 32-bit | 330-345 | - | float / int32 data: no change needed. |
| `packages/rwmath/1.04.00/include/rw/math/vpu/detail/xbox2/vector_intrinsic_operation_macros.h` | 32-bit | 134, 176, 279, 321 | - | Float loads/stores. |
| `packages/rwphysics_base/5.01.00/include/native/xbox2/rw/physics/rigidbodymethods.h` | 32-bit | - | 43, 46 | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/collision/core/volume/rwcbox.cpp` | 32-bit | 1126-1129, 1186-1189 | - | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/collision/core/volume/rwccapsule.cpp` | 32-bit | 101-102, 128-129 | - | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/collision/core/volume/rwcsphere.cpp` | 32-bit | 121, 142, 383, 385 | - | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/collision/core/volume/rwctriangle.cpp` | 32-bit | 120, 146 | - | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/private_contactjacobian.hpp` | 32-bit | - | 22 | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/private_drivejacobian.hpp` | 32-bit | - | 22 | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/private_jointjacobian.hpp` | 32-bit | - | 22 | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpanubis.cpp` | 32-bit | - | 21 | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpcontactbatchcompiler.cpp` | 32-bit | - | 31 | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpcontactjacobian.cpp` | 32-bit | - | 26 | float / int32 data: no change needed. |
| `packages/rwphysics_base/5.01.00/source/physics/core/solver/host/xbox2/rwpjointjacobian.cpp` | 32-bit | - | 217-218 | float / int32 data: no change needed. |
| `packages/scaffold/dev/scaffold/core/math/Trig.cpp` | 32-bit | - | 210, 276, 321-324, 336, 353-354, 383-386, 441-444, 456, 473-474, 523-526, 590-592, 633-634, 639-642, 680-682, 707-708, 713-716 | float / int32 data: no change needed. |
| `sk8/code/render/frustum.cpp` | 32-bit | 94-99 | - | float / int32 data: no change needed. |
| `sk8/code/render/rpostfx/rwgpfxhelper.cpp` | 32-bit | 354-355 | - | float / int32 data: no change needed. |
| `sk8/code/render/skinning/skinning.cpp` | 32-bit | - | 200, 206 | float / int32 data: no change needed. |
| `sk8/code/render/skinning/vectorskinning_sk8vertexformats.h` | 32-bit | - | 256 | float / int32 data: no change needed. |
| `sk8/code/ropa/ConstraintsSets.cpp` | 32-bit | - | 364-365, 681-682 | float / int32 data: no change needed. |

Unions that overlay a vector with byte / 16-bit arrays (same caveat: array index *k* is logical
byte `k^3` / logical halfword `k^1`):

* `packages/imageoperate_base/5.01.00/source/filter/modules/dxtcompress/dxtcommon.cpp:108`
  `IndexLookupTable { unsigned char array[16]; __vector4 newIndices; }` (a `__vperm` control built
  bytewise).
* `packages/imageoperate_base/5.01.00/include/cmn/rw/graphics/imageoperate/psdmeta.h:473`.
* `packages/rwmath/1.04.00/include/rw/math/vpu/detail/vector_intrinsic_operation_inline.h:57-60`
  `VectorIntrinsicUnion::scalarUShort[8] / scalarShort[8] / scalarUChar[16] / scalarChar[16]`;
  the `scalarUInt[4]`/float views are fine. rwmath's permute constants are written as words
  (`0x00010203` ...), which is exactly what the model expects.

### Audit results (2026-11-18)

Every site was decided from the data's PC memory layout: little-endian, each converted value
swapped in its own width (port/converter/README.md; vertex elements by their swap unit,
docs/design_render_pc.md 2.3), runtime textures in the PC formats of design_render_pc.md 2.2. Fixes
keep the Xbox code under `#if defined(EA_PLATFORM_XENON)`. Helpers added to `vmx128.h`:
`SK8_VMX_BYTES_INIT(b0..b15)` / `SK8_VMX_HALVES_INIT(h0..h7)` (byte / halfword tables read back as a
vector: list the console order, the macro stores each word reversed) and `SK8_VMX_BYTE_INDEX(j)` /
`SK8_VMX_HALF_INDEX(h)` (single elements written through a byte / short pointer).
`tests/byteview_test.cpp` checks each fix against a scalar model of the console (game header
included where it stands alone, otherwise the call site's exact idiom).

| file | fixed | confirmed OK | deferred / skipped |
|---|---|---|---|
| colourcube `fastblend.h` (+ `blend.cpp` casts) | 11 permute tables (`SK8_VMX_BYTES_INIT`); source vectors byte-converted in `VMXUnpack` / `VMXCopy` (`.rgb` files are byte streams, copied unchanged) | destination stores: raw word image = PC A8R8G8B8 (B,G,R,A); zero / 0xff tables; `blend.cpp` pointer casts | dst rows must be 16-byte aligned (`movaps`): the PC `Texture3D::Lock` pitch (renderengine lane) |
| imageoperate `blend.cpp` | 6 file tables + the ignore-alpha table | texel loads / stores (texel = one word 0xAARRGGBB); `__lvsl/__lvsr` rotations (whole texels: base asserted 4-aligned) | - |
| imageoperate `private_vectorutil.h` | - | `LoadUnaligned` = raw image at any alignment (the lvlx/lvrx pair) | - |
| imageoperate `dxtcommon.cpp` | 7 `IndexLookupTable`s; alpha-index byte writes (`SK8_VMX_BYTE_INDEX`) | row loads, unpack (`__vupk*sb` of word texels), `BYTE_SWAP` / int tables (words), packed indices read as words | - |
| imageoperate `argb_inl.h` (found by the audit) | `ArgbMembers<uchar,uint>`: PC uses B,G,R,A members so `mUIntData` = 0xAARRGGBB, which the pixel movers and the VMX kernels assume | - | - |
| rwphysics `clusteredmesh.h` | `Vertex16` (3 functions, 8 sites): `sk8_vmx_halves` before `__vmrghh` | `Vertex32`, cluster offsets, granularity (32-bit); lvlx/lvrx pairs stay paired | - |
| sk8 `extractpacked.cpp` | `VEC_LOAD_UNALIGNED` = `sk8_vmx_loadu_raw` (records at 2 mod 4); 3 int16 translation unpacks | packed rotation word and float fields (words); `VEC_SPLAT_MASK` (`__lvsl` of a number); float tables | relies on the abin converter contract (DECISIONS.md, abin rows) |
| vp6 `quantize.c` | 2 int16 table loads (`sk8_vmx_halves`) | float stores | - |
| animcmd `vectorstreamutilities.h` | `vec_put_half4_quartet` (half4 vertex elements, swap unit 2) | float4 / 11:11:10 puts (words); matrix / stream casts (float) | - |
| ropa `Effect.cpp` (found by the audit) | `vec_put_short4_clamped_quartet` (SHORT4N vertex elements) | - | - |
| animcmd `vectorutilities_xenon.h` | - | typed element loads + lvsl rotate (`vec_loadsplatword/ushort`), `vec_put_word/dword` (4/8-aligned) | - |
| scaffold `Trig.cpp` | - | float tables only | - |
| rwaudiocore `deceaxma.cpp` | - | - | **skipped: excluded from the PC build** (hardware XMA decoder, `cmake/excluded_sources.tsv`) |
| vp6 `decode/xenon/*.inl` (3 files) | - | - | **skipped: excluded** (`decode/cmn` is the portable decoder) |

Skinning and morph vertex data (checked 2026-11-18): `vertex_quartet_sk8character` loads the 32-byte
skate character vertex as words. Its positions (SHORT4N / FLOAT16_4, little-endian 16-bit elements on
PC) arrive with the halves of each word swapped, so the PC branch applies `sk8_vmx_halves` to the two
position words after `load` and before `store`; `vec_converter_normfixed` / `vec_converter_half` then see
the console order. DEC3N normals, UBYTE4 bone indices / weights (word values, 4-byte swap unit) and the
copied SHORT2N uv need nothing. The scalar `UnpackShort4N` (renderconversions.h, used by morphs and
meshDebug) read y / z / w from a 64-bit view: PC reads the four shorts in element order, as does the
SHORT4N w in `GetUncompressedVector`; `PackShort4N` and the FLOAT16_4 paths already index elements.
`tests/skinning_test.cpp` runs both quartet variants on 1024 vertices of a real converted CAC arm mesh
(`tests/data/skinning_cac_arm_0x00000d2303e38744.bin`, extracted from `<converted PC data>` by
`tests/skinning_fixture_gen.cpp`, which links the converter library): positions bit-exact against a
scalar decode, normals = DEC3N, weights in word order, store round trip; without the fix it fails.

Related: `__dcbz`/`__dcbz128` zero memory ahead of a write pointer (21 call sites, e.g.
`deceaxma.cpp:552/645`, `vmxposeops.h:193`); the buffers must keep the console's 128-byte
layout or the calls must go (`SK8_PPC_DCBZ=0` to test).

## Known deviations from the console

* **Estimates are exact.** `__vrefp`, `__vrsqrtefp`, `__frsqrte`, `__fres` return the correctly
  rounded quotient (rsqrt: `1/sqrt(x)`, two roundings) instead of the hardware's low-precision
  estimate. Deterministic across CPUs, not bit-identical to the 360.
* **FMA.** With the default `SK8_VMX_FMA=0`, `__vmaddfp/__vnmsubfp` round twice; the console
  rounds once. `SK8_VMX_FMA=1` restores single rounding.
* **Dot products.** `__vmsum3fp/__vmsum4fp` sum unfused products left to right. The console's
  internal precision / summation order is not documented; low bits may differ.
* **Denormals.** VMX128 runs in non-Java mode (denormals flushed to zero). This layer neither
  flushes nor touches MXCSR; vector code sees IEEE denormals. Setting FTZ/DAZ is a decision
  for the thread owner, not the header.
* **NaN.** A NaN generated by an invalid operation is the host default (x86 `0xFFC00000`, console
  `0x7FC00000`); `__vnmsubfp` flips the sign of a NaN result. NaN-ness itself always matches.
* **Rounding mode.** `__vrfin` (SSE2 path), `__vcfsx/__vcfux`, `__fctiw` assume the default
  round-to-nearest MXCSR / fenv mode.
* **`__vexptefp/__vlogefp`** call libm `exp2f/log2f` (not bit-reproducible across C libraries;
  unused by the game).
* **`__vpkd3d/__vupkd3d`**: only `VPACK_FLOAT16_4` (the one format the game uses) is vectorised;
  its rounding and denormal rules, and the `D3DCOLOR`, `NORMSHORT2/4`, `NORMPACKED32`,
  `FLOAT16_2` formats, follow the behaviour documented by the Xenia / ReXGlue recompilers and
  are not verified against hardware here; `NORMPACKED64` is not implemented.
* **`__vsl/__vsr`** take the count from the last byte of VRB (the architecture leaves other
  cases undefined); **element loads** (`__lvewx` ...) zero the other elements (undefined on the
  console).
* **`__lvlx/__lvrx/__stvlx/__stvrx`** at addresses that are not 4-byte aligned: raw image, not the
  console's logical-byte result (see the model).
* `__emit` ignores unknown opcodes.

## Adding the NEON back-end

Add `ppc/vmx128_neon.h` with `namespace sk8vmx_neon` implementing the same function names (take
anything not worth vectorising from the reference with `using sk8vmx_ref::name;`, as
`vmx128_sse.h` does), select it in `vmx128.h` next to the SSE branch, and add the target to
`build_and_run.ps1`. The tests need no change: they compare whatever back-end is selected
against the reference.

NEON reference for the later Android port: the user's AASkate Blender add-on (`Tools\AASkate Blender
Addon\external`, read-only, EA copyright headers to be kept when adapting) carries EA rwmath 1.18
with `vpu/detail/neon` and `vpl/detail/neon` (ARM NEON) besides `x86` (SSE), `cross` / `simulated`
and `xbox2`. It is a model for EA's own VMX -> NEON idioms when writing `vmx128_neon.h`. It cannot
replace that back-end: the game uses `__vector4` and the VMX intrinsics directly (2716 uses), so the
compat layer needs NEON whatever rwmath detail is used.

## rwmath: xbox2 detail on this layer vs EA's rwmath 1.18 x86 detail (evaluated 2026-11-18)

Skate ships rwmath 1.04 with only the `xbox2` platform detail; the PC build compiles it unchanged on
this layer. EA's rwmath 1.18 (same reference) has an SSE `x86` detail. Findings:

* **API.** The platform interface is the `RW_MATH_VPU_*` macro set plus `vector_intrinsic.h`. 1.04's
  xbox2 detail defines 195 macros; 1.18's x86 has 212 and covers all public ones except
  `GetHalves`, `GetSqrt2s`, `Not_R`, `Or_R`, plus 1.04's VMX-level `RWMATH_VPU_DETAIL_Vec*`
  primitives (`VecMadd`, `VecPerm`, `VecSplatS32`, `VecMergeH/L`, `VecRe`, ... 26 names) that 1.04's
  generic `quaternion_operation_inline.h` and `scalar_operation_inline.h` call, and 1.04's four
  extra xbox2 files (matrix33 / matrix44affine platform ops, trig via xboxmath). A twin is possible
  but needs those written on SSE. The blocker is the type: 1.18 x86 has
  `VectorIntrinsic = __m128`, and 15 game / package files pass rwmath `.mV` straight into VMX
  intrinsics (rwphysics xbox2 solver, rigidbodymethods.h, drvvertexiterator.h, dxtcommon.cpp,
  frustum.cpp, Trig.cpp ...), so `.mV` must stay `__vector4` (or every such site converts).
* **Numerics** (`tests/rwmath118/`: the same harness built against both, 200,000 random cases,
  i686 AVX2+FMA, compat `SK8_VMX_FMA=1`): bit-identical results 74.5% Normalize, 65% NormalizeFast,
  69% Dot, 40% Cross, 62% Magnitude, 73% quaternion Normalize, 8% quaternion Mult, 20% NLerp, 21%
  Matrix44FromQuaternionTranslation, 0.1% Matrix44 Mult, 13% TransformPoint, 0.2% Inverse; largest
  difference 1.8e-7 (normalise) to 8.3e-6 (TransformPoint, relative to max(1,|x|)). Distance to
  exact (double) is the same order for both (Normalize 1.3e-7 vs 1.6e-7, Cross 3.8e-6 vs 7.3e-6).
  Causes: 1.18 x86 multiplies then adds (`_mm_add_ps(_mm_mul_ps())`, two roundings; the console's
  `vmaddfp` is fused, which this layer reproduces with FMA=1), uses `_mm_rcp_ps` / `_mm_rsqrt_ps`
  (12-bit, the tables differ between Intel and AMD: results depend on the CPU unless
  `RW_MATH_NO_NONDETERMINISTIC_SSE_INTRINSICS`) with its own Newton steps, and sums dot products in
  its own shuffle order. So the x86 detail does not reproduce the console; this layer follows the
  console's instruction sequence (remaining deviation: exact instead of hardware estimates).
* **Speed** (same harness): normalise + cross loop 19.7 ns (this layer) vs 16.4 ns (1.18 x86),
  Matrix44 multiply 4.7 vs 4.1 ns: 1.18 is 13-17% faster in these micro-loops.
* **Recommendation:** ship the xbox2 detail on this layer (console operation order, fused madd,
  identical on every x86 CPU); do not switch the build. Use 1.18's x86 code as a source of SSE
  idioms for hot spots of the compat back-end, and its `neon` detail as the model for
  `vmx128_neon.h`.
