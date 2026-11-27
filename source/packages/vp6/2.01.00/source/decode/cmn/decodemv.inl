// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 decoder's motion vectors: reading a coded vector from the boolean decoder and finding the candidate
/// (nearest and next nearest) vectors of a macroblock among its decoded neighbors. Included by criticalpath.c.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's; both functions are out of line in criticalpath.obj, map `f`).

#ifndef VP6_DECODEMV_INL
#define VP6_DECODEMV_INL

#include "vp6/type_aliases.h"

#include "pbdll.h"
#include "boolhuff.inl"
#include "decodemv.h"

/**
  \brief Reads a motion vector, coded as the difference from a prediction: the nearest candidate vector when it comes
         from an adjacent macroblock, else zero.
  \param pbi   The decoder instance (the current macroblock's candidates; the boolean decoder and the vector
               probabilities).
  \param mv    Receives the vector.
  \param Mode  CODE_INTER_PLUS_MV (a vector from the previous frame) or CODE_GOLDEN_MV (from the golden frame).
*/
// 0x83CD5BB8
void VP6_decodeMotionVector(PB_INSTANCE *pbi, MOTION_VECTOR *mv, CODING_MODE Mode)
{
    INT32 i;
    INT32 MvOffset;
    INT32 VectorX = 0;
    INT32 VectorY = 0;

    if (Mode == CODE_INTER_PLUS_MV)
    {
        if (pbi->mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            VectorX = pbi->mbi.NearestInterMVect.x;
            VectorY = pbi->mbi.NearestInterMVect.y;
        }
    }
    else
    {
        if (pbi->mbi.NearestGMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            VectorX = pbi->mbi.NearestGoldMVect.x;
            VectorY = pbi->mbi.NearestGoldMVect.y;
        }
    }

    // x, then y.
    for (i = 0; i < 2; i++)
    {
        if (!VP6_DecodeBool(&pbi->br, pbi->IsMvShortProb[i]))
        {
            // Short form: a magnitude of 0 to 7 from a three-level tree.
            if (VP6_DecodeBool(&pbi->br, pbi->MvShortProbs[i][0]))
            {
                if (VP6_DecodeBool(&pbi->br, pbi->MvShortProbs[i][4]))
                    MvOffset = 6 + VP6_DecodeBool(&pbi->br, pbi->MvShortProbs[i][6]);
                else
                    MvOffset = 4 + VP6_DecodeBool(&pbi->br, pbi->MvShortProbs[i][5]);
            }
            else
            {
                if (VP6_DecodeBool(&pbi->br, pbi->MvShortProbs[i][1]))
                    MvOffset = 2 + VP6_DecodeBool(&pbi->br, pbi->MvShortProbs[i][3]);
                else
                    MvOffset = VP6_DecodeBool(&pbi->br, pbi->MvShortProbs[i][2]);
            }
        }
        else
        {
            // Long form: the magnitude's bits 0-2, then 7 down to 4, then bit 3, which must be set when no higher bit
            // is (smaller magnitudes have the short form).
            MvOffset  = VP6_DecodeBool(&pbi->br, pbi->MvSizeProbs[i][0]);
            MvOffset += VP6_DecodeBool(&pbi->br, pbi->MvSizeProbs[i][1]) << 1;
            MvOffset += VP6_DecodeBool(&pbi->br, pbi->MvSizeProbs[i][2]) << 2;

            MvOffset += VP6_DecodeBool(&pbi->br, pbi->MvSizeProbs[i][7]) << 7;
            MvOffset += VP6_DecodeBool(&pbi->br, pbi->MvSizeProbs[i][6]) << 6;
            MvOffset += VP6_DecodeBool(&pbi->br, pbi->MvSizeProbs[i][5]) << 5;
            MvOffset += VP6_DecodeBool(&pbi->br, pbi->MvSizeProbs[i][4]) << 4;

            if (MvOffset & 0xF0)
                MvOffset += VP6_DecodeBool(&pbi->br, pbi->MvSizeProbs[i][3]) << 3;
            else
                MvOffset += 8;
        }

        if (MvOffset && VP6_DecodeBool(&pbi->br, pbi->MvSignProbs[i]))
            MvOffset = -MvOffset;

        if (i == 0)
            mv->x = (INT16)(VectorX + MvOffset);
        else
            mv->y = (INT16)(VectorY + MvOffset);
    }
}

/**
  \brief Finds the candidate vectors of a macroblock: the first nonzero vector of a neighbor predicted from the same
         reference frame (nearest), and the next different one (next nearest), searching the 12 positions of
         PB_INSTANCE::mvNearOffset in order. Stores them, and the index the nearest one came from, in the current
         macroblock's state.
  \param pbi    The decoder instance (prediction modes and vectors of the decoded macroblocks).
  \param MBrow  Macroblock row.
  \param MBcol  Macroblock column.
  \param Frame  Reference frame: VP6_PREVIOUS_FRAME or VP6_GOLDEN_FRAME.
  \param type   For the previous frame, receives the mode context (MODE_CONTEXT_*); left as it is for the golden
                frame.
*/
// 0x83CD65F8
void VP6_FindNearestandNextNearest(PB_INSTANCE *pbi, UINT32 MBrow, UINT32 MBcol, UINT8 Frame, INT32 *type)
{
    INT32 i;
    UINT32 OffsetMB;
    UINT32 BaseMB = MBrow * pbi->MBCols + MBcol;
    UINT32 Nearest = 0;
    UINT32 NextNearest = 0;
    UINT32 thisMv;
    INT32 nearestIndex;
    INT32 typet = MODE_CONTEXT_NO_NEAREST;

    // Vectors are compared as one 32-bit word (x and y).
    for (i = 0; i < 12; i++)
    {
        OffsetMB = pbi->mvNearOffset[i] + BaseMB;
        if (VP6_Mode2Frame[pbi->predictionMode[OffsetMB]] != Frame)
            continue;

        thisMv = *(UINT32 *)&pbi->MBMotionVector[OffsetMB];
        if (thisMv)
        {
            Nearest = thisMv;
            typet = MODE_CONTEXT_NEAREST_ONLY;
            break;
        }
    }

    nearestIndex = i;

    for (i = i + 1; i < 12; i++)
    {
        OffsetMB = pbi->mvNearOffset[i] + BaseMB;
        if (VP6_Mode2Frame[pbi->predictionMode[OffsetMB]] != Frame)
            continue;

        thisMv = *(UINT32 *)&pbi->MBMotionVector[OffsetMB];
        if (thisMv != Nearest && thisMv)
        {
            NextNearest = thisMv;
            typet = MODE_CONTEXT_NEAREST_AND_NEAR;
            break;
        }
    }

    if (Frame == VP6_PREVIOUS_FRAME)
    {
        *type = typet;
        pbi->mbi.NearestMvIndex = nearestIndex;
        *(UINT32 *)&pbi->mbi.NearestInterMVect = Nearest;
        *(UINT32 *)&pbi->mbi.NearInterMVect = NextNearest;
    }
    else
    {
        pbi->mbi.NearestGMvIndex = nearestIndex;
        *(UINT32 *)&pbi->mbi.NearestGoldMVect = Nearest;
        *(UINT32 *)&pbi->mbi.NearGoldMVect = NextNearest;
    }
}

#endif // VP6_DECODEMV_INL
