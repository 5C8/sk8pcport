// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's frame packer: the frame header (raw and boolean-coded parts), the token probability updates
/// (DC, scan bands, zero runs, AC) chosen from the frame's token statistics, and the coded tokens of every block,
/// either boolean coded or Huffman coded into the second partition.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter and local
/// names are Skate 2's where it has them; the binary's __FILE__ names this file PackVideo.c, compiled as C++).

#include <assert.h>
#include <string.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/TokenEntropy.h"
#include "encodemode.h"
#include "encodemv.h"

/// The frame type of a key frame.
#define BASE_FRAME              0

/// Macroblocks of border around the coded picture (the macroblock loops skip them).
#define BORDER_MBS              3

/// The stream version and profile written into a key frame's header (the decoder asserts both).
#define VP6_VERSION             7
#define VP6_PROFILE_SIMPLE      0

/// Coefficient bands of the Huffman AC trees (VP6_CoeffToBand clamped to 3).
#define VP6_HUFF_AC_BANDS       4

/// Zero runs up to this length (extra value 0 to 7) are coded with the short part of the zero-run tree; longer runs
/// send the length minus 8 in ZRL_LONG_BITS bits.
#define ZRL_SHORT_RUNS          8
#define ZRL_LONG_BITS           6

/// Extra cost (bits) a probability update must save beyond the cost of its update flag: 7 bits of new value, minus
/// one for the DC and AC nodes.
#define NODE_UPDATE_BITS        6
#define ZRL_UPDATE_BITS         7

/// The cost of Hits[0] zeros and Hits[1] ones coded with probability Prob (VP6_ProbCost units / 256, each part
/// rounded down).
#define BRANCH_COST(Prob, Hits)     (((VP6_ProbCost[Prob] * (Hits)[0]) >> 8) + ((VP6_ProbCost[255 - (Prob)] * (Hits)[1]) >> 8))

/// Run lengths of blocks that start with a zero DC token or end at the first AC position (the Huffman partition
/// codes such runs once): a prefix code for the run's range, then the offset into the range.
static const UINT8 HuffRunCode[5] = { 0, 1, 2, 6, 7 };
static const UINT8 HuffRunCodeLength[5] = { 2, 2, 2, 3, 3 };
static const UINT8 HuffRunMinVal[5] = { 1, 2, 3, 7, 11 };
static const UINT8 HuffRunExtraBits[5] = { 0, 0, 2, 2, 6 };
/// The range (HuffRunCode index) of each run length 0 to 74.
static const UINT8 HuffRunRange[75] =
{
    0, 0, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
};

/// How often each coefficient position kept (index 0) or changed (index 1) its scan band in the frame headers.
unsigned int scanupdates[BLOCK_SIZE][2];

/**
  \brief Builds the frame's zero-run probabilities and branch counts from its zero-run length statistics: runs of
         1 to 8 go down the short tree (nodes 0 to 7), longer runs code each bit of their length minus 9 with its
         own node (8 to 13).
  \param cpi  The encoder instance (FrameZrlDist and FrameZeroCount in, FrameZrlProbs and FrameZrlBranchHits out).
*/
// 0x83CEFFA0
void GetOptimalFrameZrlProbs(CP_INSTANCE *cpi)
{
    UINT32 i;
    UINT32 j;
    UINT32 k;
    UINT32 NodeTotal;
    UINT32 Zeros;
    UINT32 BitSums[ZRL_BANDS][ZRL_LONG_BITS][2];

    memset(BitSums, 0, sizeof(BitSums));

    for (i = 0; i < ZRL_BANDS; i++)
    {
        // Node 0: runs of 1 to 4 against longer runs
        NodeTotal = cpi->FrameZeroCount[i];
        Zeros = cpi->FrameZrlDist[i][1] + cpi->FrameZrlDist[i][2] + cpi->FrameZrlDist[i][3] + cpi->FrameZrlDist[i][4];
        cpi->FrameZrlBranchHits[i][0][0] = Zeros;
        cpi->FrameZrlBranchHits[i][0][1] = NodeTotal - Zeros;
        if (NodeTotal)
            cpi->FrameZrlProbs[i][0] = (UINT8)(255 * Zeros / NodeTotal);

        // Node 1: runs of 1 or 2 against 3 or 4
        NodeTotal = cpi->FrameZrlDist[i][1] + cpi->FrameZrlDist[i][2] + cpi->FrameZrlDist[i][3] +
                    cpi->FrameZrlDist[i][4];
        Zeros = cpi->FrameZrlDist[i][1] + cpi->FrameZrlDist[i][2];
        cpi->FrameZrlBranchHits[i][1][0] = Zeros;
        cpi->FrameZrlBranchHits[i][1][1] = NodeTotal - Zeros;
        if (NodeTotal)
            cpi->FrameZrlProbs[i][1] = (UINT8)(255 * Zeros / NodeTotal);

        // Node 2: 1 against 2
        NodeTotal = cpi->FrameZrlDist[i][1] + cpi->FrameZrlDist[i][2];
        Zeros = cpi->FrameZrlDist[i][1];
        cpi->FrameZrlBranchHits[i][2][0] = Zeros;
        cpi->FrameZrlBranchHits[i][2][1] = NodeTotal - Zeros;
        if (NodeTotal)
            cpi->FrameZrlProbs[i][2] = (UINT8)(255 * Zeros / NodeTotal);

        // Node 3: 3 against 4
        NodeTotal = cpi->FrameZrlDist[i][3] + cpi->FrameZrlDist[i][4];
        Zeros = cpi->FrameZrlDist[i][3];
        cpi->FrameZrlBranchHits[i][3][0] = Zeros;
        cpi->FrameZrlBranchHits[i][3][1] = NodeTotal - Zeros;
        if (NodeTotal)
            cpi->FrameZrlProbs[i][3] = (UINT8)(255 * Zeros / NodeTotal);

        // Node 4: runs of 5 to 8 against longer runs
        NodeTotal = cpi->FrameZeroCount[i] - cpi->FrameZrlDist[i][1] - cpi->FrameZrlDist[i][2] -
                    cpi->FrameZrlDist[i][3] - cpi->FrameZrlDist[i][4];
        Zeros = cpi->FrameZrlDist[i][5] + cpi->FrameZrlDist[i][6] + cpi->FrameZrlDist[i][7] + cpi->FrameZrlDist[i][8];
        cpi->FrameZrlBranchHits[i][4][0] = Zeros;
        cpi->FrameZrlBranchHits[i][4][1] = NodeTotal - Zeros;
        if (NodeTotal)
            cpi->FrameZrlProbs[i][4] = (UINT8)(255 * Zeros / NodeTotal);

        // Node 5: 5 or 6 against 7 or 8
        NodeTotal = cpi->FrameZrlDist[i][5] + cpi->FrameZrlDist[i][6] + cpi->FrameZrlDist[i][7] +
                    cpi->FrameZrlDist[i][8];
        Zeros = cpi->FrameZrlDist[i][5] + cpi->FrameZrlDist[i][6];
        cpi->FrameZrlBranchHits[i][5][0] = Zeros;
        cpi->FrameZrlBranchHits[i][5][1] = NodeTotal - Zeros;
        if (NodeTotal)
            cpi->FrameZrlProbs[i][5] = (UINT8)(255 * Zeros / NodeTotal);

        // Node 6: 5 against 6
        NodeTotal = cpi->FrameZrlDist[i][5] + cpi->FrameZrlDist[i][6];
        Zeros = cpi->FrameZrlDist[i][5];
        cpi->FrameZrlBranchHits[i][6][0] = Zeros;
        cpi->FrameZrlBranchHits[i][6][1] = NodeTotal - Zeros;
        if (NodeTotal)
            cpi->FrameZrlProbs[i][6] = (UINT8)(255 * Zeros / NodeTotal);

        // Node 7: 7 against 8
        NodeTotal = cpi->FrameZrlDist[i][7] + cpi->FrameZrlDist[i][8];
        Zeros = cpi->FrameZrlDist[i][7];
        cpi->FrameZrlBranchHits[i][7][0] = Zeros;
        cpi->FrameZrlBranchHits[i][7][1] = NodeTotal - Zeros;
        if (NodeTotal)
            cpi->FrameZrlProbs[i][7] = (UINT8)(255 * Zeros / NodeTotal);
    }

    // Nodes 8 to 13: each bit of the length minus 9 of the runs of 9 to 63
    for (i = 0; i < ZRL_BANDS; i++)
    {
        for (j = 0; j < BLOCK_SIZE - 9; j++)
        {
            UINT32 Count = cpi->FrameZrlDist[i][j + 9];
            BitSums[i][5][(j >> 5) & 1] += Count;
            BitSums[i][4][(j >> 4) & 1] += Count;
            BitSums[i][3][(j >> 3) & 1] += Count;
            BitSums[i][2][(j >> 2) & 1] += Count;
            BitSums[i][1][(j >> 1) & 1] += Count;
            BitSums[i][0][j & 1] += Count;
        }

        for (k = ZRL_SHORT_RUNS; k < ZRL_SHORT_RUNS + ZRL_LONG_BITS; k++)
        {
            NodeTotal = BitSums[i][k - ZRL_SHORT_RUNS][0] + BitSums[i][k - ZRL_SHORT_RUNS][1];
            Zeros = BitSums[i][k - ZRL_SHORT_RUNS][0];
            cpi->FrameZrlBranchHits[i][k][0] = Zeros;
            cpi->FrameZrlBranchHits[i][k][1] = NodeTotal - Zeros;
            if (NodeTotal)
                cpi->FrameZrlProbs[i][k] = (UINT8)(255 * Zeros / NodeTotal);
        }
    }
}

