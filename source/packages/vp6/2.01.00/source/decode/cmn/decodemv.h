// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 motion vector entropy decoder setup of decodemv.c: its default and update probability tables and
/// VP6_ConfigureMvEntropyDecoder.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (vp6 2.02.01
/// decodembs.cpp and decodemode.cpp include it); its contents are decodemv.c's data and functions (map, decodemv.obj),
/// array sizes from the map's symbol spacing; also the constants and declarations of decodemv.inl (sdk28; that
/// they were here is UNPROVEN).

#ifndef VP6_DECODEMV_H
#define VP6_DECODEMV_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

#include "codec_common.h"

struct PB_INSTANCE;

/// Candidate positions of VP6_FindNearestandNextNearest below this index are the macroblocks right next to the
/// current one; only a nearest vector found there predicts a coded vector.
#define MAX_NEAREST_ADJ_INDEX   2

/// Mode contexts VP6_FindNearestandNextNearest returns (the first index of PB_INSTANCE::probModeSame and probMode):
/// which candidate vectors the neighborhood has. The names are reconstructions.
#define MODE_CONTEXT_NEAREST_AND_NEAR   0
#define MODE_CONTEXT_NO_NEAREST         1
#define MODE_CONTEXT_NEAREST_ONLY       2

/// Reference frames (VP6_Mode2Frame): the previous frame and the golden frame.
#define VP6_PREVIOUS_FRAME      1
#define VP6_GOLDEN_FRAME        2

/// Probabilities that the frame header updates a motion vector probability, per component (x, y).
extern const unsigned char VP6_MvUpdateProbs[2][17];
/// Key frame defaults of PB_INSTANCE::MvShortProbs, MvSizeProbs, IsMvShortProb and MvSignProbs.
extern const unsigned char DefaultMvShortProbs[2][7];
extern const unsigned char DefaultMvLongProbs[2][8];
extern const unsigned char DefaultIsShortProbs[2];
extern const unsigned char DefaultSignProbs[2];

void VP6_ConfigureMvEntropyDecoder(PB_INSTANCE *pbi, UINT8 FrameType);

// decodemv.inl (compiled into criticalpath.c): the vectors of the current macroblock.
void VP6_decodeMotionVector(PB_INSTANCE *pbi, MOTION_VECTOR *mv, CODING_MODE Mode);
void VP6_FindNearestandNextNearest(PB_INSTANCE *pbi, UINT32 MBrow, UINT32 MBcol, UINT8 Frame, INT32 *type);

#endif // VP6_DECODEMV_H
