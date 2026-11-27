// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 frame decoder's token side: the scan order and probability updates of the frame header, the Huffman
/// tables derived from the probabilities, the block contexts, the boolean-coded token reader and the macroblock loop.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's; the tables are the binary's data).

#include "vp6/type_aliases.h"

#include <string.h>

#include "pbdll.h"
#include "TokenEntropy.h"
#include "decodemode.h"
#include "decodemv.h"

/// The value range of a token (16 bytes): its smallest magnitude, the index of its highest extra bit (-1: none) and
/// the probability of each extra bit, lowest bit first.
struct TOKENEXTRABITS
{
    unsigned short MinVal;
    short Length;
    unsigned char Probs[11];
};

/// Value ranges of the tokens (0x8253D9F8).
static const TOKENEXTRABITS VP6_TokenExtraBits2[MAX_ENTROPY_TOKENS] =
{
    {  0, -1, {   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 } },   // ZERO_TOKEN
    {  1,  0, {   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 } },   // ONE_TOKEN
    {  2,  0, {   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 } },   // TWO_TOKEN
    {  3,  0, {   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 } },   // THREE_TOKEN
    {  4,  0, {   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 } },   // FOUR_TOKEN
    {  5,  0, { 159,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 } },   // DCT_VAL_CATEGORY1
    {  7,  1, { 145, 165,   0,   0,   0,   0,   0,   0,   0,   0,   0 } },   // DCT_VAL_CATEGORY2
    { 11,  2, { 140, 148, 173,   0,   0,   0,   0,   0,   0,   0,   0 } },   // DCT_VAL_CATEGORY3
    { 19,  3, { 135, 140, 155, 176,   0,   0,   0,   0,   0,   0,   0 } },   // DCT_VAL_CATEGORY4
    { 35,  4, { 130, 134, 141, 157, 180,   0,   0,   0,   0,   0,   0 } },   // DCT_VAL_CATEGORY5
    { 67, 10, { 129, 130, 133, 140, 153, 177, 196, 230, 243, 254, 254 } },   // DCT_VAL_CATEGORY6
    {  0, -1, {   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 } },   // DCT_EOB_TOKEN
};

/// The probability band of each coefficient position (0x8253DAB8); the DC position has none.
const int VP6_CoeffToBand[BLOCK_SIZE] =
{
    -1, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3,
     3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
     4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
     5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
};

/// The macroblock row VP6_DecodeFrameMbs is decoding (points at its loop counter; for inspection in a debugger).
UINT32 *pMBrow;

/**
  \brief Decodes one bit of probability 1/2 (decodembs.c's own copy of VP6_DecodeBool128).
  \param br  The decoder.
  \return    The bit.
*/
// 0x83CD23F0
static int nDecodeBool128(BOOL_CODER *br)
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

/**
  \brief Builds the scan order from the scan bands: DC first, then the positions of band 0, band 1 ... each in
         zig-zag order, and for every scan index the end-of-block offset (one past the highest zig-zag position up to
         that index).
  \param pbi        The decoder instance (ModifiedScanOrder and EobOffsetTable are written).
  \param ScanBands  The band of each zig-zag position.
*/
// 0x83CD2470
void BuildScanOrder(PB_INSTANCE *pbi, UINT8 *ScanBands)
{
    UINT32 i;
    UINT32 j;
    UINT32 ScanOrderIndex = 1;
    UINT32 MaxOffset;

    pbi->ModifiedScanOrder[0] = 0;

    for (i = 0; i < SCAN_ORDER_BANDS; i++)
    {
        for (j = 1; j < BLOCK_SIZE; j++)
        {
            if (ScanBands[j] == i)
            {
                pbi->ModifiedScanOrder[ScanOrderIndex] = (UINT8)j;
                ScanOrderIndex++;
            }
        }
    }

    MaxOffset = 0;
    for (i = 0; i < BLOCK_SIZE; i++)
    {
        if (pbi->ModifiedScanOrder[i] > MaxOffset)
            MaxOffset = pbi->ModifiedScanOrder[i];

        pbi->EobOffsetTable[i] = (UINT8)(MaxOffset + 1);
    }
}