/**
  \brief Converts a token distribution into the probabilities of the DCT token tree's nodes (rounded, even and never
         0 or 255; 128 where a node was never reached) and the branch counts of each node.
  \param cpi            The encoder instance (unused).
  \param Distribution   How often each token (ZERO_TOKEN .. DCT_EOB_TOKEN) was coded.
  \param Probabilities  The node probabilities (MAX_ENTROPY_TOKENS - 1).
  \param BranchChoices  The zero and one branch counts of each node.
*/
// 0x83CF0660
void ConvertDistribution(CP_INSTANCE *cpi, UINT32 *Distribution, UINT8 *Probabilities, UINT32 BranchChoices[][2])
{
    UINT32 i;
    UINT32 Total = 0;
    UINT32 NodeTotal;
    UINT32 Zeros;
    UINT8 Prob;

    for (i = 0; i < MAX_ENTROPY_TOKENS; i++)
        Total += Distribution[i];

    for (i = 0; i < MAX_ENTROPY_TOKENS - 1; i++)
    {
        Probabilities[i] = 128;
        BranchChoices[i][0] = 0;
        BranchChoices[i][1] = 0;
    }

    if (Total)
    {
        // Node 0: end of block or zero against the rest
        Probabilities[ZERO_CONTEXT_NODE] =
            (UINT8)(255 * (Distribution[DCT_EOB_TOKEN] + Distribution[ZERO_TOKEN]) / Total);
        BranchChoices[ZERO_CONTEXT_NODE][0] = Distribution[DCT_EOB_TOKEN] + Distribution[ZERO_TOKEN];
        BranchChoices[ZERO_CONTEXT_NODE][1] = Total - Distribution[DCT_EOB_TOKEN] - Distribution[ZERO_TOKEN];
        if (Probabilities[ZERO_CONTEXT_NODE] == 0)
            Probabilities[ZERO_CONTEXT_NODE] = 1;
        else if (Probabilities[ZERO_CONTEXT_NODE] > 254)
            Probabilities[ZERO_CONTEXT_NODE] = 254;

        // Node 1: end of block against zero
        NodeTotal = Distribution[DCT_EOB_TOKEN] + Distribution[ZERO_TOKEN];
        Zeros = Distribution[DCT_EOB_TOKEN];
        BranchChoices[EOB_CONTEXT_NODE][0] = Zeros;
        BranchChoices[EOB_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[EOB_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[EOB_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[EOB_CONTEXT_NODE] = 254;
        }

        // Node 2: one against larger values
        NodeTotal = Total - Distribution[DCT_EOB_TOKEN] - Distribution[ZERO_TOKEN];
        Zeros = Distribution[ONE_TOKEN];
        BranchChoices[ONE_CONTEXT_NODE][0] = Zeros;
        BranchChoices[ONE_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[ONE_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[ONE_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[ONE_CONTEXT_NODE] = 254;
        }

        // Node 3: two to four against the categories
        NodeTotal = NodeTotal - Distribution[ONE_TOKEN];
        Zeros = Distribution[TWO_TOKEN] + Distribution[THREE_TOKEN] + Distribution[FOUR_TOKEN];
        BranchChoices[LOW_VAL_CONTEXT_NODE][0] = Zeros;
        BranchChoices[LOW_VAL_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[LOW_VAL_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[LOW_VAL_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[LOW_VAL_CONTEXT_NODE] = 254;
        }

        // Node 4: two against three or four
        NodeTotal = Distribution[TWO_TOKEN] + Distribution[THREE_TOKEN] + Distribution[FOUR_TOKEN];
        Zeros = Distribution[TWO_TOKEN];
        BranchChoices[TWO_CONTEXT_NODE][0] = Zeros;
        BranchChoices[TWO_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[TWO_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[TWO_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[TWO_CONTEXT_NODE] = 254;
        }

        // Node 5: three against four
        NodeTotal = Distribution[THREE_TOKEN] + Distribution[FOUR_TOKEN];
        Zeros = Distribution[THREE_TOKEN];
        BranchChoices[THREE_CONTEXT_NODE][0] = Zeros;
        BranchChoices[THREE_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[THREE_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[THREE_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[THREE_CONTEXT_NODE] = 254;
        }

        // Node 6: categories 1 and 2 against 3 to 6
        NodeTotal = Distribution[DCT_VAL_CATEGORY1] + Distribution[DCT_VAL_CATEGORY2] +
                    Distribution[DCT_VAL_CATEGORY3] + Distribution[DCT_VAL_CATEGORY4] +
                    Distribution[DCT_VAL_CATEGORY5] + Distribution[DCT_VAL_CATEGORY6];
        Zeros = Distribution[DCT_VAL_CATEGORY1] + Distribution[DCT_VAL_CATEGORY2];
        BranchChoices[HIGH_LOW_CONTEXT_NODE][0] = Zeros;
        BranchChoices[HIGH_LOW_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[HIGH_LOW_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[HIGH_LOW_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[HIGH_LOW_CONTEXT_NODE] = 254;
        }

        // Node 7: category 1 against 2
        NodeTotal = Distribution[DCT_VAL_CATEGORY1] + Distribution[DCT_VAL_CATEGORY2];
        Zeros = Distribution[DCT_VAL_CATEGORY1];
        BranchChoices[CAT_ONE_CONTEXT_NODE][0] = Zeros;
        BranchChoices[CAT_ONE_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[CAT_ONE_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[CAT_ONE_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[CAT_ONE_CONTEXT_NODE] = 254;
        }

        // Node 8: categories 3 and 4 against 5 and 6
        NodeTotal = Distribution[DCT_VAL_CATEGORY3] + Distribution[DCT_VAL_CATEGORY4] +
                    Distribution[DCT_VAL_CATEGORY5] + Distribution[DCT_VAL_CATEGORY6];
        Zeros = Distribution[DCT_VAL_CATEGORY3] + Distribution[DCT_VAL_CATEGORY4];
        BranchChoices[CAT_THREEFOUR_CONTEXT_NODE][0] = Zeros;
        BranchChoices[CAT_THREEFOUR_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[CAT_THREEFOUR_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[CAT_THREEFOUR_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[CAT_THREEFOUR_CONTEXT_NODE] = 254;
        }

        // Node 9: category 3 against 4
        NodeTotal = Distribution[DCT_VAL_CATEGORY3] + Distribution[DCT_VAL_CATEGORY4];
        Zeros = Distribution[DCT_VAL_CATEGORY3];
        BranchChoices[CAT_THREE_CONTEXT_NODE][0] = Zeros;
        BranchChoices[CAT_THREE_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[CAT_THREE_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[CAT_THREE_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[CAT_THREE_CONTEXT_NODE] = 254;
        }

        // Node 10: category 5 against 6
        NodeTotal = Distribution[DCT_VAL_CATEGORY5] + Distribution[DCT_VAL_CATEGORY6];
        Zeros = Distribution[DCT_VAL_CATEGORY5];
        BranchChoices[CAT_FIVE_CONTEXT_NODE][0] = Zeros;
        BranchChoices[CAT_FIVE_CONTEXT_NODE][1] = NodeTotal - Zeros;
        if (NodeTotal)
        {
            Prob = (UINT8)((255 * Zeros + (NodeTotal >> 1)) / NodeTotal);
            Probabilities[CAT_FIVE_CONTEXT_NODE] = Prob;
            if (Prob == 0)
                Probabilities[CAT_FIVE_CONTEXT_NODE] = 1;
            else if (Prob > 254)
                Probabilities[CAT_FIVE_CONTEXT_NODE] = 254;
        }
    }

    // The header sends 7 bits per probability: make them even (and still never 0)
    for (i = 0; i < MAX_ENTROPY_TOKENS - 1; i++)
    {
        Probabilities[i] &= 0xFE;
        if (!Probabilities[i])
            Probabilities[i] = 1;
    }
}

/**
  \brief Codes the low bits of a value, most significant first, as booleans of probability 128.
  \param bc    The boolean coder.
  \param data  The value.
  \param bits  The number of bits.
*/
// 0x83CF0BA0
void AddBitsToBuffer(BOOL_CODER *bc, UINT32 data, UINT32 bits)
{
    int bit;

    for (bit = bits - 1; bit >= 0; bit--)
        VP6_EncodeBool(bc, (data >> bit) & 1, 128);
}





























/**
  \brief Writes the frame header: frame type, quantizer index and partitioning raw; for a key frame also the version,
         profile and interlacing raw and the picture size boolean coded; for an inter frame the golden frame refresh
         flag; then the token coding (Huffman or boolean). The second partition's offset is written by
         PackCodedVideo once it is known.
  \param cpi  The encoder instance.
*/
// 0x83CF0BE8
void WriteFrameHeader(CP_INSTANCE *cpi)
{
    UINT32 i;
    BOOL_CODER *bc = &cpi->bc;
    RAW_BUFFER *buf = &cpi->RawBuffer;

    AddRawBitsToBuffer(buf, cpi->pb.FrameType, 1);

    // The quantizer goes as its index in VP6_QThreshTable
    for (i = 0; i < 64; i++)
    {
        if (cpi->pb.quantizer->ThisFrameQuantizerValue == VP6_QThreshTable[i])
        {
            AddRawBitsToBuffer(buf, i, 6);
            break;
        }
    }

    // Not in the table: the middle index
    if (i == 64)
    {
        assert(i != 64);
        AddRawBitsToBuffer(buf, 31, 6);
    }

    AddRawBitsToBuffer(buf, cpi->pb.MultiStream != 0, 1);

    if (cpi->pb.FrameType == BASE_FRAME)
    {
        AddRawBitsToBuffer(buf, VP6_VERSION, 5);
        AddRawBitsToBuffer(buf, VP6_PROFILE_SIMPLE, 2);
        AddRawBitsToBuffer(buf, cpi->pb.Configuration.Interlaced, 1);

        // Coded size in macroblocks (rows, then columns), then the displayed size and the scaling mode (none)
        AddBitsToBuffer(bc, cpi->pb.VFragments >> 1, 8);
        AddBitsToBuffer(bc, cpi->pb.HFragments >> 1, 8);
        AddBitsToBuffer(bc, cpi->YuvInputData.YHeight >> 4, 8);
        AddBitsToBuffer(bc, cpi->YuvInputData.YWidth >> 4, 8);
        AddBitsToBuffer(bc, 0, 2);
    }
    else
    {
        AddBitsToBuffer(bc, cpi->pb.RefreshGoldenFrame != 0, 1);
    }

    if (cpi->pb.UseHuffman)
        VP6_EncodeBool(bc, 1, 128);
    else
        VP6_EncodeBool(bc, 0, 128);
}

/**
  \brief Writes one token to the Huffman partition: its code from the given tree, then its extra bits. A zero token
         at an AC position also codes its run length (and moves CoefIndex past the run); a zero DC token or an end of
         block at the first AC position starts a run of blocks of the plane coded once, with its length, so the
         following blocks of the run (Extra 0) write nothing.
  \param cpi         The encoder instance.
  \param TokenExtra  The token.
  \param HuffCode    The codes of the token tree in use.
  \param HuffLength  Their lengths.
  \param ZeroCode    The codes of the zero-run tree in use.
  \param ZeroLength  Their lengths.
  \param CoefIndex   The coefficient position (moved on by a zero run).
*/
// 0x83CF0E00
void VP6AddHuffmanToken(CP_INSTANCE *cpi, _TOKENEXTRA *TokenExtra, UINT32 *HuffCode, UINT8 *HuffLength,
                        UINT32 *ZeroCode, UINT8 *ZeroLength, UINT8 *CoefIndex)
{
    int Token = TokenExtra->Token;
    UINT32 Extra = TokenExtra->Extra;
    UINT32 Range;

    if (Token == ZERO_TOKEN)
    {
        if (*CoefIndex)
        {
            // A run of zero coefficients: 0 to 7 with their own codes, longer ones as an escape and 6 bits
            AddRawBitsToBuffer(&cpi->pb.HuffBuffer, HuffCode[ZERO_TOKEN], HuffLength[ZERO_TOKEN]);
            if (Extra >= ZRL_SHORT_RUNS)
            {
                AddRawBitsToBuffer(&cpi->pb.HuffBuffer, ZeroCode[ZRL_SHORT_RUNS], ZeroLength[ZRL_SHORT_RUNS]);
                AddRawBitsToBuffer(&cpi->pb.HuffBuffer, Extra - ZRL_SHORT_RUNS, ZRL_LONG_BITS);
            }
            else
            {
                AddRawBitsToBuffer(&cpi->pb.HuffBuffer, ZeroCode[Extra], ZeroLength[Extra]);
            }
            *CoefIndex += Extra;
        }
        else if (Extra)
        {
            // The first block of a run of zero DC tokens: the run's length
            Range = HuffRunRange[Extra];
            AddRawBitsToBuffer(&cpi->pb.HuffBuffer, HuffCode[ZERO_TOKEN], HuffLength[ZERO_TOKEN]);
            AddRawBitsToBuffer(&cpi->pb.HuffBuffer, HuffRunCode[Range], HuffRunCodeLength[Range]);
            if (HuffRunExtraBits[Range])
                AddRawBitsToBuffer(&cpi->pb.HuffBuffer, Extra - HuffRunMinVal[Range], HuffRunExtraBits[Range]);
        }
    }
    else if (Token == DCT_EOB_TOKEN)
    {
        if (*CoefIndex > 1)
        {
            AddRawBitsToBuffer(&cpi->pb.HuffBuffer, HuffCode[DCT_EOB_TOKEN], HuffLength[DCT_EOB_TOKEN]);
        }
        else if (Extra)
        {
            // The first block of a run ending at the first AC position: the run's length
            Range = HuffRunRange[Extra];
            AddRawBitsToBuffer(&cpi->pb.HuffBuffer, HuffCode[DCT_EOB_TOKEN], HuffLength[DCT_EOB_TOKEN]);
            AddRawBitsToBuffer(&cpi->pb.HuffBuffer, HuffRunCode[Range], HuffRunCodeLength[Range]);
            if (HuffRunExtraBits[Range])
                AddRawBitsToBuffer(&cpi->pb.HuffBuffer, Extra - HuffRunMinVal[Range], HuffRunExtraBits[Range]);
        }
    }
    else
    {
        AddRawBitsToBuffer(&cpi->pb.HuffBuffer, HuffCode[Token], HuffLength[Token]);
        if (ExtraBitLengths_VP6[Token])
            AddRawBitsToBuffer(&cpi->pb.HuffBuffer, Extra, ExtraBitLengths_VP6[Token]);
    }
}

/**
  \brief Codes one token with the boolean coder down the DCT token tree: nodes 0 to 4 with the context
         probabilities, the others with the baseline probabilities, then the token's extra bits (the category bits
         with their fixed probabilities, the sign last). A zero token at an AC position also codes its run length
         with the zero-run tree (and moves CoefIndex past the run).
  \param cpi              The encoder instance (unused).
  \param bc               The boolean coder of the token partition.
  \param TokenExtra       The token (a long zero run's Extra is left minus 8).
  \param BaselineProbsPtr The probabilities of nodes 5 to 10.
  \param ContextProbsPtr  The probabilities of nodes 0 to 4.
  \param ZeroRunProbsPtr  The zero-run tree's probabilities.
  \param CoefIndex        The coefficient position (moved on by a zero run).
  \param NonZeroImplicit  Nonzero after a zero token, where an end of block cannot follow: node 0 is not coded.
*/
// 0x83CF0FF0
void VP6AddToken(CP_INSTANCE *cpi, BOOL_CODER *bc, _TOKENEXTRA *TokenExtra, UINT8 *BaselineProbsPtr,
                 UINT8 *ContextProbsPtr, UINT8 *ZeroRunProbsPtr, UINT8 *CoefIndex, int NonZeroImplicit)
{
    switch (TokenExtra->Token)
    {
    case DCT_EOB_TOKEN:
        VP6_EncodeBool(bc, 0, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, ContextProbsPtr[EOB_CONTEXT_NODE]);
        break;

    case ZERO_TOKEN:
        VP6_EncodeBool(bc, 0, ContextProbsPtr[ZERO_CONTEXT_NODE]);

        // No end of block at the DC position, so a DC zero needs no more
        if (*CoefIndex)
        {
            VP6_EncodeBool(bc, 1, ContextProbsPtr[EOB_CONTEXT_NODE]);
            *CoefIndex += TokenExtra->Extra;

            // The run length: 0 to 7 down the short tree (nodes 0 to 7), longer runs as their 6 bits less 8
            if (TokenExtra->Extra < ZRL_SHORT_RUNS)
            {
                switch (TokenExtra->Extra)
                {
                case 0:
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[0]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[1]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[2]);
                    break;
                case 1:
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[0]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[1]);
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[2]);
                    break;
                case 2:
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[0]);
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[1]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[3]);
                    break;
                case 3:
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[0]);
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[1]);
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[3]);
                    break;
                case 4:
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[0]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[4]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[5]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[6]);
                    break;
                case 5:
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[0]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[4]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[5]);
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[6]);
                    break;
                case 6:
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[0]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[4]);
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[5]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[7]);
                    break;
                case 7:
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[0]);
                    VP6_EncodeBool(bc, 0, ZeroRunProbsPtr[4]);
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[5]);
                    VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[7]);
                    break;
                }
            }
            else
            {
                TokenExtra->Extra -= ZRL_SHORT_RUNS;
                VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[0]);
                VP6_EncodeBool(bc, 1, ZeroRunProbsPtr[4]);
                VP6_EncodeBool(bc, (TokenExtra->Extra & 1), ZeroRunProbsPtr[8]);
                VP6_EncodeBool(bc, (TokenExtra->Extra & 2) != 0, ZeroRunProbsPtr[9]);
                VP6_EncodeBool(bc, (TokenExtra->Extra & 4) != 0, ZeroRunProbsPtr[10]);
                VP6_EncodeBool(bc, (TokenExtra->Extra & 8) != 0, ZeroRunProbsPtr[11]);
                VP6_EncodeBool(bc, (TokenExtra->Extra & 16) != 0, ZeroRunProbsPtr[12]);
                VP6_EncodeBool(bc, (TokenExtra->Extra & 32) != 0, ZeroRunProbsPtr[13]);
            }
        }
        break;

    case ONE_TOKEN:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, TokenExtra->Extra, 128);
        break;

    case TWO_TOKEN:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, ContextProbsPtr[TWO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, TokenExtra->Extra, 128);
        break;

    case THREE_TOKEN:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[TWO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, BaselineProbsPtr[THREE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, TokenExtra->Extra, 128);
        break;

    case FOUR_TOKEN:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[TWO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[THREE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, TokenExtra->Extra, 128);
        break;

    // The categories: their extra bits (magnitude above the category's minimum, then the sign in bit 0), most
    // significant first, each with its fixed probability
    case DCT_VAL_CATEGORY1:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, BaselineProbsPtr[HIGH_LOW_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, BaselineProbsPtr[CAT_ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 2) != 0, 159);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 1), 128);
        break;

    case DCT_VAL_CATEGORY2:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, BaselineProbsPtr[HIGH_LOW_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[CAT_ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 4) != 0, 165);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 2) != 0, 145);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 1), 128);
        break;

    case DCT_VAL_CATEGORY3:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[HIGH_LOW_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, BaselineProbsPtr[CAT_THREEFOUR_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, BaselineProbsPtr[CAT_THREE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 8) != 0, 173);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 4) != 0, 148);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 2) != 0, 140);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 1), 128);
        break;

    case DCT_VAL_CATEGORY4:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[HIGH_LOW_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, BaselineProbsPtr[CAT_THREEFOUR_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[CAT_THREE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 16) != 0, 176);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 8) != 0, 155);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 4) != 0, 140);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 2) != 0, 135);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 1), 128);
        break;

    case DCT_VAL_CATEGORY5:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[HIGH_LOW_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[CAT_THREEFOUR_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 0, BaselineProbsPtr[CAT_FIVE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 32) != 0, 180);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 16) != 0, 157);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 8) != 0, 141);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 4) != 0, 134);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 2) != 0, 130);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 1), 128);
        break;

    case DCT_VAL_CATEGORY6:
        if (!NonZeroImplicit)
            VP6_EncodeBool(bc, 1, ContextProbsPtr[ZERO_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[ONE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[HIGH_LOW_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[CAT_THREEFOUR_CONTEXT_NODE]);
        VP6_EncodeBool(bc, 1, BaselineProbsPtr[CAT_FIVE_CONTEXT_NODE]);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 2048) != 0, 254);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 1024) != 0, 254);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 512) != 0, 243);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 256) != 0, 230);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 128) != 0, 196);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 64) != 0, 177);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 32) != 0, 153);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 16) != 0, 140);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 8) != 0, 133);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 4) != 0, 130);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 2) != 0, 129);
        VP6_EncodeBool(bc, (TokenExtra->Extra & 1), 128);
        break;
    }
}

