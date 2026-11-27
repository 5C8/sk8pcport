// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's macroblock mode coding: the modes of a four-vector macroblock's blocks, a macroblock's mode
/// against the last one (coded, or only measured), the frame header's mode probability update (codebook entry and
/// corrections), a macroblock's mode and motion vectors, and the mode cost estimates of the mode decision.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter and local
/// names are Skate 2's where it has them; ModeCodeArray and CodingMode are Skate 2's static names, which table each
/// one names is UNPROVEN).

#include <stdlib.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/decodemode.h"
#include "../../decode/cmn/decodemv.h"
#include "../../decode/cmn/TokenEntropy.h"
#include "encodemode.h"
#include "encodemv.h"

/// The cost of a boolean of probability Prob (VP6_ProbCost, rounded down 8 bits).
#define PROB_COST(Prob)         ((VP6_ProbCost[Prob] + 128) >> 8)

/// The mode tree below the "not the last mode" branch: per node its two children, each 2 * index + 1 for a mode (a
/// leaf) or 2 * index for another node.
static const UINT8 CodingMode[9][2] =
{
    { 2, 4 }, { 6, 8 }, { 10, 12 }, { 1, 5 }, { 7, 9 }, { 3, 15 }, { 14, 16 }, { 11, 13 }, { 17, 19 },
};

/// Per mode, the branches from the tree's root to its leaf, ended by 9.
static const UINT32 ModeCodeArray[MAX_MODES][7] =
{
    { 0, 0, 0, 9, 9, 9, 9 },    // CODE_INTER_NO_MV
    { 1, 0, 0, 9, 9, 9, 9 },    // CODE_INTRA
    { 0, 0, 1, 9, 9, 9, 9 },    // CODE_INTER_PLUS_MV
    { 0, 1, 0, 9, 9, 9, 9 },    // CODE_INTER_NEAREST_MV
    { 0, 1, 1, 9, 9, 9, 9 },    // CODE_INTER_NEAR_MV
    { 1, 1, 0, 0, 9, 9, 9 },    // CODE_USING_GOLDEN
    { 1, 1, 0, 1, 9, 9, 9 },    // CODE_GOLDEN_MV
    { 1, 0, 1, 9, 9, 9, 9 },    // CODE_INTER_FOURMV
    { 1, 1, 1, 0, 9, 9, 9 },    // CODE_GOLD_NEAREST_MV
    { 1, 1, 1, 1, 9, 9, 9 },    // CODE_GOLD_NEAR_MV
};

/**
  \brief Writes the mode of one luma block of a four-vector macroblock as two raw bits.
  \param cpi   The encoder instance.
  \param mode  CODE_INTER_NO_MV, CODE_INTER_PLUS_MV, CODE_INTER_NEAREST_MV or CODE_INTER_NEAR_MV.
*/
// 0x83CEDCB8
void encodeBlockMode(CP_INSTANCE *cpi, CODING_MODE mode)
{
    UINT32 choice = 0;

    switch (mode)
    {
    case CODE_INTER_NO_MV:
        choice = 0;
        break;
    case CODE_INTER_PLUS_MV:
        choice = 1;
        break;
    case CODE_INTER_NEAREST_MV:
        choice = 2;
        break;
    case CODE_INTER_NEAR_MV:
        choice = 3;
        break;
    default:
        break;
    }

    AddBitsToBuffer(&cpi->bc, choice, 2);
}

/**
  \brief Codes a macroblock's mode: whether it repeats the last macroblock's mode, otherwise its branches down the
         mode tree, with the probabilities of the mode context and the last mode.
  \param cpi       The encoder instance.
  \param lastmode  The last macroblock's mode.
  \param mode      The mode to code.
  \param type      The mode context.
*/
// 0x83CEDD20
void encodeMode(CP_INSTANCE *cpi, CODING_MODE lastmode, CODING_MODE mode, UINT32 type)
{
    UINT8 node = 0;
    UINT8 i;

    if (mode == lastmode)
    {
        VP6_EncodeBool(&cpi->bc, 1, cpi->pb.probModeSame[type][lastmode]);
    }
    else
    {
        VP6_EncodeBool(&cpi->bc, 0, cpi->pb.probModeSame[type][lastmode]);

        for (i = 0; ModeCodeArray[mode][i] != 9; i++)
        {
            VP6_EncodeBool(&cpi->bc, ModeCodeArray[mode][i], cpi->pb.probMode[type][lastmode][node]);
            if (ModeCodeArray[mode][i] == 0)
                node = CodingMode[node][0] >> 1;
            else
                node = CodingMode[node][1] >> 1;
        }
    }
}