/**
  \brief Converts the node probabilities of the token tree into the probability of each token (out of 256), for
         building a Huffman code.
  \param BoolTreeProbs  The 11 node probabilities.
  \param HuffProbs      Receives the 12 token probabilities.
*/
// 0x83CD2530
void BoolTreeToHuffCodes(UINT8 *BoolTreeProbs, UINT32 *HuffProbs)
{
    UINT32 Prob;
    UINT32 Prob1;

    HuffProbs[DCT_EOB_TOKEN] = ((UINT32)BoolTreeProbs[0] * BoolTreeProbs[1]) >> 8;
    HuffProbs[ZERO_TOKEN] = ((UINT32)BoolTreeProbs[0] * (255 - BoolTreeProbs[1])) >> 8;

    Prob = 255 - BoolTreeProbs[0];
    HuffProbs[ONE_TOKEN] = (Prob * BoolTreeProbs[2]) >> 8;

    Prob = (Prob * (255 - BoolTreeProbs[2])) >> 8;
    Prob1 = (Prob * BoolTreeProbs[3]) >> 8;
    HuffProbs[TWO_TOKEN] = (Prob1 * BoolTreeProbs[4]) >> 8;
    Prob1 = (Prob1 * (255 - BoolTreeProbs[4])) >> 8;
    HuffProbs[THREE_TOKEN] = (Prob1 * BoolTreeProbs[5]) >> 8;
    HuffProbs[FOUR_TOKEN] = (Prob1 * (255 - BoolTreeProbs[5])) >> 8;

    Prob = (Prob * (255 - BoolTreeProbs[3])) >> 8;
    Prob1 = (Prob * BoolTreeProbs[6]) >> 8;
    HuffProbs[DCT_VAL_CATEGORY1] = (Prob1 * BoolTreeProbs[7]) >> 8;
    HuffProbs[DCT_VAL_CATEGORY2] = (Prob1 * (255 - BoolTreeProbs[7])) >> 8;

    Prob = (Prob * (255 - BoolTreeProbs[6])) >> 8;
    Prob1 = (Prob * BoolTreeProbs[8]) >> 8;
    HuffProbs[DCT_VAL_CATEGORY3] = (Prob1 * BoolTreeProbs[9]) >> 8;
    HuffProbs[DCT_VAL_CATEGORY4] = (Prob1 * (255 - BoolTreeProbs[9])) >> 8;

    Prob = (Prob * (255 - BoolTreeProbs[8])) >> 8;
    HuffProbs[DCT_VAL_CATEGORY5] = (Prob * BoolTreeProbs[10]) >> 8;
    HuffProbs[DCT_VAL_CATEGORY6] = (Prob * (255 - BoolTreeProbs[10])) >> 8;
}

/**
  \brief Converts the node probabilities of the zero-run tree into the probability of each run length class.
  \param BoolTreeProbs  The zero-run node probabilities.
  \param HuffProbs      Receives the 9 class probabilities (runs 1, 2, 3, 4, 5, 6, 7, 8, longer).
*/
// 0x83CD2690
void ZerosBoolTreeToHuffCodes(UINT8 *BoolTreeProbs, UINT32 *HuffProbs)
{
    UINT32 Prob;

    Prob = ((UINT32)BoolTreeProbs[0] * BoolTreeProbs[1]) >> 8;
    HuffProbs[0] = (Prob * BoolTreeProbs[2]) >> 8;
    HuffProbs[1] = (Prob * (255 - BoolTreeProbs[2])) >> 8;

    Prob = ((UINT32)BoolTreeProbs[0] * (255 - BoolTreeProbs[1])) >> 8;
    HuffProbs[2] = (Prob * BoolTreeProbs[3]) >> 8;
    HuffProbs[3] = (Prob * (255 - BoolTreeProbs[3])) >> 8;

    Prob = ((((255 - BoolTreeProbs[0]) * (UINT32)BoolTreeProbs[4]) >> 8) * BoolTreeProbs[5]) >> 8;
    HuffProbs[4] = (Prob * BoolTreeProbs[6]) >> 8;
    HuffProbs[5] = (Prob * (255 - BoolTreeProbs[6])) >> 8;

    Prob = ((((255 - BoolTreeProbs[0]) * (UINT32)BoolTreeProbs[4]) >> 8) * (255 - BoolTreeProbs[5])) >> 8;
    HuffProbs[6] = (Prob * BoolTreeProbs[7]) >> 8;
    HuffProbs[7] = (Prob * (255 - BoolTreeProbs[7])) >> 8;

    HuffProbs[8] = ((UINT32)(255 - BoolTreeProbs[0]) * (255 - BoolTreeProbs[4])) >> 8;
}

