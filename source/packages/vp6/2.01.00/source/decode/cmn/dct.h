// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 forward and inverse DCT functions (idctpart.c, fdct.c).
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it
/// (source\decode\cmn\dct.h, listed by exactly idctpart.cpp, fdct.cpp and CSystemDependant.cpp, the module that
/// installs the transforms), so it declares the transforms; its exact contents are UNPROVEN.

#ifndef VP6_DCT_H
#define VP6_DCT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

// idctpart.c: inverse DCTs of a quantized block (all coefficients, the first 10, the DC only).
void IDctSlow(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData);
void IDct10(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData);
void IDct1(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData);

// fdct.c: forward DCT of an 8x8 block of differences.
void fdct_short_C_orig(INT16 *InputData, INT16 *OutputData);
void fdct_short_C(INT16 *DCTDataBuffer, INT16 *DCT_codes);

#endif // VP6_DCT_H