/**
  \brief Measures the cost of coding a macroblock's mode (as encodeMode, with VP6_EncodeBool2, which only adds the
         bits' cost to the coder's BitCounter).
  \param cpi       The encoder instance.
  \param lastmode  The last macroblock's mode.
  \param mode      The mode to measure.
  \param type      The mode context.
*/
// 0x83CEDE30
void encodeModeTest(CP_INSTANCE *cpi, CODING_MODE lastmode, CODING_MODE mode, UINT32 type)
{
    UINT8 node = 0;
    UINT8 i;

    if (mode == lastmode)
    {
        VP6_EncodeBool2(&cpi->bc, 1, cpi->pb.probModeSame[type][lastmode]);
    }
    else
    {
        VP6_EncodeBool2(&cpi->bc, 0, cpi->pb.probModeSame[type][lastmode]);

        for (i = 0; ModeCodeArray[mode][i] != 9; i++)
        {
            VP6_EncodeBool2(&cpi->bc, ModeCodeArray[mode][i], cpi->pb.probMode[type][lastmode][node]);
            if (ModeCodeArray[mode][i] == 0)
                node = CodingMode[node][0] >> 1;
            else
                node = CodingMode[node][1] >> 1;
        }
    }
}

/**
  \brief Codes one correction of a transmitted mode count (the inverse of VP6_decodeModeDiff): 0, +-4 or +-8,
         +-12 .. +-24, or +-4 times a 7-bit value.
  \param cpi   The encoder instance.
  \param diff  The correction (a multiple of 4).
*/
// 0x83CEDF40
void encodeModeDiff(CP_INSTANCE *cpi, int diff)
{
    int absdiff;

    if (diff == 0)
    {
        VP6_EncodeBool(&cpi->bc, 0, 205);
    }
    else
    {
        VP6_EncodeBool(&cpi->bc, 1, 205);
        VP6_EncodeBool(&cpi->bc, diff < 0, 128);

        absdiff = abs(diff);
        if (absdiff < 12)
        {
            VP6_EncodeBool(&cpi->bc, 0, 171);
            VP6_EncodeBool(&cpi->bc, absdiff == 4, 83);
        }
        else
        {
            VP6_EncodeBool(&cpi->bc, 1, 171);
            if (absdiff < 28)
            {
                VP6_EncodeBool(&cpi->bc, 0, 199);
                VP6_EncodeBool(&cpi->bc, absdiff == 12, 140);
                if (absdiff > 12)
                {
                    VP6_EncodeBool(&cpi->bc, absdiff == 16, 125);
                    if (absdiff > 16)
                        VP6_EncodeBool(&cpi->bc, absdiff == 20, 104);
                }
            }
            else
            {
                VP6_EncodeBool(&cpi->bc, 1, 199);
                AddBitsToBuffer(&cpi->bc, absdiff >> 2, 7);
            }
        }
    }
}

/**
  \brief Estimates the cost of encodeModeDiff's coding of a correction (a sign or raw bit counts 64).
  \param diff  The correction.
  \return      Its cost.
*/
// 0x83CEE088
int estimateModeDiffCost(int diff)
{
    int absdiff;
    int cost;

    if (diff == 0)
        return PROB_COST(205);

    cost = PROB_COST(255 - 205) + 64;

    absdiff = abs(diff);
    if (absdiff < 12)
    {
        cost += PROB_COST(171);
        if (absdiff == 4)
            return cost + PROB_COST(255 - 83);
        return cost + PROB_COST(83);
    }

    cost += PROB_COST(255 - 171);
    if (absdiff < 28)
    {
        cost += PROB_COST(199);
        if (absdiff == 12)
            return cost + PROB_COST(255 - 140);

        cost += PROB_COST(140);
        if (absdiff == 16)
            return cost + PROB_COST(255 - 125);

        cost += PROB_COST(125);
        if (absdiff == 20)
            return cost + PROB_COST(255 - 104);

        return cost + PROB_COST(104);
    }

    return cost + PROB_COST(255 - 199) + 7 * 64;
}