/**
  \brief Builds the Huffman trees and lookup tables of the DC, zero-run and AC tokens from the current probabilities
         (frames coded with Huffman tokens); the encoder also needs the code arrays.
  \param pbi  The decoder instance.
*/
// 0x83CD27A8
void ConvertBoolTrees(PB_INSTANCE *pbi)
{
    UINT32 i;
    UINT32 Plane;
    UINT32 Band;
    INT32 Prec;

    // The encoder (which uses this decoder for its reconstruction) also needs the codes themselves.
    if (pbi->UsingEncoder)
    {
        for (Plane = 0; Plane < 2; Plane++)
        {
            BoolTreeToHuffCodes(pbi->DcProbs + DCProbOffset(Plane, 0), pbi->DcHuffProbs[Plane]);
            VP6_BuildHuffTree(pbi->DcHuffTree[Plane], pbi->DcHuffProbs[Plane], MAX_ENTROPY_TOKENS);
            VP6_BuildHuffLookupTable(pbi->DcHuffTree[Plane], pbi->DcHuffLUT[Plane]);
            VP6_BuildDCUnpackLookupTable(pbi->DcHuffTree[Plane], pbi->DcUnpackLUT[Plane]);
            VP6_CreateCodeArray(pbi->DcHuffTree[Plane], 0, pbi->DcHuffCode[Plane], pbi->DcHuffLength[Plane], 0, 0);
        }

        for (i = 0; i < ZRL_BANDS; i++)
        {
            ZerosBoolTreeToHuffCodes(pbi->ZeroRunProbs[i], pbi->ZeroHuffProbs[i]);
            VP6_BuildHuffTree(pbi->ZeroHuffTree[i], pbi->ZeroHuffProbs[i], 9);
            VP6_BuildHuffLookupTable(pbi->ZeroHuffTree[i], pbi->ZeroHuffLUT[i]);
            VP6_CreateCodeArray(pbi->ZeroHuffTree[i], 0, pbi->ZeroHuffCode[i], pbi->ZeroHuffLength[i], 0, 0);
        }

        for (Prec = 0; Prec < PREC_CASES; Prec++)
        {
            for (Plane = 0; Plane < 2; Plane++)
            {
                for (Band = 0; Band < VP6_AC_BANDS; Band++)
                {
                    BoolTreeToHuffCodes(pbi->AcProbs + ACProbOffset(Plane, Prec, Band, 0),
                                        pbi->AcHuffProbs[Prec][Plane][Band]);
                    VP6_BuildHuffTree(pbi->AcHuffTree[Prec][Plane][Band], pbi->AcHuffProbs[Prec][Plane][Band],
                                      MAX_ENTROPY_TOKENS);
                    VP6_BuildHuffLookupTable(pbi->AcHuffTree[Prec][Plane][Band], pbi->AcHuffLUT[Prec][Plane][Band]);
                    VP6_CreateCodeArray(pbi->AcHuffTree[Prec][Plane][Band], 0, pbi->AcHuffCode[Prec][Plane][Band],
                                        pbi->AcHuffLength[Prec][Plane][Band], 0, 0);
                }
            }
        }
    }
    else
    {
        for (Plane = 0; Plane < 2; Plane++)
        {
            BoolTreeToHuffCodes(pbi->DcProbs + DCProbOffset(Plane, 0), pbi->DcHuffProbs[Plane]);
            VP6_BuildHuffTree(pbi->DcHuffTree[Plane], pbi->DcHuffProbs[Plane], MAX_ENTROPY_TOKENS);
            VP6_BuildHuffLookupTable(pbi->DcHuffTree[Plane], pbi->DcHuffLUT[Plane]);
            VP6_BuildDCUnpackLookupTable(pbi->DcHuffTree[Plane], pbi->DcUnpackLUT[Plane]);
        }

        for (i = 0; i < ZRL_BANDS; i++)
        {
            ZerosBoolTreeToHuffCodes(pbi->ZeroRunProbs[i], pbi->ZeroHuffProbs[i]);
            VP6_BuildHuffTree(pbi->ZeroHuffTree[i], pbi->ZeroHuffProbs[i], 9);
            VP6_BuildHuffLookupTable(pbi->ZeroHuffTree[i], pbi->ZeroHuffLUT[i]);
        }

        for (Prec = 0; Prec < PREC_CASES; Prec++)
        {
            for (Plane = 0; Plane < 2; Plane++)
            {
                for (Band = 0; Band < VP6_AC_BANDS; Band++)
                {
                    BoolTreeToHuffCodes(pbi->AcProbs + ACProbOffset(Plane, Prec, Band, 0),
                                        pbi->AcHuffProbs[Prec][Plane][Band]);
                    VP6_BuildHuffTree(pbi->AcHuffTree[Prec][Plane][Band], pbi->AcHuffProbs[Prec][Plane][Band],
                                      MAX_ENTROPY_TOKENS);
                    VP6_BuildHuffLookupTable(pbi->AcHuffTree[Prec][Plane][Band], pbi->AcHuffLUT[Prec][Plane][Band]);
                }
            }
        }
    }
}

