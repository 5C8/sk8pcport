// sk3_fpu.h -- scalar floating point as the Xbox 360 FPU did it (both builds).
//
// Fused ops: the binary's fmadds/fmsubs/fnmadds/fnmsubs round once. Write them with these
// macros wherever the listing shows them; a plain `a * b + c` means a separate fmuls + fadds
// (all decomp builds use -ffp-contract=off, so the compiler never fuses behind our back).
//
//   SK3_FMADDS(a, b, c)   a*b + c        fmadds    single result
//   SK3_FMSUBS(a, b, c)   a*b - c        fmsubs
//   SK3_FNMADDS(a, b, c)  -(a*b + c)     fnmadds
//   SK3_FNMSUBS(a, b, c)  -(a*b - c)     fnmsubs   (= c - a*b, except the sign of a zero)
//   SK3_FMADD / SK3_FMSUB / SK3_FNMADD / SK3_FNMSUB   the double forms (fmadd ...)
//
// The single forms are evaluated exactly as the recompiler lowers them:
//   float(fma(double(a), double(b), double(c)))
// The double fma of float inputs is exact before the final rounding except for the add, so
// this equals a true single-precision fma except in double-rounding corner cases -- the console
// itself computes fmadds in double and rounds once to single (frsp semantics), which is what
// this expression does. Do not replace it with fmaf().
//
// Estimates: fres / frsqrte (and the VMX vrefp / vrsqrtefp in the guest vector layer).
//   SK3_FRES(x)      fres     -- the recompiler lowers it as 1.0f / x (exact); written through
//                                the helper so a port can choose the console's estimate
//   SK3_FRSQRTE(x)   frsqrte  -- the recompiler: 1.0 / sqrt(x) in double
// Check the actual lowering in sk83_na_m/generated for each estimate op you use; see
// verify/README.md "Numeric lowering".
#pragma once

#include <math.h>

#if defined(SK3_GUEST)
#include <cmath>
#define SK3_FMA_D_(a, b, c) std::fma((double)(a), (double)(b), (double)(c))
#else
// native: libm fma (correctly rounded on every host; hardware FMA when the TU is built with it)
#define SK3_FMA_D_(a, b, c) fma((double)(a), (double)(b), (double)(c))
#endif

#define SK3_FMADDS(a, b, c) ((float)SK3_FMA_D_((a), (b), (c)))
#define SK3_FMSUBS(a, b, c) ((float)SK3_FMA_D_((a), (b), -(double)(c)))
#define SK3_FNMADDS(a, b, c) ((float)-SK3_FMA_D_((a), (b), (c)))
#define SK3_FNMSUBS(a, b, c) ((float)-SK3_FMA_D_((a), (b), -(double)(c)))

#define SK3_FMADD(a, b, c) (SK3_FMA_D_((a), (b), (c)))
#define SK3_FMSUB(a, b, c) (SK3_FMA_D_((a), (b), -(double)(c)))
#define SK3_FNMADD(a, b, c) (-SK3_FMA_D_((a), (b), (c)))
#define SK3_FNMSUB(a, b, c) (-SK3_FMA_D_((a), (b), -(double)(c)))

// fres: single-precision reciprocal estimate (recompiler: exact 1/x)
static inline float Sk3Fres(float x) { return 1.0f / x; }
// frsqrte: reciprocal square root estimate (recompiler: 1/sqrt in double; the result is a double
// in the register -- round with (float) only where the binary does frsp / stfs)
static inline double Sk3Frsqrte(double x) { return 1.0 / sqrt(x); }
#define SK3_FRES(x) Sk3Fres((float)(x))
#define SK3_FRSQRTE(x) Sk3Frsqrte((double)(x))

// fsel: a >= 0 ? b : c (a NaN selects c), as the instruction
static inline double Sk3Fsel(double a, double b, double c) { return a >= 0.0 ? b : c; }
#define SK3_FSEL(a, b, c) Sk3Fsel((double)(a), (double)(b), (double)(c))