/**
  \brief Writes the frame header's mode probability update and applies it: per mode context, the codebook entry
         (VP6_ModeVq) that codes the frame's mode counts cheapest when it beats the counts in use by enough (always in
         error resilient mode), then corrections towards the frame's own counts when they pay for themselves; then
         rebuilds the mode tree.
  \param cpi  The encoder instance (the frame's mode counts; MBModeCount, CountModeSameAsLast and
              CountModeDiffFrLast get their totals in their last entries).
*/
// 0x83CEE1D8
void UpdateModeProbs(CP_INSTANCE *cpi)
{
    PB_INSTANCE *pbi = &cpi->pb;
    UINT32 i;
    UINT32 j;
    UINT32 k;
    UINT32 Cost;
    UINT32 BestCost;
    UINT32 BestVector;
    UINT32 CurrentCost;
    UINT32 NewCost;
    UINT32 Total;
    UINT32 Half;
    int DiffCost;
    int diff;
    int prob;
    UINT8 NewProbs[2][MAX_MODES];

    for (i = 0; i < MODETYPES; i++)
    {
        // Binary bug, kept: the total of CountModeDiffFrLast is not cleared first, so it keeps growing.
        cpi->MBModeCount[i][MAX_MODES] = 0;
        cpi->CountModeSameAsLast[i][MAX_MODES] = 0;
        for (j = 0; j < MAX_MODES; j++)
        {
            cpi->MBModeCount[i][MAX_MODES] += cpi->MBModeCount[i][j];
            cpi->CountModeSameAsLast[i][MAX_MODES] += cpi->CountModeSameAsLast[i][j];
            cpi->CountModeDiffFrLast[i][MAX_MODES] += cpi->CountModeDiffFrLast[i][j];
        }

        // The codebook entry that codes this frame's counts cheapest.
        BestVector = 0;
        BestCost = 0x7FFFFFFF;
        for (k = 0; k < MODEVECTORS; k++)
        {
            Cost = 0;
            for (j = 0; j < MAX_MODES; j++)
            {
                Cost += PROB_COST(VP6_ModeVq[i][k][j * 2]) * cpi->CountModeSameAsLast[i][j] +
                        PROB_COST(VP6_ModeVq[i][k][j * 2 + 1]) * cpi->CountModeDiffFrLast[i][j];
            }

            if (Cost < BestCost)
            {
                BestCost = Cost;
                BestVector = k;
            }
        }

        if (!cpi->ErrorResilliantMode)
        {
            CurrentCost = 0;
            for (j = 0; j < MAX_MODES; j++)
            {
                CurrentCost += PROB_COST(pbi->probXmitted[i][1][j]) * cpi->CountModeSameAsLast[i][j] +
                               PROB_COST(pbi->probXmitted[i][0][j]) * cpi->CountModeDiffFrLast[i][j];
            }
        }

        if (cpi->ErrorResilliantMode || (CurrentCost >> 6) > ((BestCost + 2) >> 6) + 4)
        {
            VP6_EncodeBool(&cpi->bc, 1, 174);
            AddBitsToBuffer(&cpi->bc, BestVector, 4);
            for (j = 0; j < MAX_MODES; j++)
            {
                pbi->probXmitted[i][1][j] = VP6_ModeVq[i][BestVector][j * 2];
                pbi->probXmitted[i][0][j] = VP6_ModeVq[i][BestVector][j * 2 + 1];
            }
        }
        else
        {
            BestCost = CurrentCost;
            VP6_EncodeBool(&cpi->bc, 0, 174);
        }

        // Corrections (multiples of 4) towards the frame's own counts, and what coding them would cost.
        Total = cpi->CountModeSameAsLast[i][MAX_MODES] + cpi->CountModeDiffFrLast[i][MAX_MODES] + 1;
        Half = Total >> 1;
        NewCost = 0;
        DiffCost = 0;
        for (j = 0; j < MAX_MODES; j++)
        {
            NewProbs[1][j] = (UINT8)(((cpi->CountModeSameAsLast[i][j] << 8) + Half) / Total);
            diff = (((int)NewProbs[1][j] - (int)pbi->probXmitted[i][1][j]) / 4) * 4;
            DiffCost += estimateModeDiffCost(diff);
            prob = pbi->probXmitted[i][1][j] + diff;
            NewProbs[1][j] = (UINT8)((prob < 0) ? 0 : ((prob > 255) ? 255 : prob));
            NewCost += PROB_COST(NewProbs[1][j]) * cpi->CountModeSameAsLast[i][j];

            NewProbs[0][j] = (UINT8)(((cpi->CountModeDiffFrLast[i][j] << 8) + Half) / Total);
            diff = (((int)NewProbs[0][j] - (int)pbi->probXmitted[i][0][j]) / 4) * 4;
            DiffCost += estimateModeDiffCost(diff);
            prob = pbi->probXmitted[i][0][j] + diff;
            NewProbs[0][j] = (UINT8)((prob < 0) ? 0 : ((prob > 255) ? 255 : prob));
            NewCost += PROB_COST(NewProbs[0][j]) * cpi->CountModeDiffFrLast[i][j];
        }

        if (((DiffCost + 8 + NewCost) & ~63) < (BestCost & ~63))
        {
            VP6_EncodeBool(&cpi->bc, 1, 254);
            for (j = 0; j < MAX_MODES; j++)
            {
                diff = NewProbs[1][j] - pbi->probXmitted[i][1][j];
                encodeModeDiff(cpi, diff);
                prob = pbi->probXmitted[i][1][j] + diff;
                pbi->probXmitted[i][1][j] = (UINT8)((prob < 0) ? 0 : ((prob > 255) ? 255 : prob));

                diff = NewProbs[0][j] - pbi->probXmitted[i][0][j];
                encodeModeDiff(cpi, diff);
                prob = pbi->probXmitted[i][0][j] + diff;
                pbi->probXmitted[i][0][j] = (UINT8)((prob < 0) ? 0 : ((prob > 255) ? 255 : prob));
            }
        }
        else
        {
            VP6_EncodeBool(&cpi->bc, 0, 254);
        }
    }

    VP6_BuildModeTree(pbi);
}