/**
  \brief Reads the token probability updates of the frame header: DC node probabilities, scan bands, zero-run and AC
         node probabilities. A key frame resets the probabilities the header does not update (to 128, or the last
         value sent for the same node); an inter frame keeps them.
  \param pbi        The decoder instance (its first partition).
  \param FrameType  0 for a key frame.
*/
// 0x83CD2AA0
void VP6_ConfigureEntropyDecoder(PB_INSTANCE *pbi, UINT8 FrameType)
{
    UINT32 i;
    UINT32 j;
    UINT32 Plane;
    UINT32 Band;
    INT32 Prec;
    UINT8 LastProb[MAX_ENTROPY_TOKENS - 1];
    BOOL_CODER *br = &pbi->br;

    memset(LastProb, 128, MAX_ENTROPY_TOKENS - 1);

    // DC node probabilities (7 bits sent, never 0).
    for (Plane = 0; Plane < 2; Plane++)
    {
        for (i = 0; i < MAX_ENTROPY_TOKENS - 1; i++)
        {
            if (nDecodeBool(br, VP6_DcUpdateProbs[Plane][i]))
            {
                LastProb[i] = (UINT8)(VP6_bitread(br, 7) << 1);
                LastProb[i] += (LastProb[i] == 0);
                pbi->DcProbs[DCProbOffset(Plane, i)] = LastProb[i];
            }
            else if (FrameType == 0)
            {
                pbi->DcProbs[DCProbOffset(Plane, i)] = LastProb[i];
            }
        }
    }

    if (FrameType == 0)
        memcpy(pbi->ZeroRunProbs, ZeroRunProbDefaults, sizeof(pbi->ZeroRunProbs));

    // Scan bands
    if (nDecodeBool(br, 128))
    {
        for (i = 1; i < BLOCK_SIZE; i++)
        {
            if (nDecodeBool(br, ScanBandUpdateProbs[i]))
                pbi->ScanBands[i] = (UINT8)VP6_bitread(br, 4);
        }

        BuildScanOrder(pbi, pbi->ScanBands);
    }

    // Zero-run probabilities
    for (i = 0; i < ZRL_BANDS; i++)
    {
        for (j = 0; j < ZERO_RUN_PROB_CASES; j++)
        {
            if (nDecodeBool(br, ZrlUpdateProbs[i][j]))
            {
                pbi->ZeroRunProbs[i][j] = (UINT8)(VP6_bitread(br, 7) << 1);
                pbi->ZeroRunProbs[i][j] += (pbi->ZeroRunProbs[i][j] == 0);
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
                for (i = 0; i < MAX_ENTROPY_TOKENS - 1; i++)
                {
                    if (nDecodeBool(br, VP6_AcUpdateProbs[Prec][Plane][Band][i]))
                    {
                        LastProb[i] = (UINT8)(VP6_bitread(br, 7) << 1);
                        LastProb[i] += (LastProb[i] == 0);
                        pbi->AcProbs[ACProbOffset(Plane, Prec, Band, i)] = LastProb[i];
                    }
                    else if (FrameType == 0)
                    {
                        pbi->AcProbs[ACProbOffset(Plane, Prec, Band, i)] = LastProb[i];
                    }
                }
            }
        }
    }

    VP6_ConfigureContexts(pbi);
}

