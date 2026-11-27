// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 boolean (binary arithmetic) coder: starting and finishing a coded partition, coding one bit with a given
/// probability (the decoder's per-bit functions are inline in boolhuff.inl), and measuring the cost of a bit.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (parameter names are
/// Skate 2's; VP6_EncodeBoolOne, VP6_EncodeBoolZero and VP6_StopDecode are not in Skate 2's version).

#include "TokenEntropy.h"
#include "boolhuff.h"

/**
  \brief Starts encoding into a buffer.
  \param br      The coder.
  \param source  The output buffer.
*/
// 0x83CD37C0
void VP6_StartEncode(BOOL_CODER *br, unsigned char *source)
{
    br->buffer = source;
    br->lowvalue = 0;
    br->range = 255;
    br->value = 0;
    br->count = -24;
    br->pos = 0;
}

/**
  \brief Finishes encoding: shifts the pending bits of lowvalue up to a byte boundary and writes its four bytes.
  \param br  The coder.
*/
// 0x83CD37E8
void VP6_StopEncode(BOOL_CODER *br)
{
    int shift;

    // count is -24 .. -1 bits short of the next output byte; pad to the end of the byte being filled.
    if (br->count < -16)
        shift = 24 - (br->count & 7);
    else if (br->count < -8)
        shift = 16 - (br->count & 7);
    else
        shift = 8 - (br->count & 7);

    br->lowvalue <<= shift;
    br->buffer[br->pos++] = (br->lowvalue >> 24) & 0xFF;
    br->buffer[br->pos++] = (br->lowvalue >> 16) & 0xFF;
    br->buffer[br->pos++] = (br->lowvalue >> 8) & 0xFF;
    br->buffer[br->pos++] = br->lowvalue & 0xFF;
}

/**
  \brief Encodes one bit.
  \param br           The coder.
  \param bit          The bit (any non-zero value is 1).
  \param probability  Probability of a 0, out of 256.
*/
// 0x83CD3890
void VP6_EncodeBool(BOOL_CODER *br, int bit, int probability)
{
    unsigned int split;
    unsigned int count = br->count;
    unsigned int range = br->range;
    unsigned int lowvalue = br->lowvalue;

    split = 1 + (((range - 1) * probability) >> 8);
    range = split;
    if (bit)
    {
        lowvalue += split;
        range = br->range - split;
    }

    while (range < 0x80)
    {
        range <<= 1;

        // A carry out of lowvalue propagates into the bytes already written.
        if (lowvalue & 0x80000000)
        {
            int x = br->pos - 1;
            while (x >= 0 && br->buffer[x] == 0xFF)
            {
                br->buffer[x] = 0;
                x--;
            }
            br->buffer[x] += 1;
        }

        lowvalue <<= 1;
        if (!++count)
        {
            count = -8;
            br->buffer[br->pos++] = (unsigned char)(lowvalue >> 24);
            lowvalue &= 0xFFFFFF;
        }
    }

    br->count = count;
    br->lowvalue = lowvalue;
    br->range = range;
}

/**
  \brief Encodes a 1 (VP6_EncodeBool with bit set).
  \param br           The coder.
  \param bit          Unused.
  \param probability  Probability of a 0, out of 256.
*/
// 0x83CD3970
void VP6_EncodeBoolOne(BOOL_CODER *br, int bit, int probability)
{
    unsigned int split;
    unsigned int count = br->count;
    unsigned int range = br->range;
    unsigned int lowvalue = br->lowvalue;

    split = 1 + (((range - 1) * probability) >> 8);
    range = br->range - split;
    lowvalue += split;

    while (range < 0x80)
    {
        range <<= 1;

        if (lowvalue & 0x80000000)
        {
            int x = br->pos - 1;
            while (x >= 0 && br->buffer[x] == 0xFF)
            {
                br->buffer[x] = 0;
                x--;
            }
            br->buffer[x] += 1;
        }

        lowvalue <<= 1;
        if (!++count)
        {
            count = -8;
            br->buffer[br->pos++] = (unsigned char)(lowvalue >> 24);
            lowvalue &= 0xFFFFFF;
        }
    }

    br->count = count;
    br->lowvalue = lowvalue;
    br->range = range;
}

/**
  \brief Encodes a 0 (VP6_EncodeBool with bit clear).
  \param br           The coder.
  \param bit          Unused.
  \param probability  Probability of a 0, out of 256.
*/
// 0x83CD3A48
void VP6_EncodeBoolZero(BOOL_CODER *br, int bit, int probability)
{
    unsigned int split;
    unsigned int count = br->count;
    unsigned int range = br->range;
    unsigned int lowvalue = br->lowvalue;

    split = 1 + (((range - 1) * probability) >> 8);
    range = split;

    while (range < 0x80)
    {
        range <<= 1;

        if (lowvalue & 0x80000000)
        {
            int x = br->pos - 1;
            while (x >= 0 && br->buffer[x] == 0xFF)
            {
                br->buffer[x] = 0;
                x--;
            }
            br->buffer[x] += 1;
        }

        lowvalue <<= 1;
        if (!++count)
        {
            count = -8;
            br->buffer[br->pos++] = (unsigned char)(lowvalue >> 24);
            lowvalue &= 0xFFFFFF;
        }
    }

    br->count = count;
    br->lowvalue = lowvalue;
    br->range = range;
}

/**
  \brief Adds the cost of a bit to br->BitCounter without coding it.
  \param br           The coder.
  \param bit          The bit.
  \param probability  Probability of a 0, out of 256.
*/
// 0x83CD3B18
void VP6_EncodeBool2(BOOL_CODER *br, int bit, int probability)
{
    if (bit)
        br->BitCounter += VP6_ProbCost[255 - probability];
    else
        br->BitCounter += VP6_ProbCost[probability];
}

/**
  \brief Starts decoding a buffer: loads its first four bytes into the code value.
  \param br      The coder.
  \param source  The coded data.
*/
// 0x83CD3B60
void VP6_StartDecode(BOOL_CODER *br, unsigned char *source)
{
    br->buffer = source;
    br->pos = 0;
    br->lowvalue = 0;
    br->range = 255;
    br->count = 8;
    br->value = (br->buffer[0] << 24) + (br->buffer[1] << 16) + (br->buffer[2] << 8) + br->buffer[3];
    br->pos += 4;
}

/**
  \brief Finishes decoding (nothing to do).
  \param br  The coder.
*/
// 0x83CD3BB8
void VP6_StopDecode(BOOL_CODER *br)
{
}