/**
  \brief Codes the frame's token probability updates: each DC and AC node probability and each zero-run
         probability whose new value (from the frame's statistics) saves more bits than the update costs, and the
         scan band changes when scan order updates are on. A key frame first resets the probabilities the decoder
         will reset (the last value sent for the node, the default zero-run probabilities). In error resilient mode
         the first frame's probabilities are kept for UpdateContextProbs3.
  \param cpi  The encoder instance.
*/
// 0x83CF1978
void UpdateContextProbs(CP_INSTANCE *cpi)
{
    UINT32 i;
    UINT32 j;
    UINT32 Plane;
    UINT32 Band;
    INT32 Prec;
    UINT8 FrameType;
    INT32 Savings;
    UINT8 Probs[MAX_ENTROPY_TOKENS - 1];
    UINT32 BranchChoices[MAX_ENTROPY_TOKENS - 1][2];
    UINT8 LastProb[MAX_ENTROPY_TOKENS - 1];
    BOOL_CODER *bc = &cpi->bc;

    FrameType = VP6_GetFrameType(&cpi->pb);

    memset(LastProb, 128, MAX_ENTROPY_TOKENS - 1);

    // DC node probabilities
    for (Plane = 0; Plane < 2; Plane++)
    {
        if (FrameType == BASE_FRAME)
            memcpy(&cpi->pb.DcProbs[DCProbOffset(Plane, 0)], LastProb, MAX_ENTROPY_TOKENS - 1);

        ConvertDistribution(cpi, cpi->FrameDcTokenDist[Plane], Probs, BranchChoices);

        for (i = 0; i < MAX_ENTROPY_TOKENS - 1; i++)
        {
            UINT8 OldProb = cpi->pb.DcProbs[DCProbOffset(Plane, i)];

            Savings = BRANCH_COST(OldProb, BranchChoices[i]) - BRANCH_COST(Probs[i], BranchChoices[i]);
            if (Savings > (INT32)((VP6_ProbCost[255 - VP6_DcUpdateProbs[Plane][i]] >> 8) + NODE_UPDATE_BITS))
            {
                VP6_EncodeBool(bc, 1, VP6_DcUpdateProbs[Plane][i]);
                AddBitsToBuffer(bc, Probs[i] >> 1, 7);
                cpi->pb.DcProbs[DCProbOffset(Plane, i)] = Probs[i];
                LastProb[i] = Probs[i];
            }
            else
            {
                VP6_EncodeBool(bc, 0, VP6_DcUpdateProbs[Plane][i]);
            }
        }
    }

    if (cpi->ErrorResilliantMode && cpi->CurrentFrame == 1)
        memcpy(cpi->FirstFrameDcProbs, cpi->pb.DcProbs, sizeof(cpi->FirstFrameDcProbs));

    // Scan bands
    if ((cpi->pb.Configuration.Interlaced || cpi->AllowScanOrderUpdates) && !cpi->ErrorResilliantMode)
    {
        VP6_EncodeBool(bc, 1, 128);

        for (i = 1; i < BLOCK_SIZE; i++)
        {
            if (cpi->NewScanOrderBands[i] != cpi->pb.ScanBands[i])
            {
                VP6_EncodeBool(bc, 1, ScanBandUpdateProbs[i]);
                AddBitsToBuffer(bc, cpi->NewScanOrderBands[i], 4);
                cpi->pb.ScanBands[i] = cpi->NewScanOrderBands[i];
                scanupdates[i][1]++;
            }
            else
            {
                VP6_EncodeBool(bc, 0, ScanBandUpdateProbs[i]);
                scanupdates[i][0]++;
            }
        }
    }
    else
    {
        VP6_EncodeBool(bc, 0, 128);
    }

    // Zero-run probabilities
    if (FrameType == BASE_FRAME)
        memcpy(cpi->pb.ZeroRunProbs, ZeroRunProbDefaults, sizeof(cpi->pb.ZeroRunProbs));

    memcpy(cpi->FrameZrlProbs, cpi->pb.ZeroRunProbs, sizeof(cpi->FrameZrlProbs));
    if (!cpi->ErrorResilliantMode)
        GetOptimalFrameZrlProbs(cpi);

    for (i = 0; i < ZRL_BANDS; i++)
    {
        for (j = 0; j < ZERO_RUN_PROB_CASES; j++)
        {
            Savings = BRANCH_COST(cpi->pb.ZeroRunProbs[i][j], cpi->FrameZrlBranchHits[i][j]) -
                      BRANCH_COST(cpi->FrameZrlProbs[i][j], cpi->FrameZrlBranchHits[i][j]);
            if (Savings > (INT32)((VP6_ProbCost[255 - ZrlUpdateProbs[i][j]] >> 8) + ZRL_UPDATE_BITS))
            {
                VP6_EncodeBool(bc, 1, ZrlUpdateProbs[i][j]);
                AddBitsToBuffer(bc, cpi->FrameZrlProbs[i][j] >> 1, 7);
                cpi->pb.ZeroRunProbs[i][j] = (UINT8)(cpi->FrameZrlProbs[i][j] & 0xFE);
                cpi->pb.ZeroRunProbs[i][j] += (cpi->pb.ZeroRunProbs[i][j] == 0);
            }
            else
            {
                VP6_EncodeBool(bc, 0, ZrlUpdateProbs[i][j]);
            }
        }
    }

    // AC node probabilities
    for (Prec = 0; Prec < PREC_CASES; Prec++)
    {
        for (Plane = 0; Plane < 2; Plane++)
        {
            for (Band = 0; Band < VP6_AC_BANDS; Band++)
            {
                ConvertDistribution(cpi, cpi->FrameAcTokenDist[Prec][Plane][Band], Probs, BranchChoices);

                if (FrameType == BASE_FRAME)
                    memcpy(&cpi->pb.AcProbs[ACProbOffset(Plane, Prec, Band, 0)], LastProb, MAX_ENTROPY_TOKENS - 1);

                for (i = 0; i < MAX_ENTROPY_TOKENS - 1; i++)
                {
                    UINT8 OldProb = cpi->pb.AcProbs[ACProbOffset(Plane, Prec, Band, i)];

                    Savings = BRANCH_COST(OldProb, BranchChoices[i]) - BRANCH_COST(Probs[i], BranchChoices[i]);
                    if (Savings > (INT32)((VP6_ProbCost[255 - VP6_AcUpdateProbs[Prec][Plane][Band][i]] >> 8) +
                                          NODE_UPDATE_BITS))
                    {
                        VP6_EncodeBool(bc, 1, VP6_AcUpdateProbs[Prec][Plane][Band][i]);
                        AddBitsToBuffer(bc, Probs[i] >> 1, 7);
                        cpi->pb.AcProbs[ACProbOffset(Plane, Prec, Band, i)] = Probs[i];
                        LastProb[i] = Probs[i];
                    }
                    else
                    {
                        VP6_EncodeBool(bc, 0, VP6_AcUpdateProbs[Prec][Plane][Band][i]);
                    }
                }
            }
        }
    }

    if (cpi->ErrorResilliantMode && cpi->CurrentFrame == 1)
        memcpy(cpi->FirstFrameAcProbs, cpi->pb.AcProbs, sizeof(cpi->FirstFrameAcProbs));
}