/**
  \brief Resets the left block contexts at the start of a macroblock row: no token, no mode, no reference frame.
  \param pbi  The decoder instance.
*/
// 0x83CD2DB0
void VP6_ResetLeftContext(PB_INSTANCE *pbi)
{
    memset((void *)&pbi->fc.LeftY[0], 0, sizeof(BLOCK_CONTEXT));
    memset((void *)&pbi->fc.LeftY[1], 0, sizeof(BLOCK_CONTEXT));
    memset((void *)&pbi->fc.LeftU, 0, sizeof(BLOCK_CONTEXT));
    memset((void *)&pbi->fc.LeftV, 0, sizeof(BLOCK_CONTEXT));

    pbi->fc.LeftY[0].Mode = (CODING_MODE)-1;
    pbi->fc.LeftY[1].Mode = (CODING_MODE)-1;
    pbi->fc.LeftU.Mode = (CODING_MODE)-1;
    pbi->fc.LeftV.Mode = (CODING_MODE)-1;

    // Frame 4 is none of the reference frames (VP6_Mode2Frame gives 0 .. 2).
    pbi->fc.LeftY[0].Frame = 4;
    pbi->fc.LeftY[1].Frame = 4;
    pbi->fc.LeftU.Frame = 4;
    pbi->fc.LeftV.Frame = 4;
}

/**
  \brief Resets the above block contexts at the start of a frame (the whole row, borders included) and the last DC
         values per reference frame (128 for the intra chroma planes, 0 otherwise).
  \param pbi  The decoder instance.
*/
// 0x83CD2E40
void VP6_ResetAboveContext(PB_INSTANCE *pbi)
{
    UINT32 i;

    for (i = 0; i < pbi->HFragments + 8; i++)
    {
        pbi->fc.AboveY[i].Mode = (CODING_MODE)-1;
        pbi->fc.AboveY[i].Frame = 4;
        pbi->fc.AboveY[i].Dc = 0;
        pbi->fc.AboveY[i].Token = 0;
    }

    for (i = 0; i < (pbi->HFragments >> 1) + 8; i++)
    {
        pbi->fc.AboveU[i].Mode = (CODING_MODE)-1;
        pbi->fc.AboveU[i].Frame = 4;
        pbi->fc.AboveU[i].Token = 0;
        pbi->fc.AboveU[i].Dc = 0;
        pbi->fc.AboveV[i].Mode = (CODING_MODE)-1;
        pbi->fc.AboveV[i].Frame = 4;
        pbi->fc.AboveV[i].Token = 0;
        pbi->fc.AboveV[i].Dc = 0;
    }

    pbi->fc.LastDcY[0] = 0;
    pbi->fc.LastDcU[0] = 128;
    pbi->fc.LastDcV[0] = 128;
    for (i = 1; i < 3; i++)
    {
        pbi->fc.LastDcY[i] = 0;
        pbi->fc.LastDcU[i] = 0;
        pbi->fc.LastDcV[i] = 0;
    }
}

/**
  \brief Records a decoded block in a neighbor context: its mode, DC value and reference frame.
  \param pbi  The decoder instance (the current macroblock).
  \param c    The context to update.
  \param bp   Which block of the macroblock.
*/
// 0x83CD2F68
void VP6_UpdateContext(PB_INSTANCE *pbi, BLOCK_CONTEXT *c, BLOCK_POSITION bp)
{
    c->Mode = pbi->mbi.BlockMode[bp];
    c->Dc = pbi->mbi.Coeffs[bp][0];
    c->Frame = (UINT8)VP6_Mode2Frame[pbi->mbi.Mode];
}