/**
  \brief Codes a macroblock's mode (against the last macroblock's, in its mode context) and its motion vectors: the
         one coded vector of a CODE_INTER_PLUS_MV or CODE_GOLDEN_MV macroblock, or a four-vector macroblock's block
         modes and the coded vectors among them.
  \param cpi    The encoder instance.
  \param MBrow  Macroblock row (border included).
  \param MBcol  Macroblock column (border included).
*/
// 0x83CEEA20
void encodeModeAndMotionVector(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol)
{
    PB_INSTANCE *pbi = &cpi->pb;
    UINT32 Block = 2 * ((MBrow - BORDER_MBS) * pbi->HFragments + MBcol - BORDER_MBS);
    UINT32 FragsToCheck[4];
    CODING_MODE mode;
    INT32 type;
    INT32 type2;
    int i;

    VP6_FindNearestandNextNearest(pbi, MBrow, MBcol, VP6_PREVIOUS_FRAME, &type);
    VP6_FindNearestandNextNearest(pbi, MBrow, MBcol, VP6_GOLDEN_FRAME, &type2);

    FragsToCheck[0] = Block;
    FragsToCheck[1] = Block + 1;
    FragsToCheck[2] = Block + pbi->HFragments;
    FragsToCheck[3] = Block + pbi->HFragments + 1;

    mode = (CODING_MODE)pbi->predictionMode[MBrow * pbi->MBCols + MBcol];
    encodeMode(cpi, pbi->LastMode, mode, type);
    pbi->LastMode = mode;

    switch (mode)
    {
    case CODE_INTER_PLUS_MV:
        encodeMotionVector(cpi, pbi->FragInfo[Block].MVectorX, pbi->FragInfo[Block].MVectorY, CODE_INTER_PLUS_MV);
        break;

    case CODE_GOLDEN_MV:
        encodeMotionVector(cpi, pbi->FragInfo[Block].MVectorX, pbi->FragInfo[Block].MVectorY, CODE_GOLDEN_MV);
        break;

    case CODE_INTER_FOURMV:
        encodeBlockMode(cpi, (CODING_MODE)pbi->FragInfo[FragsToCheck[0]].FragCodingMode);
        encodeBlockMode(cpi, (CODING_MODE)pbi->FragInfo[FragsToCheck[1]].FragCodingMode);
        encodeBlockMode(cpi, (CODING_MODE)pbi->FragInfo[FragsToCheck[2]].FragCodingMode);
        encodeBlockMode(cpi, (CODING_MODE)pbi->FragInfo[FragsToCheck[3]].FragCodingMode);

        for (i = 0; i < 4; i++)
        {
            if (pbi->FragInfo[FragsToCheck[i]].FragCodingMode == CODE_INTER_PLUS_MV)
            {
                encodeMotionVector(cpi, pbi->FragInfo[FragsToCheck[i]].MVectorX,
                                   pbi->FragInfo[FragsToCheck[i]].MVectorY, CODE_INTER_PLUS_MV);
            }
        }
        break;

    default:
        break;
    }
}

