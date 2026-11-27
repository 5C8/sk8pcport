// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 boolean (binary arithmetic) coder: the BOOL_CODER state and the encoder and decoder entry points of
/// boolhuff.c; the per-bit decoders VP6_DecodeBool and VP6_DecodeBool128 are inline in boolhuff.inl.
/// The vp6 libraries shipped without debug info, so this header was rebuilt from the binary (Skate 2's file lists
/// name it; the BOOL_CODER layout is Skate 2's, which matches the member offsets this binary's code uses).

#ifndef VP6_BOOLHUFF_H
#define VP6_BOOLHUFF_H

#if defined _MSC_VER
    #pragma once
#endif

/// State of one boolean coder (32 bytes). The encoder keeps the low end of the coding interval in lowvalue and
/// counts the bits until the next output byte in count (-24 .. -1); the decoder keeps the code value in value and
/// the bits left in its low byte in count (8 .. 1). buffer[pos] is the next byte written or read. BitCounter
/// accumulates the estimated cost of the bits passed to VP6_EncodeBool2 (VP6_ProbCost units) without coding them.
struct BOOL_CODER
{
    unsigned int lowvalue;
    unsigned int range;
    unsigned int value;
    int count;
    unsigned int pos;
    unsigned char *buffer;
    unsigned int MeasureCost;
    unsigned int BitCounter;
};

void VP6_StartEncode(BOOL_CODER *br, unsigned char *source);
void VP6_StopEncode(BOOL_CODER *br);
void VP6_EncodeBool(BOOL_CODER *br, int bit, int probability);
void VP6_EncodeBoolOne(BOOL_CODER *br, int bit, int probability);
void VP6_EncodeBoolZero(BOOL_CODER *br, int bit, int probability);
void VP6_EncodeBool2(BOOL_CODER *br, int bit, int probability);
void VP6_StartDecode(BOOL_CODER *br, unsigned char *source);
void VP6_StopDecode(BOOL_CODER *br);

// Defined inline in boolhuff.inl; sources that do not include it call the out-of-line copy (criticalpath.obj).
int VP6_DecodeBool(BOOL_CODER *br, int probability);
int VP6_DecodeBool128(BOOL_CODER *br);

#endif // VP6_BOOLHUFF_H