/**
  \brief Same as VP6_UpdateContext (the binary keeps both).
  \param pbi  The decoder instance (the current macroblock).
  \param c    The context to update.
  \param bp   Which block of the macroblock.
*/
// 0x83CD2FA8
void VP6_UpdateContextA(PB_INSTANCE *pbi, BLOCK_CONTEXT *c, BLOCK_POSITION bp)
{
    c->Mode = pbi->mbi.BlockMode[bp];
    c->Dc = pbi->mbi.Coeffs[bp][0];
    c->Frame = (UINT8)VP6_Mode2Frame[pbi->mbi.Mode];
}

/**
  \brief Reads the tokens of one block from the second (boolean-coded) partition into its coefficients: the DC token
         in the context of the above and left blocks, then the AC tokens and zero runs in scan order until the end
         of block.
  \param pbi        The decoder instance.
  \param CoeffData  The block's coefficients (in zig-zag order; only nonzero ones are written).
  \param Plane      0 for luma, 1 for chroma.
  \param Above      Context of the block above (its first token is updated).
  \param Left       Context of the block to the left (likewise).
  \return           The end-of-block offset in zig-zag order (EobOffsetTable of the last coded scan index).
*/
// 0x83CD2FE8
UINT8 VP6_ReadTokensPredictA(PB_INSTANCE *pbi, INT16 *CoeffData, UINT32 Plane, BLOCK_CONTEXT *Above,
                             BLOCK_CONTEXT *Left)
{
    INT32 token;
    INT32 SignBit;
    INT32 BitsCount;
    INT32 value;
    UINT32 ZeroRunCount;
    UINT8 PrecTokenIndex;
    UINT8 EncodedCoeffs;
    UINT8 *AcProbsPtr;
    UINT8 *ZeroRunProbPtr;
    BOOL_CODER *br = &pbi->br2;
    UINT8 *AcProbsBase = pbi->AcProbs + ACProbOffset(Plane, 0, 0, 0);
    UINT8 *BaselineProbsPtr = pbi->DcProbs + DCProbOffset(Plane, 0);
    UINT8 *ContextProbsPtr = pbi->DcNodeContexts[Plane][Above->Token + Left->Token];

    // DC: the first nodes' probabilities depend on how many neighbors start with a nonzero token. Each leaf decodes
    // the sign and stores the value (the sign is a bit of probability 1/2).
    if (!nDecodeBool(br, ContextProbsPtr[ZERO_CONTEXT_NODE]))
    {
        Above->Token = Left->Token = 0;
        PrecTokenIndex = 0;
    }
    else
    {
        Above->Token = Left->Token = 1;

        if (nDecodeBool(br, ContextProbsPtr[ONE_CONTEXT_NODE]))
        {
            PrecTokenIndex = 2;

            if (nDecodeBool(br, ContextProbsPtr[LOW_VAL_CONTEXT_NODE]))
            {
                if (nDecodeBool(br, BaselineProbsPtr[HIGH_LOW_CONTEXT_NODE]))
                {
                    if (nDecodeBool(br, BaselineProbsPtr[CAT_THREEFOUR_CONTEXT_NODE]))
                        token = DCT_VAL_CATEGORY5 + nDecodeBool(br, BaselineProbsPtr[CAT_FIVE_CONTEXT_NODE]);
                    else
                        token = DCT_VAL_CATEGORY3 + nDecodeBool(br, BaselineProbsPtr[CAT_THREE_CONTEXT_NODE]);
                }
                else
                {
                    token = DCT_VAL_CATEGORY1 + nDecodeBool(br, BaselineProbsPtr[CAT_ONE_CONTEXT_NODE]);
                }

                value = VP6_TokenExtraBits2[token].MinVal;
                BitsCount = VP6_TokenExtraBits2[token].Length;
                do
                {
                    value += nDecodeBool(br, VP6_TokenExtraBits2[token].Probs[BitsCount]) << BitsCount;
                    BitsCount--;
                }
                while (BitsCount >= 0);

                SignBit = nDecodeBool128(br);
                CoeffData[0] = (INT16)((value ^ -SignBit) + SignBit);
            }
            else
            {
                if (nDecodeBool(br, ContextProbsPtr[TWO_CONTEXT_NODE]))
                    value = THREE_TOKEN + nDecodeBool(br, BaselineProbsPtr[THREE_CONTEXT_NODE]);
                else
                    value = TWO_TOKEN;

                SignBit = nDecodeBool128(br);
                CoeffData[0] = (INT16)((value ^ -SignBit) + SignBit);
            }
        }
        else
        {
            PrecTokenIndex = 1;
            SignBit = nDecodeBool128(br);
            CoeffData[0] = (INT16)((1 ^ -SignBit) + SignBit);
        }
    }

    // AC: the probabilities depend on the band of the position and the class of the preceding token.
    EncodedCoeffs = 1;
    do
    {
        AcProbsPtr = AcProbsBase + ACProbOffset(0, PrecTokenIndex, VP6_CoeffToBand[EncodedCoeffs], 0);

        // After a zero run the next token cannot be zero (the run would have been longer), so that node is skipped.
        if ((EncodedCoeffs <= 1 || PrecTokenIndex != 0) && !nDecodeBool(br, AcProbsPtr[ZERO_CONTEXT_NODE]))
        {
            if (!nDecodeBool(br, AcProbsPtr[EOB_CONTEXT_NODE]))
            {
                EncodedCoeffs++;
                break;
            }

            // A run of zeros: 1 .. 8 from the tree, or 9 plus a 6-bit value.
            PrecTokenIndex = 0;
            ZeroRunProbPtr = pbi->ZeroRunProbs[EncodedCoeffs >= 6];

            if (!nDecodeBool(br, ZeroRunProbPtr[0]))
            {
                if (!nDecodeBool(br, ZeroRunProbPtr[1]))
                    ZeroRunCount = 1 + nDecodeBool(br, ZeroRunProbPtr[2]);
                else
                    ZeroRunCount = 3 + nDecodeBool(br, ZeroRunProbPtr[3]);
            }
            else if (!nDecodeBool(br, ZeroRunProbPtr[4]))
            {
                if (!nDecodeBool(br, ZeroRunProbPtr[5]))
                    ZeroRunCount = 5 + nDecodeBool(br, ZeroRunProbPtr[6]);
                else
                    ZeroRunCount = 7 + nDecodeBool(br, ZeroRunProbPtr[7]);
            }
            else
            {
                ZeroRunCount = nDecodeBool(br, ZeroRunProbPtr[8]);
                ZeroRunCount += nDecodeBool(br, ZeroRunProbPtr[9]) << 1;
                ZeroRunCount += nDecodeBool(br, ZeroRunProbPtr[10]) << 2;
                ZeroRunCount += nDecodeBool(br, ZeroRunProbPtr[11]) << 3;
                ZeroRunCount += nDecodeBool(br, ZeroRunProbPtr[12]) << 4;
                ZeroRunCount += nDecodeBool(br, ZeroRunProbPtr[13]) << 5;
                ZeroRunCount += 9;
            }

            EncodedCoeffs = (UINT8)(EncodedCoeffs + ZeroRunCount);
        }
        else
        {
            if (nDecodeBool(br, AcProbsPtr[ONE_CONTEXT_NODE]))
            {
                PrecTokenIndex = 2;

                if (nDecodeBool(br, AcProbsPtr[LOW_VAL_CONTEXT_NODE]))
                {
                    if (nDecodeBool(br, AcProbsPtr[HIGH_LOW_CONTEXT_NODE]))
                    {
                        if (nDecodeBool(br, AcProbsPtr[CAT_THREEFOUR_CONTEXT_NODE]))
                            token = DCT_VAL_CATEGORY5 + nDecodeBool(br, AcProbsPtr[CAT_FIVE_CONTEXT_NODE]);
                        else
                            token = DCT_VAL_CATEGORY3 + nDecodeBool(br, AcProbsPtr[CAT_THREE_CONTEXT_NODE]);
                    }
                    else
                    {
                        token = DCT_VAL_CATEGORY1 + nDecodeBool(br, AcProbsPtr[CAT_ONE_CONTEXT_NODE]);
                    }

                    value = VP6_TokenExtraBits2[token].MinVal;
                    BitsCount = VP6_TokenExtraBits2[token].Length;
                    do
                    {
                        value += nDecodeBool(br, VP6_TokenExtraBits2[token].Probs[BitsCount]) << BitsCount;
                        BitsCount--;
                    }
                    while (BitsCount >= 0);
                }
                else if (nDecodeBool(br, AcProbsPtr[TWO_CONTEXT_NODE]))
                {
                    value = THREE_TOKEN + nDecodeBool(br, AcProbsPtr[THREE_CONTEXT_NODE]);
                }
                else
                {
                    value = TWO_TOKEN;
                }

                SignBit = nDecodeBool128(br);
                CoeffData[pbi->ModifiedScanOrder[EncodedCoeffs]] = (INT16)((value ^ -SignBit) + SignBit);
            }
            else
            {
                PrecTokenIndex = 1;
                SignBit = nDecodeBool128(br);
                CoeffData[pbi->ModifiedScanOrder[EncodedCoeffs]] = (INT16)((1 ^ -SignBit) + SignBit);
            }

            EncodedCoeffs++;
        }
    }
    while (EncodedCoeffs < BLOCK_SIZE);

    return pbi->EobOffsetTable[(UINT8)(EncodedCoeffs - 1)];
}

