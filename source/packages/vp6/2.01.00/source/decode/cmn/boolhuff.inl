// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 boolean decoder's per-bit functions, inline for the decoder's inner loops (criticalpath.c and the other
/// decoder sources include this file after boolhuff.h).
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's). The binary keeps one out-of-line copy of each (map `f i`, criticalpath.obj) for the callers that do
/// not inline them. They are __forceinline: criticalpath.c's decoders (VP6_DecodeMode, VP6_decodeMotionVector,
/// VP6_DecodeBlockMode ...) have every call inlined in the binary, while plain `inline` gives calls at /Ox (sdk28).

#ifndef VP6_BOOLHUFF_INL
#define VP6_BOOLHUFF_INL

#include "boolhuff.h"

/**
  \brief Decodes one bit.
  \param br           The decoder.
  \param probability  Probability of a 0, out of 256.
  \return             The bit.
*/
// 0x83CD3FD0
__forceinline int VP6_DecodeBool(BOOL_CODER *br, int probability)
{
    unsigned int bit = 0;
    unsigned int split;
    unsigned int bigsplit;
    unsigned int count = br->count;
    unsigned int range = br->range;
    unsigned int value = br->value;

    split = 1 + (((range - 1) * probability) >> 8);
    bigsplit = split << 24;

    range = split;
    if (value >= bigsplit)
    {
        range = br->range - split;
        value = value - bigsplit;
        bit = 1;
    }

    // Renormalize: shift the interval back up to at least 128, refilling value a byte at a time.
    if (range < 0x80)
    {
        do
        {
            range += range;
            value += value;

            if (!--count)
            {
                count = 8;
                value |= br->buffer[br->pos];
                br->pos++;
            }
        }
        while (range < 0x80);

        br->count = count;
    }

    br->range = range;
    br->value = value;
    return bit;
}

/**
  \brief Decodes one bit of probability 1/2 (one renormalization shift always suffices).
  \param br  The decoder.
  \return    The bit.
*/
// 0x83CD4060
__forceinline int VP6_DecodeBool128(BOOL_CODER *br)
{
    unsigned int bit;
    unsigned int split;
    unsigned int bigsplit;
    unsigned int count = br->count;
    unsigned int range = br->range;
    unsigned int value = br->value;

    split = (range + 1) >> 1;
    bigsplit = split << 24;

    // split becomes the width of the chosen interval: the lower half for a 0, the rest for a 1.
    if (value >= bigsplit)
    {
        split = range - split;
        value = value - bigsplit;
        bit = 1;
    }
    else
    {
        bit = 0;
    }

    // The chosen interval is 64 .. 128 wide, so one shift renormalizes it.
    range = split + split;
    value += value;

    if (!--count)
    {
        count = 8;
        value |= br->buffer[br->pos];
        br->pos++;
    }

    br->count = count;
    br->value = value;
    br->range = range;
    return bit;
}

#endif // VP6_BOOLHUFF_INL
