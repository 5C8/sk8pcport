// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's motion vector coding: a vector's components against their prediction, the frame's vector
/// statistics and the probabilities they give, the probability updates of the frame header, and the vector cost
/// estimates of the mode decision.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter and local
/// names are Skate 2's where it has them).

#include <string.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/decodemv.h"
#include "../../decode/cmn/TokenEntropy.h"
#include "encodemv.h"

/// The cost of a boolean of probability Prob (VP6_ProbCost, rounded to whole bits).
#define PROB_COST(Prob)         ((VP6_ProbCost[Prob] + 128) >> 8)

/// The cost of Hits[0] zeros and Hits[1] ones coded with probability Prob (VP6_ProbCost units / 256, each part
/// rounded down).
#define BRANCH_COST(Prob, Hits)     (((VP6_ProbCost[Prob] * (Hits)[0]) >> 8) + ((VP6_ProbCost[255 - (Prob)] * (Hits)[1]) >> 8))

/// Vector lengths below this are coded with the short-vector tree, longer ones bit by bit.
#define MV_SHORT_LENGTHS        8

/// The largest vector length a component can have (MvBaselineDist and EstMVCost have 2 * MAX_MV_LENGTH + 1 entries).
#define MAX_MV_LENGTH           255

/**
  \brief Codes one component of a motion vector against its prediction: short or long, the length (short tree, or
         its bits), then the sign (none for a zero length).
  \param cpi       The encoder instance (its first partition; with bc.MeasureCost set the bits are only counted).
  \param i         The component: 0 for x, 1 for y.
  \param Vector    The component's value.
  \param MvOffset  The predicted value it is coded against.
*/
// 0x83CEEDA0
void encodeMotionVectorComponent(CP_INSTANCE *cpi, int i, int Vector, int MvOffset)
{
    void (*EncodeBool)(BOOL_CODER *br, int bit, int probability);
    int Delta;
    UINT8 Sign;

    if (cpi->bc.MeasureCost)
        EncodeBool = VP6_EncodeBool2;
    else
        EncodeBool = VP6_EncodeBool;

    Delta = Vector - MvOffset;
    if (Delta < 0)
    {
        Delta = -Delta;
        Sign = 1;
    }
    else
    {
        Sign = 0;
    }

    if (Delta <= 7)
    {
        // Short vector: three branches down the short tree (node 0, then 1 or 4, then 2, 3, 5 or 6)
        EncodeBool(&cpi->bc, 0, cpi->pb.IsMvShortProb[i]);

        switch (Delta)
        {
        case 0:
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][0]);
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][1]);
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][2]);
            break;
        case 1:
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][0]);
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][1]);
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][2]);
            break;
        case 2:
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][0]);
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][1]);
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][3]);
            break;
        case 3:
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][0]);
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][1]);
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][3]);
            break;
        case 4:
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][0]);
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][4]);
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][5]);
            break;
        case 5:
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][0]);
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][4]);
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][5]);
            break;
        case 6:
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][0]);
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][4]);
            EncodeBool(&cpi->bc, 0, cpi->pb.MvShortProbs[i][6]);
            break;
        case 7:
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][0]);
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][4]);
            EncodeBool(&cpi->bc, 1, cpi->pb.MvShortProbs[i][6]);
            break;
        }

        // A zero length has no sign
        if (Delta > 0)
            EncodeBool(&cpi->bc, Sign, cpi->pb.MvSignProbs[i]);
    }
    else
    {
        // Long vector: bits 0-2, then 7 down to 4, then bit 3 (only when a higher bit is set: otherwise it must be 1)
        EncodeBool(&cpi->bc, 1, cpi->pb.IsMvShortProb[i]);

        EncodeBool(&cpi->bc, (Delta & 1) != 0, cpi->pb.MvSizeProbs[i][0]);
        EncodeBool(&cpi->bc, (Delta & 2) != 0, cpi->pb.MvSizeProbs[i][1]);
        EncodeBool(&cpi->bc, (Delta & 4) != 0, cpi->pb.MvSizeProbs[i][2]);

        EncodeBool(&cpi->bc, (Delta & 128) != 0, cpi->pb.MvSizeProbs[i][7]);
        EncodeBool(&cpi->bc, (Delta & 64) != 0, cpi->pb.MvSizeProbs[i][6]);
        EncodeBool(&cpi->bc, (Delta & 32) != 0, cpi->pb.MvSizeProbs[i][5]);
        EncodeBool(&cpi->bc, (Delta & 16) != 0, cpi->pb.MvSizeProbs[i][4]);

        if (Delta & 0xF0)
            EncodeBool(&cpi->bc, (Delta & 8) != 0, cpi->pb.MvSizeProbs[i][3]);

        EncodeBool(&cpi->bc, Sign, cpi->pb.MvSignProbs[i]);
    }
}