/**
  \brief Decodes the macroblocks of a frame: sets up the mode, motion vector and token probabilities (defaults on a
         key frame, updates from the header), then decodes every macroblock inside the border, row by row.
  \param pbi  The decoder instance.
*/
// 0x83CD3568
void VP6_DecodeFrameMbs(PB_INSTANCE *pbi)
{
    UINT32 MBrow;
    UINT32 MBcol;
    UINT32 MBRows = pbi->MBRows;
    UINT32 MBCols = pbi->MBCols;

    pMBrow = &MBrow;

    if (pbi->FrameType != 0)
    {
        VP6_DecodeModeProbs(pbi);
        VP6_ConfigureMvEntropyDecoder(pbi, pbi->FrameType);
        pbi->LastMode = CODE_INTER_NO_MV;
    }
    else
    {
        // Key frame: default mode and motion vector probabilities and scan order.
        memcpy(pbi->probXmitted, VP6_BaselineXmittedProbs, sizeof(pbi->probXmitted));
        memcpy(pbi->IsMvShortProb, DefaultIsShortProbs, sizeof(pbi->IsMvShortProb));
        memcpy(pbi->MvShortProbs, DefaultMvShortProbs, sizeof(pbi->MvShortProbs));
        memcpy(pbi->MvSignProbs, DefaultSignProbs, sizeof(pbi->MvSignProbs));
        memcpy(pbi->MvSizeProbs, DefaultMvLongProbs, sizeof(pbi->MvSizeProbs));
        memset(pbi->predictionMode, 1, pbi->MacroBlocks);

        if (pbi->Configuration.Interlaced == 1)
            memcpy(pbi->ScanBands, DefaultInterlacedScanBands, sizeof(pbi->ScanBands));
        else
            memcpy(pbi->ScanBands, DefaultNonInterlacedScanBands, sizeof(pbi->ScanBands));

        BuildScanOrder(pbi, pbi->ScanBands);
    }

    VP6_ConfigureEntropyDecoder(pbi, pbi->FrameType);
    memcpy(pbi->MergedScanOrder, pbi->ModifiedScanOrder, BLOCK_SIZE);

    if (pbi->UseHuffman)
        ConvertBoolTrees(pbi);

    if (pbi->Configuration.Interlaced == 1)
        pbi->probInterlaced = (UINT8)VP6_bitread(&pbi->br, 8);

    VP6_ResetAboveContext(pbi);

    memset(pbi->mbi.Coeffs, 0, 6 * BLOCK_SIZE * sizeof(INT16));
    pbi->CurrentDcRunLen[0] = 0;
    pbi->CurrentDcRunLen[1] = 0;
    pbi->CurrentAc1RunLen[0] = 0;
    pbi->CurrentAc1RunLen[1] = 0;

    for (MBrow = BORDER_MBS; MBrow < MBRows - BORDER_MBS; MBrow++)
    {
        VP6_ResetLeftContext(pbi);

        for (MBcol = BORDER_MBS; MBcol < MBCols - BORDER_MBS; MBcol++)
            VP6_DecodeMacroBlock(pbi, MBrow, MBcol);
    }
}
