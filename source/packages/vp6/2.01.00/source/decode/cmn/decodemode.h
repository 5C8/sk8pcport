// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 macroblock mode probabilities of decodemode.c: the vector-quantized and baseline mode probability tables,
/// the decoding of their frame header updates and the derivation of the mode tree probabilities.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (vp6 2.02.01
/// decodembs.cpp and decodemode.cpp include it); its contents are decodemode.c's data and functions (map,
/// decodemode.obj), array sizes from the map's symbol spacing; also the declarations of decodemode.inl's functions
/// (sdk28; that they were here is UNPROVEN).

#ifndef VP6_DECODEMODE_H
#define VP6_DECODEMODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

#include "codec_common.h"

#define MAX_MODES   10  // coding modes a macroblock can have (CODE_INTER_NO_MV .. CODE_GOLD_NEAR_MV)
#define MODETYPES   3   // mode contexts: no candidate vector, only a nearest one, nearest and near
#define MODEVECTORS 16  // entries of each context's mode probability codebook

struct PB_INSTANCE;

/// Codebook of mode probabilities per context: pairs (same as the last mode, otherwise) for each of the ten modes.
extern const unsigned char VP6_ModeVq[MODETYPES][MODEVECTORS][MAX_MODES * 2];
/// The mode probabilities of a key frame, per context, kind (otherwise, same as the last mode) and mode.
extern const unsigned char VP6_BaselineXmittedProbs[4][2][MAX_MODES];

void VP6_BuildModeTree(PB_INSTANCE *pbi);
int VP6_decodeModeDiff(PB_INSTANCE *pbi);
void VP6_DecodeModeProbs(PB_INSTANCE *pbi);

// decodemode.inl (compiled into criticalpath.c): the modes of the current macroblock.
CODING_MODE VP6_DecodeBlockMode(PB_INSTANCE *pbi);
CODING_MODE VP6_DecodeMode(PB_INSTANCE *pbi, CODING_MODE lastmode, UINT32 type);
__forceinline void VP6_decodeModeAndMotionVector(PB_INSTANCE *pbi, UINT32 MBrow, UINT32 MBcol);

#endif // VP6_DECODEMODE_H
