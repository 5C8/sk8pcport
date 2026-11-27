// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's rate control helpers (misc_common.c): bits-per-macroblock estimates and their correction, and
/// the choice of the quantizer for a target frame size.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it
/// (source\decode\cmn\misc_common.h, listed by encode.cpp, encodembs.cpp, vfwcomp.cpp and vfwcomp_if.cpp);
/// parameter names are Skate 2's, the contents an inference (UNPROVEN).

#ifndef VP6_MISC_COMMON_H
#define VP6_MISC_COMMON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "compdll.h"

extern unsigned char FixedQKfBoostTable[64];

double GetEstimatedBpb(CP_INSTANCE *cpi, UINT32 TargetQIndex);
void UpdateBpbCorrectionFactor2(CP_INSTANCE *cpi, UINT32 FrameSize);
void UpdateBpbCorrectionFactor(CP_INSTANCE *cpi, UINT32 FrameSize);
void ClampAndUpdateQ(CP_INSTANCE *cpi, UINT32 QIndex);
void RegulateQ(CP_INSTANCE *cpi, int TargetBits);
void ConfigureQuality(CP_INSTANCE *cpi, UINT32 QualityValue);

#endif // VP6_MISC_COMMON_H
