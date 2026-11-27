// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Defines Xbox2 host-specific types and macros: the RenderWare sized integer and real typedefs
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

#pragma warning(push, 0)
#include <xtl.h>

#include <ppcintrinsics.h>
#include <xlocinfo.h>
#pragma warning(pop)

#define rwHOST_XBOX2    1

#define rwHOST_ENDIAN (rwBIENDIAN)

#define rwHOST_POINTERSIZE 4

#define rwHOST_SIZETSIZE 4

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
typedef RwUInt32         RwSizet;
typedef RwUInt32         RwHostPointer;     // deprecated
typedef RwUInt32         RwHostPtr;

namespace rw
{
    /// An address held as an integer, for pointer arithmetic (pointers are 32 bits on the host).
    typedef unsigned int HostPtr;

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

#define RWUINT64CONST(x) (x##ui64)

#define RWINT64CONST(x) (x##i64)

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
