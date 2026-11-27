// (c) Electronic Arts. All Rights Reserved.

/// \file
/// C99 sized integer types for the trap2 socket layer (VC++ of this generation has no <stdint.h>).
///
/// The trap2 library shipped without debug info, so this header was rebuilt: Skate 2's PDB names it in the
/// file lists of rwsockets.cpp, rwhostsockets.cpp and TestAPIComm.cpp; the binary's assert texts use
/// intptr_t (rwhostsockets.cpp). The typedefs are the usual C99 set (reconstruction).

#ifndef TRAP2_STDINT_H
#define TRAP2_STDINT_H

#if defined _MSC_VER
    #pragma once
#endif

#if !defined(_STDINT) && !defined(_STDINT_H) && !defined(INT8_MIN)

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef signed short int16_t;
typedef unsigned short uint16_t;
typedef signed int int32_t;
typedef unsigned int uint32_t;
typedef signed __int64 int64_t;
typedef unsigned __int64 uint64_t;
typedef signed int intptr_t;
typedef unsigned int uintptr_t;

#endif

#endif // TRAP2_STDINT_H