/**
  \brief The probability updates of an error resilient inter frame: only a fixed few DC and AC nodes (the first
         ones of the luma and chroma trees, in the first bands) are sent, always, from this frame's statistics;
         no scan band or zero-run updates.
  \param cpi  The encoder instance.
*/
// 0x83CF1F78
void UpdateContextProbs2(CP_INSTANCE *cpi)
{
    UINT32 i;
    UINT32 Plane;
    UINT32 Band;
    INT32 Prec;
    UINT8 ActiveDcNodes[2] = { 3, 2 };
    UINT8 Probs[MAX_ENTROPY_TOKENS - 1];
    UINT32 BranchChoices[MAX_ENTROPY_TOKENS - 1][2];
    UINT8 ActiveAcNodes[PREC_CASES][2] = { { 1, 1 }, { 2, 0 }, { 1, 0 } };
    UINT8 ActiveAcBands[PREC_CASES][2] = { { 1, 1 }, { 1, 0 }, { 1, 0 } };
    BOOL_CODER *bc = &cpi->bc;

    // DC node probabilities: the active nodes always, the others never
    for (Plane = 0; Plane < 2; Plane++)
    {
        ConvertDistribution(cpi, cpi->FrameDcTokenDist[Plane], Probs, BranchChoices);

        for (i = 0; i < ActiveDcNodes[Plane]; i++)
        {
            VP6_EncodeBool(bc, 1, VP6_DcUpdateProbs[Plane][i]);
            AddBitsToBuffer(bc, Probs[i] >> 1, 7);
            cpi->pb.DcProbs[DCProbOffset(Plane, i)] = Probs[i];
        }

        for (i = ActiveDcNodes[Plane]; i < MAX_ENTROPY_TOKENS - 1; i++)
            VP6_EncodeBool(bc, 0, VP6_DcUpdateProbs[Plane][i]);
    }

    // No scan band updates
    VP6_EncodeBool(bc, 0, 128);

    // No zero-run updates
    for (Plane = 0; Plane < ZRL_BANDS; Plane++)
    {
        for (i = 0; i < ZERO_RUN_PROB_CASES; i++)
            VP6_EncodeBool(bc, 0, ZrlUpdateProbs[Plane][i]);
    }

    // AC node probabilities: the active nodes of the active bands always, the others never
    for (Prec = 0; Prec < PREC_CASES; Prec++)
    {
        for (Plane = 0; Plane < 2; Plane++)
        {
            for (Band = 0; Band < ActiveAcBands[Prec][Plane]; Band++)
            {
                ConvertDistribution(cpi, cpi->FrameAcTokenDist[Prec][Plane][Band], Probs, BranchChoices);

                for (i = 0; i < ActiveAcNodes[Prec][Plane]; i++)
                {
                    VP6_EncodeBool(bc, 1, VP6_AcUpdateProbs[Prec][Plane][Band][i]);
                    AddBitsToBuffer(bc, Probs[i] >> 1, 7);
                    cpi->pb.AcProbs[ACProbOffset(Plane, Prec, Band, i)] = Probs[i];
                }

                for (i = ActiveAcNodes[Prec][Plane]; i < MAX_ENTROPY_TOKENS - 1; i++)
                    VP6_EncodeBool(bc, 0, VP6_AcUpdateProbs[Prec][Plane][Band][i]);
            }

            for (Band = ActiveAcBands[Prec][Plane]; Band < VP6_AC_BANDS; Band++)
            {
                for (i = 0; i < MAX_ENTROPY_TOKENS - 1; i++)
                    VP6_EncodeBool(bc, 0, VP6_AcUpdateProbs[Prec][Plane][Band][i]);
            }
        }
    }
}

