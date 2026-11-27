// ppcintrinsics.h - drop-in replacement for the Xbox 360 XDK <ppcintrinsics.h> on x86 / x64
// (and, later, ARM64). Put port/compat/ppc on the include path ahead of the XDK.
//
//   vmx128.h      __vector4 and every __v* / __lv* / __stv* intrinsic. READ ITS HEADER COMMENT:
//                 it defines the element / byte-order model the whole port depends on.
//   ppc_scalar.h  __dcbt, __dcbz128, __lwsync, __fsel, __mftb, _CountLeadingZeros, ...
//
// Policy macros (define before including, identically in every translation unit):
//   SK8_VMX_SCALAR=1       portable scalar reference back-end instead of SSE
//   SK8_VMX_FMA=1          fused __vmaddfp/__vnmsubfp (default 0: multiply then add)
//   SK8_PPC_DCBZ=0         make __dcbz/__dcbz128 no-ops
//   SK8_PPC_LWSYNC_FULL=1  make __lwsync a full barrier
//
// Not provided (unused by the game): the load/store-with-update forms (__loadbyteupdate ...),
// __VMXGetReg/__VMXSetReg, __IsIntConst. See README.md.
#ifndef SK8_PPC_PPCINTRINSICS_H
#define SK8_PPC_PPCINTRINSICS_H

#include "vmx128.h"
#include "ppc_scalar.h"

#endif // SK8_PPC_PPCINTRINSICS_H
