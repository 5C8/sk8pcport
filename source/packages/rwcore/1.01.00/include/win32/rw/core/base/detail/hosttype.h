// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Defines Win32 host-specific types and macros: the RenderWare sized integer and real typedefs
/// (RwInt32, RwBool, ...) and the host's alignment, inline and restrict keywords.
///
/// Recreated (files1): the PDB names it in the file lists of 66 modules (AnimCommandSystem_lib.obj,
/// asset_lib.obj, ...), but no function or line record of the binary comes from it. Contents follow
/// rwcore 1.04.02 (Extra AE Stuff\Code\fifa\systems\extern\rwcore\1.04.02\include\xbox2\rw\core\base\detail\hosttype.h);
/// the Rw* typedefs are checked against the Skate 1 PDB types (game160: RwInt8 char, RwUInt8, RwInt16,
/// RwUInt16, RwInt32 int, RwUInt32, RwBool unsigned int, RwReal32 float, RwReal64, RwInt64, RwUInt64,
/// RwSizet, RwHostPointer and RwHostPtr unsigned int). game171: rw::HostPtr, rw::uint128_t, rw::int128_t,
/// RwUInt128 and RwInt128 moved here from rw/core/base/ostypes.h, which includes this header after
/// targtype.h as the reference does.

#ifndef RW_HOSTTYPE_H
#define RW_HOSTTYPE_H

#if defined _MSC_VER
    #pragma once
#endif

// Windows host (x86 / x64, little-endian). The xbox2 twin includes <xtl.h>, <ppcintrinsics.h> and
// <xlocinfo.h> here and much of the code relies on getting the Win32 names and the PowerPC
// intrinsics through this header, so the PC shims of the same names are included (port/xdk_shim,
// port/compat/ppc).
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <xtl.h>

#include <ppcintrinsics.h>

#ifndef rwHOST_WIN32
#define rwHOST_WIN32    1
#endif

#define rwHOST_ENDIAN (rwLIENDIAN)

#if defined(_WIN64)
#define rwHOST_POINTERSIZE 8
#define rwHOST_SIZETSIZE 8
#else
#define rwHOST_POINTERSIZE 4
#define rwHOST_SIZETSIZE 4
#endif

#define RWALIGN(O, A) __declspec(align(A)) O

#define RWINLINE  __inline

#define RWRESTRICT  __restrict

#define atoi64(expr) _atoi64(expr)

typedef char             RwInt8; /* signed */
typedef unsigned char    RwUInt8;
typedef signed short     RwInt16;
typedef unsigned short   RwUInt16;
typedef signed int       RwInt32;
typedef unsigned int     RwUInt32;
typedef RwUInt32         RwBool;
typedef float            RwReal32;
typedef double           RwReal64;
typedef __int64          RwInt64;
typedef unsigned __int64 RwUInt64;
typedef size_t           RwSizet;
typedef uintptr_t        RwHostPointer;     // deprecated
typedef uintptr_t        RwHostPtr;

namespace rw
{
    /// An address held as an integer, for pointer arithmetic (the host's pointer width).
    typedef uintptr_t HostPtr;

    // We'll do it with structures (can't do maths on these, but OK for allocation):
    struct uint128_t
    {
        unsigned __int64 low;
        unsigned __int64 high;
    };

    struct int128_t
    {
        unsigned __int64 low;
        __int64 high;
    };
}

#define rwHOST_SPECIALIZE_SIZET_TRAITS (0)

#define RWUINT64CONST(x) (x##ULL)

#define RWINT64CONST(x) (x##LL)

#define RWZERO64 ((RwUInt64)0)

#define rwHOST_MAX_NATIVE_BITS 64

typedef rw::uint128_t RwUInt128;

typedef rw::int128_t RwInt128;

#define RWZERO128 { RWZERO64, RWZERO64 }

#define RwMake128_64(R, MSP, LSP) \
do                                \
{                                 \
    (R).low = (LSP);              \
    (R).high = (MSP);             \
}                                 \
while(0)

#define RwMake128_32(R, MSP, HMP, LMP, LSP) \
do                                                                                                    \
{                                                                                                     \
    (R).low = (unsigned __int64)(unsigned int)(LSP) | ((unsigned __int64)(unsigned int)(LMP) << 32);  \
    (R).high = (unsigned __int64)(unsigned int)(HMP) | ((unsigned __int64)(unsigned int)(MSP) << 32); \
}                                                                                                     \
while (0)

#endif // RW_HOSTTYPE_H