/**
  \brief The probability updates of an error resilient key frame after the first: the first frame's probabilities
         again, coded as a key frame's updates (each value that differs from the last one sent for the node), with
         the default zero-run probabilities and no scan band changes.
  \param cpi  The encoder instance.
*/
// 0x83CF22A8
void UpdateContextProbs3(CP_INSTANCE *cpi)
{
    UINT32 i;
    UINT32 Plane;
    UINT32 Band;
    INT32 Prec;
    UINT8 LastProb[MAX_ENTROPY_TOKENS - 1];
    BOOL_CODER *bc = &cpi->bc;

    memset(LastProb, 128, MAX_ENTROPY_TOKENS - 1);

    // DC node probabilities
    memcpy(cpi->pb.DcProbs, cpi->FirstFrameDcProbs, sizeof(cpi->pb.DcProbs));

    for (Plane = 0; Plane < 2; Plane++)
    {
        for (i = 0; i < MAX_ENTROPY_TOKENS - 1; i++)
        {
            UINT8 Prob = cpi->pb.DcProbs[DCProbOffset(Plane, i)];

            if (Prob != LastProb[i])
            {
                VP6_EncodeBool(bc, 1, VP6_DcUpdateProbs[Plane][i]);
                AddBitsToBuffer(bc, Prob >> 1, 7);
                LastProb[i] = Prob;
            }
            else
            {
                VP6_EncodeBool(bc, 0, VP6_DcUpdateProbs[Plane][i]);
            }
        }
    }

    // No scan band updates
    memcpy(cpi->pb.ZeroRunProbs, ZeroRunProbDefaults, sizeof(cpi->pb.ZeroRunProbs));
    VP6_EncodeBool(bc, 0, 128);

    // Zero-run probabilities: the defaults
    for (Plane = 0; Plane < ZRL_BANDS; Plane++)
    {
        for (i = 0; i < ZERO_RUN_PROB_CASES; i++)
            VP6_EncodeBool(bc, 0, ZrlUpdateProbs[Plane][i]);
    }

    // AC node probabilities
    memcpy(cpi->pb.AcProbs, cpi->FirstFrameAcProbs, sizeof(cpi->pb.AcProbs));

    for (Prec = 0; Prec < PREC_CASES; Prec++)
    {
        for (Plane = 0; Plane < 2; Plane++)
        {
            for (Band = 0; Band < VP6_AC_BANDS; Band++)
            {
                for (i = 0; i < MAX_ENTROPY_TOKENS - 1; i++)
                {
                    UINT8 Prob = cpi->pb.AcProbs[ACProbOffset(Plane, Prec, Band, i)];

                    if (Prob != LastProb[i])
                    {
                        VP6_EncodeBool(bc, 1, VP6_AcUpdateProbs[Prec][Plane][Band][i]);
                        AddBitsToBuffer(bc, Prob >> 1, 7);
                        LastProb[i] = Prob;
                    }
                    else
                    {
                        VP6_EncodeBool(bc, 0, VP6_AcUpdateProbs[Prec][Plane][Band][i]);
                    }
                }
            }
        }
    }
}

