// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fixed-size integer and boolean type names of the On2 VP6 codec (vp6decode / vp6encode).
/// The vp6 libraries shipped without debug info, so this header was rebuilt: the PDBs resolve typedefs to their
/// base types, so the alias names below are not attested by this binary; they are the On2 codec names (as in On2's
/// VP3.2 type_aliases.h), and each one maps to the base type the Skate 1 and Skate 2 PDBs show for VP6 members.
/// Skate 2's vp6 2.02.01 type_aliases.h included EABase (its file lists name eabase.h right after this header).

#ifndef VP6_TYPE_ALIASES_H
#define VP6_TYPE_ALIASES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"

// The same typedefs as the Xbox SDK's winnt.h/basetsd.h, so both may be visible in one translation unit.
typedef signed char INT8;
typedef signed short INT16;
typedef signed int INT32;
typedef __int64 INT64;
typedef unsigned char UINT8;
typedef unsigned short UINT16;
typedef unsigned int UINT32;
typedef unsigned __int64 UINT64;
typedef int BOOL;

#ifndef FALSE
    #define FALSE 0
#endif

#ifndef TRUE
    #define TRUE 1
#endif

#endif // VP6_TYPE_ALIASES_H