/**
  \brief Codes a macroblock's motion vector against the nearest vector of its reference frame (when that is one of
         the adjacent macroblocks' vectors, otherwise against zero).
  \param cpi       The encoder instance.
  \param MVectorX  The vector's x component.
  \param MVectorY  The vector's y component.
  \param Mode      CODE_INTER_PLUS_MV (previous frame) or CODE_GOLDEN_MV (golden frame).
*/
// 0x83CEF1E8
void encodeMotionVector(CP_INSTANCE *cpi, int MVectorX, int MVectorY, CODING_MODE Mode)
{
    int MvOffsetX = 0;
    int MvOffsetY = 0;

    if (Mode == CODE_INTER_PLUS_MV)
    {
        if (cpi->pb.mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestInterMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestInterMVect.y;
        }
    }
    else
    {
        if (cpi->pb.mbi.NearestGMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            MvOffsetX = cpi->pb.mbi.NearestGoldMVect.x;
            MvOffsetY = cpi->pb.mbi.NearestGoldMVect.y;
        }
    }

    encodeMotionVectorComponent(cpi, 0, MVectorX, MvOffsetX);
    encodeMotionVectorComponent(cpi, 1, MVectorY, MvOffsetY);
}

/**
  \brief Computes the new motion vector probabilities (NewIsMvShortProb, NewMvSignProbs, NewMvShortProbs,
         NewMvSizeProbs) from the frame's vector length distribution (MvBaselineDist), with the hit counts of each
         probability's two branches for the update decision.
  \param cpi  The encoder instance.
*/
// 0x83CEF270
void CalculateMvNodeProbabilities(CP_INSTANCE *cpi)
{
    int i;
    int j;
    UINT32 Count;
    UINT32 MvCount;
    UINT32 Zeros;
    UINT32 Total;
    int Prob;
    UINT32 *Dist;

    UINT32 MvShortDist[2][2];                   // per component: short, long
    UINT32 MvShortSizeDist[2][MV_SHORT_LENGTHS];
    UINT32 MvSizeDist[2][8][2];                 // per component and bit: 0, 1
    UINT32 MvSignDist[2][2];                    // per component: positive, negative

    memset(MvShortDist, 0, sizeof(MvShortDist));
    memset(MvShortSizeDist, 0, sizeof(MvShortSizeDist));
    memset(MvSizeDist, 0, sizeof(MvSizeDist));
    memset(MvSignDist, 0, sizeof(MvSignDist));

    cpi->FrameMvCount = 0;
    for (i = 0; i < 2; i++)
    {
        MvCount = 0;
        Dist = &cpi->MvBaselineDist[i][MAX_MV_LENGTH];

        // Negative vectors
        for (j = MAX_MV_LENGTH; j > 0; j--)
        {
            Count = Dist[-j];
            MvSignDist[i][1] += Count;
            if (j < MV_SHORT_LENGTHS)
            {
                MvShortSizeDist[i][j] += Count;
                MvShortDist[i][0] += Count;
            }
            else
            {
                MvSizeDist[i][0][(j & 1) != 0] += Count;
                MvSizeDist[i][1][(j & 2) != 0] += Count;
                MvSizeDist[i][2][(j & 4) != 0] += Count;
                MvSizeDist[i][3][(j & 8) != 0] += Count;
                MvSizeDist[i][4][(j & 16) != 0] += Count;
                MvSizeDist[i][5][(j & 32) != 0] += Count;
                MvSizeDist[i][6][(j & 64) != 0] += Count;
                MvSizeDist[i][7][(j & 128) != 0] += Count;
                MvShortDist[i][1] += Count;
            }
            MvCount += Count;
        }

        // Zero (no sign)
        Count = Dist[0];
        MvShortSizeDist[i][0] += Count;
        MvShortDist[i][0] += Count;
        MvCount += Count;

        // Positive vectors. Binary bug, kept: the loop stops below MAX_MV_LENGTH, so +255 is never counted.
        for (j = 1; j < MAX_MV_LENGTH; j++)
        {
            Count = Dist[j];
            MvSignDist[i][0] += Count;
            if (j < MV_SHORT_LENGTHS)
            {
                MvShortDist[i][0] += Count;
                MvShortSizeDist[i][j] += Count;
            }
            else
            {
                MvSizeDist[i][0][(j & 1) != 0] += Count;
                MvSizeDist[i][1][(j & 2) != 0] += Count;
                MvSizeDist[i][2][(j & 4) != 0] += Count;
                MvSizeDist[i][3][(j & 8) != 0] += Count;
                MvSizeDist[i][4][(j & 16) != 0] += Count;
                MvSizeDist[i][5][(j & 32) != 0] += Count;
                MvSizeDist[i][6][(j & 64) != 0] += Count;
                MvSizeDist[i][7][(j & 128) != 0] += Count;
                MvShortDist[i][1] += Count;
            }
            MvCount += Count;
        }
    }
    // Binary bug, kept: MvCount restarts for each component, so FrameMvCount is the y component's count only.
    cpi->FrameMvCount = MvCount;

    // Each probability is the share of its 0 branch, even and at least 1; it is left as it was when no vector took
    // its node.
    for (i = 0; i < 2; i++)
    {
        Total = MvShortDist[i][0] + MvShortDist[i][1];
        if (Total)
        {
            Zeros = MvShortDist[i][0];
            Prob = (255 * Zeros / Total) & ~1;
            if (Prob < 1)
                Prob = 1;
            cpi->NewIsMvShortProb[i] = (UINT8)Prob;
            cpi->NewIsMvShortHits[i][0] = Zeros;
            cpi->NewIsMvShortHits[i][1] = Total - Zeros;
        }

        Total = MvSignDist[i][0] + MvSignDist[i][1];
        if (Total)
        {
            Zeros = MvSignDist[i][0];
            Prob = (255 * Zeros / Total) & ~1;
            if (Prob < 1)
                Prob = 1;
            cpi->NewMvSignProbs[i] = (UINT8)Prob;
            cpi->NewMvSignHits[i][0] = Zeros;
            cpi->NewMvSignHits[i][1] = Total - Zeros;
        }

        // The short tree: node 0 splits lengths 0-3 from 4-7, nodes 1 and 4 split those pairs, nodes 2, 3, 5 and 6
        // the single lengths. A node's total is its parent's 0 branch count, carried over from the node before.
        for (j = 0; j < 7; j++)
        {
            switch (j)
            {
            case 0:
                Total = MvShortSizeDist[i][0] + MvShortSizeDist[i][1] + MvShortSizeDist[i][2] +
                        MvShortSizeDist[i][3] + MvShortSizeDist[i][4] + MvShortSizeDist[i][5] +
                        MvShortSizeDist[i][6] + MvShortSizeDist[i][7];
                Zeros = MvShortSizeDist[i][0] + MvShortSizeDist[i][1] + MvShortSizeDist[i][2] +
                        MvShortSizeDist[i][3];
                break;
            case 1:
                Total = Zeros;
                Zeros = MvShortSizeDist[i][0] + MvShortSizeDist[i][1];
                break;
            case 2:
                Total = Zeros;
                Zeros = MvShortSizeDist[i][0];
                break;
            case 3:
                Zeros = MvShortSizeDist[i][2];
                Total = MvShortSizeDist[i][2] + MvShortSizeDist[i][3];
                break;
            case 4:
                Total = MvShortSizeDist[i][4] + MvShortSizeDist[i][5] + MvShortSizeDist[i][6] +
                        MvShortSizeDist[i][7];
                Zeros = MvShortSizeDist[i][4] + MvShortSizeDist[i][5];
                break;
            case 5:
                Zeros = MvShortSizeDist[i][4];
                Total = MvShortSizeDist[i][4] + MvShortSizeDist[i][5];
                break;
            case 6:
                Zeros = MvShortSizeDist[i][6];
                Total = MvShortSizeDist[i][6] + MvShortSizeDist[i][7];
                break;
            }

            if (Total)
            {
                Prob = (255 * Zeros / Total) & ~1;
                if (Prob < 1)
                    Prob = 1;
                cpi->NewMvShortProbs[i][j] = (UINT8)Prob;
                cpi->NewMvShortHits[i][j][0] = Zeros;
                cpi->NewMvShortHits[i][j][1] = Total - Zeros;
            }
        }

        // The long vector bits
        for (j = 0; j < 8; j++)
        {
            Zeros = MvSizeDist[i][j][0];
            Total = MvSizeDist[i][j][0] + MvSizeDist[i][j][1];
            if (Total)
            {
                Prob = (255 * Zeros / Total) & ~1;
                if (Prob < 1)
                    Prob = 1;
                cpi->NewMvSizeProbs[i][j] = (UINT8)Prob;
                cpi->NewMvSizeHits[i][j][0] = Zeros;
                cpi->NewMvSizeHits[i][j][1] = Total - Zeros;
            }
        }
    }
}