/**
  \brief Codes the probability updates and the macroblocks of a frame whose tokens are Huffman coded: per macroblock
         the interlace flag and (inter frames) mode and motion vectors in the first partition, the tokens of its six
         blocks in the Huffman partition (DC tree per plane, AC trees per preceding token, plane and band).
  \param cpi  The encoder instance.
*/
// 0x83CF24D0
void PackHuffmanCoeffs(CP_INSTANCE *cpi)
{
    UINT32 MBrow;
    UINT32 MBcol;
    UINT32 Block;
    UINT32 Plane;
    UINT8 Prec;
    UINT32 Band;
    UINT32 ZrlBand;
    UINT8 FrameType;
    UINT8 prob;
    UINT8 coef;
    _TOKENEXTRA *TokenExtra;
    BOOL_CODER *bc = &cpi->bc;

    FrameType = VP6_GetFrameType(&cpi->pb);

    if (cpi->ErrorResilliantMode)
    {
        if (FrameType == BASE_FRAME)
        {
            if (cpi->CurrentFrame != 1)
                UpdateContextProbs3(cpi);
            else
                UpdateContextProbs(cpi);
        }
        else
        {
            UpdateContextProbs2(cpi);
        }
    }
    else
    {
        UpdateContextProbs(cpi);
    }

    VP6_ConfigureContexts(&cpi->pb);

    if (cpi->pb.Configuration.Interlaced)
        AddBitsToBuffer(bc, cpi->pb.probInterlaced, 8);

    ConvertBoolTrees(&cpi->pb);

    TokenExtra = cpi->CoeffTokens;

    for (MBrow = BORDER_MBS; MBrow < cpi->pb.MBRows - BORDER_MBS; MBrow++)
    {
        for (MBcol = BORDER_MBS; MBcol < cpi->pb.MBCols - BORDER_MBS; MBcol++)
        {
            // The interlace flag's probability leans towards the left macroblock's flag
            prob = (UINT8)cpi->pb.probInterlaced;
            if (MBcol > BORDER_MBS)
            {
                if (cpi->pb.MBInterlaced[MBrow * cpi->pb.MBCols + MBcol - 1])
                    prob = prob - (prob >> 1);
                else
                    prob = (UINT8)(prob + ((256 - prob) >> 1));
            }

            if (cpi->pb.Configuration.Interlaced)
                VP6_EncodeBool(bc, cpi->pb.MBInterlaced[MBrow * cpi->pb.MBCols + MBcol], prob);

            if (cpi->pb.FrameType != BASE_FRAME)
                encodeModeAndMotionVector(cpi, MBrow, MBcol);

            for (Block = 0; Block < 6; Block++)
            {
                Plane = (Block > 3);

                // DC
                coef = 0;
                VP6AddHuffmanToken(cpi, TokenExtra, cpi->pb.DcHuffCode[Plane], cpi->pb.DcHuffLength[Plane],
                                   cpi->pb.ZeroHuffCode[0], cpi->pb.ZeroHuffLength[0], &coef);
                Prec = VP6_PrevTokenIndex[TokenExtra->Token];
                TokenExtra++;

                // AC, up to the end of block
                coef = 1;
                do
                {
                    // Zero runs from position 6 on use the second zero-run tree
                    ZrlBand = (coef >= 6);
                    Band = VP6_CoeffToBand[coef];
                    if (Band >= VP6_HUFF_AC_BANDS)
                        Band = VP6_HUFF_AC_BANDS - 1;

                    VP6AddHuffmanToken(cpi, TokenExtra, cpi->pb.AcHuffCode[Prec][Plane][Band],
                                       cpi->pb.AcHuffLength[Prec][Plane][Band], cpi->pb.ZeroHuffCode[ZrlBand],
                                       cpi->pb.ZeroHuffLength[ZrlBand], &coef);
                    Prec = VP6_PrevTokenIndex[TokenExtra->Token];
                    if (TokenExtra->Token == DCT_EOB_TOKEN)
                        coef = BLOCK_SIZE;
                    TokenExtra++;
                    coef++;
                }
                while (coef < BLOCK_SIZE);
            }
        }
    }
}

