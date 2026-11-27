// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's macroblock mode coding (encodemode.c): coding a mode against the last one, the mode
/// probabilities and their update in the frame header, and the mode cost estimates.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it
/// (source\encode\cmn\encodemode.h, listed by encode.cpp, PackVideo.cpp and PickModes.cpp);
/// parameter names are Skate 2's, the contents an inference (UNPROVEN).

#ifndef VP6_ENCODEMODE_H
#define VP6_ENCODEMODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "../../decode/cmn/compdll.h"

void encodeBlockMode(CP_INSTANCE *cpi, CODING_MODE mode);
void encodeMode(CP_INSTANCE *cpi, CODING_MODE lastmode, CODING_MODE mode, UINT32 type);
void encodeModeTest(CP_INSTANCE *cpi, CODING_MODE lastmode, CODING_MODE mode, UINT32 type);
void encodeModeDiff(CP_INSTANCE *cpi, int diff);
int estimateModeDiffCost(int diff);
void UpdateModeProbs(CP_INSTANCE *cpi);
void encodeModeAndMotionVector(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol);
UINT32 VP6_EstimateCost(BOOL_CODER *bc, _huffnode *hn, int value, int length);
UINT32 modeCost(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol, CODING_MODE mode);
UINT32 blockModeCost(CP_INSTANCE *cpi, UINT32 i, UINT32 j, CODING_MODE mode);
void BuildModeCostEstimates(CP_INSTANCE *cpi);

#endif // VP6_ENCODEMODE_H