/**
  \brief Codes the motion vector probability updates of the frame header: computes the new probabilities, then
         per probability a flag and, when the bits it saves on this frame's vectors pay for the update, the new
         value (7 bits).
  \param cpi  The encoder instance.
*/
// 0x83CEF918
void BuildandPackMvTree(CP_INSTANCE *cpi)
{
    int i;
    int j;
    int OldProb;
    int NewProb;
    int UpdateProb;
    int Savings;
    int UpdateCost;
    UINT32 MvUpdateProbsOffset;

    CalculateMvNodeProbabilities(cpi);

    // The savings of a new probability are the bits it saves on the branch hits; the update costs its flag being
    // 1 rather than 0, and the new value.
    for (i = 0; i < 2; i++)
    {
        NewProb = cpi->NewIsMvShortProb[i];
        OldProb = cpi->pb.IsMvShortProb[i];
        UpdateProb = VP6_MvUpdateProbs[i][0];
        Savings = (int)(BRANCH_COST(OldProb, cpi->NewIsMvShortHits[i]) - BRANCH_COST(NewProb, cpi->NewIsMvShortHits[i]));
        UpdateCost = PROB_COST(255 - UpdateProb) - PROB_COST(UpdateProb) + 6;
        if (Savings > UpdateCost)
        {
            cpi->pb.IsMvShortProb[i] = (UINT8)NewProb;
            VP6_EncodeBool(&cpi->bc, 1, VP6_MvUpdateProbs[i][0]);
            AddBitsToBuffer(&cpi->bc, NewProb >> 1, 7);
        }
        else
        {
            VP6_EncodeBool(&cpi->bc, 0, UpdateProb);
        }

        NewProb = cpi->NewMvSignProbs[i];
        OldProb = cpi->pb.MvSignProbs[i];
        UpdateProb = VP6_MvUpdateProbs[i][1];
        Savings = (int)(BRANCH_COST(OldProb, cpi->NewMvSignHits[i]) - BRANCH_COST(NewProb, cpi->NewMvSignHits[i]));
        UpdateCost = PROB_COST(255 - UpdateProb) - PROB_COST(UpdateProb) + 6;
        if (Savings > UpdateCost)
        {
            cpi->pb.MvSignProbs[i] = (UINT8)NewProb;
            VP6_EncodeBool(&cpi->bc, 1, VP6_MvUpdateProbs[i][1]);
            AddBitsToBuffer(&cpi->bc, NewProb >> 1, 7);
        }
        else
        {
            VP6_EncodeBool(&cpi->bc, 0, UpdateProb);
        }
    }

    // Short vector tree
    for (i = 0; i < 2; i++)
    {
        MvUpdateProbsOffset = 2;
        for (j = 0; j < 7; j++)
        {
            NewProb = cpi->NewMvShortProbs[i][j];
            OldProb = cpi->pb.MvShortProbs[i][j];
            UpdateProb = VP6_MvUpdateProbs[i][MvUpdateProbsOffset];
            Savings = (int)(BRANCH_COST(OldProb, cpi->NewMvShortHits[i][j]) - BRANCH_COST(NewProb, cpi->NewMvShortHits[i][j]));
            UpdateCost = PROB_COST(255 - UpdateProb) - PROB_COST(UpdateProb) + 6;
            if (Savings > UpdateCost)
            {
                cpi->pb.MvShortProbs[i][j] = (UINT8)NewProb;
                VP6_EncodeBool(&cpi->bc, 1, VP6_MvUpdateProbs[i][MvUpdateProbsOffset]);
                AddBitsToBuffer(&cpi->bc, NewProb >> 1, 7);
            }
            else
            {
                VP6_EncodeBool(&cpi->bc, 0, UpdateProb);
            }
            MvUpdateProbsOffset++;
        }
    }

    // Long vector bits
    for (i = 0; i < 2; i++)
    {
        MvUpdateProbsOffset = 9;
        for (j = 0; j < 8; j++)
        {
            NewProb = cpi->NewMvSizeProbs[i][j];
            OldProb = cpi->pb.MvSizeProbs[i][j];
            UpdateProb = VP6_MvUpdateProbs[i][MvUpdateProbsOffset];
            Savings = (int)(BRANCH_COST(OldProb, cpi->NewMvSizeHits[i][j]) - BRANCH_COST(NewProb, cpi->NewMvSizeHits[i][j]));
            UpdateCost = PROB_COST(255 - UpdateProb) - PROB_COST(UpdateProb) + 6;
            if (Savings > UpdateCost)
            {
                cpi->pb.MvSizeProbs[i][j] = (UINT8)NewProb;
                VP6_EncodeBool(&cpi->bc, 1, VP6_MvUpdateProbs[i][MvUpdateProbsOffset]);
                AddBitsToBuffer(&cpi->bc, NewProb >> 1, 7);
            }
            else
            {
                VP6_EncodeBool(&cpi->bc, 0, UpdateProb);
            }
            MvUpdateProbsOffset++;
        }
    }
}