/**
  \brief Codes the probability updates and the macroblocks of a frame whose tokens are boolean coded: per macroblock
         the interlace flag and (inter frames) mode and motion vectors in the first partition, the tokens of its six
         blocks in the second partition (DC with the probabilities of its above/left context, AC with those of the
         preceding token, plane and band).
  \param cpi  The encoder instance.
*/
// 0x83CF27B8
void PackArithmeticCoeffs(CP_INSTANCE *cpi)
{
    UINT32 MBrow;
    UINT32 MBcol;
    UINT32 Block;
    UINT32 Plane;
    UINT8 Prec;
    UINT8 prob;
    UINT8 coef;
    UINT8 *AcProbsPtr;
    _TOKENEXTRA *TokenExtra;
    BOOL_CODER *bc = &cpi->bc;
    UINT8 FrameType = VP6_GetFrameType(&cpi->pb);
    BOOL_CODER *bc2 = &cpi->bc2;

    if (cpi->ErrorResilliantMode)
    {
        if (FrameType == BASE_FRAME)
        {
            if (cpi->CurrentFrame != 1)
                UpdateContextProbs3(cpi);
            else
                UpdateContextProbs(cpi);
        }
        else
        {
            UpdateContextProbs2(cpi);
        }
    }
    else
    {
        UpdateContextProbs(cpi);
    }

    VP6_ConfigureContexts(&cpi->pb);

    if (cpi->pb.Configuration.Interlaced)
        AddBitsToBuffer(bc, cpi->pb.probInterlaced, 8);

    TokenExtra = cpi->CoeffTokens;

    for (MBrow = BORDER_MBS; MBrow < cpi->pb.MBRows - BORDER_MBS; MBrow++)
    {
        for (MBcol = BORDER_MBS; MBcol < cpi->pb.MBCols - BORDER_MBS; MBcol++)
        {
            // The interlace flag's probability leans towards the left macroblock's flag
            prob = (UINT8)cpi->pb.probInterlaced;
            if (MBcol > BORDER_MBS)
            {
                if (cpi->pb.MBInterlaced[MBrow * cpi->pb.MBCols + MBcol - 1])
                    prob = prob - (prob >> 1);
                else
                    prob = (UINT8)(prob + ((256 - prob) >> 1));
            }

            if (cpi->pb.Configuration.Interlaced)
                VP6_EncodeBool(bc, cpi->pb.MBInterlaced[MBrow * cpi->pb.MBCols + MBcol], prob);

            if (cpi->pb.FrameType != BASE_FRAME)
                encodeModeAndMotionVector(cpi, MBrow, MBcol);

            for (Block = 0; Block < 6; Block++)
            {
                Plane = (Block > 3);

                // DC: nodes 0 to 4 depend on how many of the left and above blocks start with a nonzero token
                coef = 0;
                VP6AddToken(cpi, bc2, TokenExtra, &cpi->pb.DcProbs[DCProbOffset(Plane, 0)],
                            cpi->pb.DcNodeContexts[Plane][TokenExtra->LastTokenL + TokenExtra->LastTokenA],
                            cpi->pb.ZeroRunProbs[0], &coef, 0);
                Prec = VP6_PrevTokenIndex[TokenExtra->Token];
                TokenExtra++;

                // AC, up to the end of block
                coef = 1;
                do
                {
                    AcProbsPtr = &cpi->pb.AcProbs[ACProbOffset(Plane, Prec, VP6_CoeffToBand[coef], 0)];

                    VP6AddToken(cpi, bc2, TokenExtra, AcProbsPtr, AcProbsPtr, cpi->pb.ZeroRunProbs[coef >= 6],
                                &coef, (coef > 1 && Prec == 0));
                    Prec = VP6_PrevTokenIndex[TokenExtra->Token];
                    if (TokenExtra->Token == DCT_EOB_TOKEN)
                        coef = BLOCK_SIZE;
                    TokenExtra++;
                    coef++;
                }
                while (coef < BLOCK_SIZE);
            }
        }
    }
}