/**
  \brief Estimates the cost of coding a value with a binary tree of node probabilities (Huffman tree nodes whose
         freq is the probability of the left branch), most significant bit first.
  \param bc      The boolean coder (unused).
  \param hn      The tree.
  \param value   The value.
  \param length  Its number of bits.
  \return        The cost of its branches.
*/
// 0x83CEEBD8
UINT32 VP6_EstimateCost(BOOL_CODER *bc, _huffnode *hn, int value, int length)
{
    UINT32 node = 0;
    UINT32 cost = 0;
    int i;

    for (i = length - 1; i >= 0; i--)
    {
        if ((value >> i) & 1)
        {
            cost += PROB_COST(255 - hn[node].freq);
            node = hn[node].rightunion.right.value;
        }
        else
        {
            cost += PROB_COST(hn[node].freq);
            node = hn[node].leftunion.left.value;
        }
    }

    return cost;
}

/**
  \brief The estimated cost of a macroblock's mode: whether it repeats the mode of the macroblock coded before it
         (the last of the previous row at a row's start; none before the first).
  \param cpi    The encoder instance.
  \param MBrow  Macroblock row (border included).
  \param MBcol  Macroblock column (border included).
  \param mode   The mode.
  \return       Its cost estimate.
*/
// 0x83CEEC58
UINT32 modeCost(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol, CODING_MODE mode)
{
    PB_INSTANCE *pbi = &cpi->pb;
    CODING_MODE lastmode;
    INT32 type;

    VP6_FindNearestandNextNearest(pbi, MBrow, MBcol, VP6_PREVIOUS_FRAME, &type);

    if (MBcol == BORDER_MBS)
    {
        if (MBrow == BORDER_MBS)
            lastmode = CODE_INTER_NO_MV;
        else
            lastmode = (CODING_MODE)pbi->predictionMode[MBrow * pbi->MBCols - BORDER_MBS - 1];
    }
    else
    {
        lastmode = (CODING_MODE)pbi->predictionMode[MBrow * pbi->MBCols + MBcol - 1];
    }

    return cpi->EstModeCost[lastmode != mode][mode];
}

/**
  \brief The estimated cost of a luma block's mode in a four-vector macroblock (two raw bits).
  \param cpi   The encoder instance (unused).
  \param i     Block row (unused).
  \param j     Block column (unused).
  \param mode  The mode (unused).
  \return      128.
*/
// 0x83CEED00
UINT32 blockModeCost(CP_INSTANCE *cpi, UINT32 i, UINT32 j, CODING_MODE mode)
{
    return 128;
}

/**
  \brief Measures the cost of every mode in mode context 0, repeating the last mode (EstModeCost[0]) and after
         another one (EstModeCost[1]: after CODE_INTER_NO_MV, or after CODE_INTRA for CODE_INTER_NO_MV itself).
  \param cpi  The encoder instance.
*/
// 0x83CEED08
void BuildModeCostEstimates(CP_INSTANCE *cpi)
{
    int i;
    CODING_MODE lastmode;
    CODING_MODE mode;

    for (i = 0; i < MAX_MODES; i++)
    {
        cpi->bc.BitCounter = 0;
        encodeModeTest(cpi, (CODING_MODE)i, (CODING_MODE)i, 0);
        cpi->EstModeCost[0][i] = cpi->bc.BitCounter >> 2;

        cpi->bc.BitCounter = 0;
        if (i != CODE_INTER_NO_MV)
        {
            lastmode = CODE_INTER_NO_MV;
            mode = (CODING_MODE)i;
        }
        else
        {
            lastmode = CODE_INTRA;
            mode = CODE_INTER_NO_MV;
        }
        encodeModeTest(cpi, lastmode, mode, 0);
        cpi->EstModeCost[1][i] = cpi->bc.BitCounter >> 2;
    }
}
