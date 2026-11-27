// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 token entropy tables of TokenEntropy.c (token lengths and ranges, the probability update tables of the
/// frame header, default zero-run probabilities) and the derivation of the DC node contexts.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (in lower
/// case: the name's case follows TokenEntropy.c and Huffman.h, UNPROVEN); boolhuff.c and decodembs.c include it. Array
/// sizes are the map's symbol spacing (the mangled names keep all but the first dimension).

#ifndef VP6_TOKENENTROPY_H
#define VP6_TOKENENTROPY_H

#if defined _MSC_VER
    #pragma once
#endif

/// Cost of coding a bit whose probability is the index (out of 256), in 1/256 bits: 255 at 128, 511 at 64, 2047 at
/// 0 and 1 (0x8253FF20, 256 entries).
extern const unsigned int VP6_ProbCost[256];

extern const unsigned char VP6_PrevTokenIndex[12];
extern const unsigned char ExtraBitLengths_VP6[12];
extern const unsigned int VP6_DctRangeMinVals[12];

/// Probabilities that the frame header updates a DC node probability, per plane (Y, UV) and node.
extern const unsigned char VP6_DcUpdateProbs[2][11];
/// Probabilities that the frame header moves a coefficient position to another scan band.
extern const unsigned char ScanBandUpdateProbs[64];
/// Probabilities that the frame header updates a zero-run probability, per run band (before and from position 6).
extern const unsigned char ZrlUpdateProbs[2][14];
/// The zero-run probabilities of a key frame.
extern const unsigned char ZeroRunProbDefaults[2][14];
/// Probabilities that the frame header updates an AC node probability, per preceding token class, plane and band.
extern const unsigned char VP6_AcUpdateProbs[3][2][6][11];

struct PB_INSTANCE;

void VP6_ConfigureContexts(PB_INSTANCE *pbi);

#endif // VP6_TOKENENTROPY_H