/**
  \brief Packs the coded frame: the header, the probability updates, modes and motion vectors and the tokens, then
         the second partition (Huffman or boolean coded tokens) copied after the first one, whose end the raw
         header records as the partition offset.
  \param cpi  The encoder instance.
*/
// 0x83CF2A98
void PackCodedVideo(CP_INSTANCE *cpi)
{
    BOOL_CODER *bc = &cpi->bc;
    RAW_BUFFER *buf = &cpi->RawBuffer;
    int KeyFrame = (cpi->pb.FrameType == BASE_FRAME);
    UINT32 Buff2Offset;

    // The raw header bits, then the first partition after them (4 bytes of raw bits in a key frame, 3 in an inter
    // frame)
    InitAddRawBitsToBuffer(buf, cpi->pb.DataOutputInPtr);
    VP6_StartEncode(bc, cpi->pb.DataOutputInPtr + (KeyFrame ? 4 : 3));

    if (cpi->pb.UseHuffman)
        InitAddRawBitsToBuffer(&cpi->pb.HuffBuffer, cpi->OutputBuffer2);
    else
        VP6_StartEncode(&cpi->bc2, cpi->OutputBuffer2);

    bc->MeasureCost = 0;

    // The Huffman trees are built from the second token distribution
    if (cpi->pb.UseHuffman)
    {
        memcpy(cpi->FrameDcTokenDist, cpi->FrameDcTokenDist2, sizeof(cpi->FrameDcTokenDist));
        memcpy(cpi->FrameAcTokenDist, cpi->FrameAcTokenDist2, sizeof(cpi->FrameAcTokenDist));
    }

    WriteFrameHeader(cpi);

    if (!KeyFrame)
    {
        if (cpi->ErrorResilliantMode)
        {
            UpdateModeProbs(cpi);
            BuildandPackMvTree2(cpi);
        }
        else
        {
            UpdateModeProbs(cpi);
            BuildandPackMvTree(cpi);
        }
    }

    if (cpi->pb.UseHuffman)
        PackHuffmanCoeffs(cpi);
    else
        PackArithmeticCoeffs(cpi);

    VP6_StopEncode(bc);

    // The second partition starts after the first
    Buff2Offset = bc->pos + 4;
    AddRawBitsToBuffer(buf, Buff2Offset, 16);

    if (cpi->pb.UseHuffman)
    {
        EndAddRawBitsToBuffer(&cpi->pb.HuffBuffer);
        cpi->ThisFrameSize = (Buff2Offset + cpi->pb.HuffBuffer.pos) * 8;
        memcpy(cpi->RawBuffer.Buffer + Buff2Offset, cpi->pb.HuffBuffer.Buffer, cpi->pb.HuffBuffer.pos);
    }
    else
    {
        VP6_StopEncode(&cpi->bc2);
        cpi->ThisFrameSize = (Buff2Offset + cpi->bc2.pos) * 8;
        memcpy(cpi->pb.DataOutputInPtr + Buff2Offset, cpi->bc2.buffer, cpi->bc2.pos);
    }

    EndAddRawBitsToBuffer(buf);
}