/**
  \brief Codes the motion vector probability updates of the frame header without weighing them: the new is-short
         and sign probabilities are always sent, the tree and bit probabilities never.
  \param cpi  The encoder instance.
*/
// 0x83CEFD40
void BuildandPackMvTree2(CP_INSTANCE *cpi)
{
    int i;

    CalculateMvNodeProbabilities(cpi);

    for (i = 0; i < 2; i++)
    {
        cpi->pb.IsMvShortProb[i] = cpi->NewIsMvShortProb[i];
        VP6_EncodeBool(&cpi->bc, 1, VP6_MvUpdateProbs[i][0]);
        AddBitsToBuffer(&cpi->bc, cpi->pb.IsMvShortProb[i] >> 1, 7);

        cpi->pb.MvSignProbs[i] = cpi->NewMvSignProbs[i];
        VP6_EncodeBool(&cpi->bc, 1, VP6_MvUpdateProbs[i][1]);
        AddBitsToBuffer(&cpi->bc, cpi->pb.MvSignProbs[i] >> 1, 7);
    }

    // No tree or bit probability updates (each written out in the binary)
    for (i = 0; i < 2; i++)
    {
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][2]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][3]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][4]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][5]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][6]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][7]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][8]);
    }

    for (i = 0; i < 2; i++)
    {
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][9]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][10]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][11]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][12]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][13]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][14]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][15]);
        VP6_EncodeBool(&cpi->bc, 0, VP6_MvUpdateProbs[i][16]);
    }
}

/**
  \brief Measures the cost (in VP6_ProbCost units / 4) of coding every component value from -255 to 255 against a
         zero prediction, with the current probabilities, into the EstMVCost tables.
  \param cpi  The encoder instance.
*/
// 0x83CEFEF8
void BuildMVCostEstimates(CP_INSTANCE *cpi)
{
    int i;

    cpi->bc.MeasureCost = 1;
    for (i = 0; i < 2 * MAX_MV_LENGTH + 1; i++)
    {
        cpi->bc.BitCounter = 0;
        encodeMotionVectorComponent(cpi, 0, i - MAX_MV_LENGTH, 0);
        cpi->EstMvCostPtrX[i - MAX_MV_LENGTH] = cpi->bc.BitCounter >> 2;

        cpi->bc.BitCounter = 0;
        encodeMotionVectorComponent(cpi, 1, i - MAX_MV_LENGTH, 0);
        cpi->EstMvCostPtrY[i - MAX_MV_LENGTH] = cpi->bc.BitCounter >> 2;
    }
    cpi->bc.MeasureCost = 0;
}
