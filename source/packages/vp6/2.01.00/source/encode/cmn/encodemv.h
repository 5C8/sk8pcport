// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's motion vector coding (encodemv.c): coding a vector, the vector probabilities and their
/// update in the frame header, and the vector cost estimates.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it
/// (source\encode\cmn\encodemv.h, listed by encode.cpp, encodemode.cpp and PackVideo.cpp);
/// parameter names are Skate 2's, the contents an inference (UNPROVEN).

#ifndef VP6_ENCODEMV_H
#define VP6_ENCODEMV_H

#if defined _MSC_VER
    #pragma once
#endif

#include "../../decode/cmn/compdll.h"

void encodeMotionVectorComponent(CP_INSTANCE *cpi, int i, int Vector, int MvOffset);
void encodeMotionVector(CP_INSTANCE *cpi, int MVectorX, int MVectorY, CODING_MODE Mode);
void CalculateMvNodeProbabilities(CP_INSTANCE *cpi);
void BuildandPackMvTree(CP_INSTANCE *cpi);
void BuildandPackMvTree2(CP_INSTANCE *cpi);
void BuildMVCostEstimates(CP_INSTANCE *cpi);

#endif // VP6_ENCODEMV_H
