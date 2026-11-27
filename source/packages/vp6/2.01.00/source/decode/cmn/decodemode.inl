// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 decoder's macroblock modes: the mode tree of a macroblock (with the probabilities of the frame header), the
/// modes of the luma blocks of a four-vector macroblock, and the mode and motion vectors of one macroblock. Included
/// by criticalpath.c.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's). VP6_DecodeBlockMode and VP6_DecodeMode are out of line in criticalpath.obj (map `f`),
/// VP6_decodeModeAndMotionVector is inline (map `f i`; __forceinline: VP6_DecodeMacroBlock inlines it, plain `inline`
/// does not at /Ox).

#ifndef VP6_DECODEMODE_INL
#define VP6_DECODEMODE_INL

#include "vp6/type_aliases.h"

#include "pbdll.h"
#include "boolhuff.inl"
#include "decodemv.h"

/**
  \brief Reads the mode of one luma block of a four-vector macroblock: two bits of probability 1/2.
  \param pbi  The decoder instance (its boolean decoder).
  \return     CODE_INTER_NO_MV, CODE_INTER_PLUS_MV, CODE_INTER_NEAREST_MV or CODE_INTER_NEAR_MV.
*/
// 0x83CD5480
CODING_MODE VP6_DecodeBlockMode(PB_INSTANCE *pbi)
{
    CODING_MODE mode;
    int choice = 2 * VP6_DecodeBool128(&pbi->br);
    choice += VP6_DecodeBool128(&pbi->br);

    switch (choice)
    {
    case 0:
        mode = CODE_INTER_NO_MV;
        break;
    case 1:
        mode = CODE_INTER_PLUS_MV;
        break;
    case 2:
        mode = CODE_INTER_NEAREST_MV;
        break;
    case 3:
        mode = CODE_INTER_NEAR_MV;
        break;
    default:
        mode = CODE_INTER_NO_MV;
        break;
    }

    return mode;
}

/**
  \brief Reads the mode of a macroblock: first whether it repeats the last macroblock's mode, otherwise the mode from
         a binary tree, both with the probabilities the frame header gave for the mode context and the last mode.
  \param pbi       The decoder instance (its boolean decoder and mode probabilities).
  \param lastmode  The mode of the last macroblock.
  \param type      The mode context (MODE_CONTEXT_*, from VP6_FindNearestandNextNearest).
  \return          The mode.
*/
// 0x83CD55C0
CODING_MODE VP6_DecodeMode(PB_INSTANCE *pbi, CODING_MODE lastmode, UINT32 type)
{
    CODING_MODE mode;
    UINT8 *Stats;

    if (VP6_DecodeBool(&pbi->br, pbi->probModeSame[type][lastmode]))
        return lastmode;

    Stats = pbi->probMode[type][lastmode];

    if (VP6_DecodeBool(&pbi->br, Stats[0]))
    {
        if (VP6_DecodeBool(&pbi->br, Stats[2]))
        {
            // Golden frame modes.
            if (VP6_DecodeBool(&pbi->br, Stats[6]))
                mode = (CODING_MODE)(CODE_GOLD_NEAREST_MV + VP6_DecodeBool(&pbi->br, Stats[8]));
            else
                mode = (CODING_MODE)(CODE_USING_GOLDEN + VP6_DecodeBool(&pbi->br, Stats[7]));
        }
        else
        {
            mode = CODE_INTRA;
            if (VP6_DecodeBool(&pbi->br, Stats[5]))
                mode = CODE_INTER_FOURMV;
        }
    }
    else
    {
        // Previous frame modes with one vector.
        if (VP6_DecodeBool(&pbi->br, Stats[1]))
            mode = (CODING_MODE)(CODE_INTER_NEAREST_MV + VP6_DecodeBool(&pbi->br, Stats[4]));
        else
            mode = (CODING_MODE)(CODE_INTER_PLUS_MV * VP6_DecodeBool(&pbi->br, Stats[3]));
    }

    return mode;
}

/**
  \brief Reads the mode and the motion vectors of a macroblock and records them for the blocks, for the vector search
         of later macroblocks (PB_INSTANCE::predictionMode, MBMotionVector) and as the last mode.
  \param pbi    The decoder instance.
  \param MBrow  Macroblock row.
  \param MBcol  Macroblock column.
*/
// 0x83CDDCA0
__forceinline void VP6_decodeModeAndMotionVector(PB_INSTANCE *pbi, UINT32 MBrow, UINT32 MBcol)
{
    INT32 type;
    INT32 x;
    INT32 y;
    INT32 k;
    CODING_MODE mode;
    MOTION_VECTOR mv;

    VP6_FindNearestandNextNearest(pbi, MBrow, MBcol, VP6_PREVIOUS_FRAME, &type);
    mode = VP6_DecodeMode(pbi, pbi->LastMode, type);
    pbi->LastMode = mode;
    pbi->predictionMode[MBrow * pbi->MBCols + MBcol] = (char)mode;
    pbi->mbi.Mode = mode;

    if (mode == CODE_INTER_FOURMV)
    {
        pbi->mbi.BlockMode[TOP_LEFT_Y_BLOCK] = VP6_DecodeBlockMode(pbi);
        pbi->mbi.BlockMode[TOP_RIGHT_Y_BLOCK] = VP6_DecodeBlockMode(pbi);
        pbi->mbi.BlockMode[BOTTOM_LEFT_Y_BLOCK] = VP6_DecodeBlockMode(pbi);
        pbi->mbi.BlockMode[BOTTOM_RIGHT_Y_BLOCK] = VP6_DecodeBlockMode(pbi);
        pbi->mbi.BlockMode[U_BLOCK] = CODE_INTER_FOURMV;
        pbi->mbi.BlockMode[V_BLOCK] = CODE_INTER_FOURMV;

        x = 0;
        y = 0;
        for (k = 0; k < 4; k++)
        {
            if (pbi->mbi.BlockMode[k] == CODE_INTER_NO_MV)
            {
                pbi->mbi.Mv[k].x = 0;
                pbi->mbi.Mv[k].y = 0;
            }
            else if (pbi->mbi.BlockMode[k] == CODE_INTER_NEAREST_MV)
            {
                pbi->mbi.Mv[k].x = pbi->mbi.NearestInterMVect.x;
                pbi->mbi.Mv[k].y = pbi->mbi.NearestInterMVect.y;
                x += pbi->mbi.NearestInterMVect.x;
                y += pbi->mbi.NearestInterMVect.y;
            }
            else if (pbi->mbi.BlockMode[k] == CODE_INTER_NEAR_MV)
            {
                pbi->mbi.Mv[k].x = pbi->mbi.NearInterMVect.x;
                pbi->mbi.Mv[k].y = pbi->mbi.NearInterMVect.y;
                x += pbi->mbi.NearInterMVect.x;
                y += pbi->mbi.NearInterMVect.y;
            }
            else if (pbi->mbi.BlockMode[k] == CODE_INTER_PLUS_MV)
            {
                VP6_decodeMotionVector(pbi, &mv, CODE_INTER_PLUS_MV);
                pbi->mbi.Mv[k].x = mv.x;
                pbi->mbi.Mv[k].y = mv.y;
                x += mv.x;
                y += mv.y;
            }
        }

        // The macroblock's vector for later searches is the last luma block's.
        pbi->MBMotionVector[MBrow * pbi->MBCols + MBcol].x = pbi->mbi.Mv[BOTTOM_RIGHT_Y_BLOCK].x;
        pbi->MBMotionVector[MBrow * pbi->MBCols + MBcol].y = pbi->mbi.Mv[BOTTOM_RIGHT_Y_BLOCK].y;

        // Chroma: the average of the four luma vectors, rounded half away from zero.
        x = (x + 1 + (x >= 0)) >> 2;
        y = (y + 1 + (y >= 0)) >> 2;
        pbi->mbi.Mv[U_BLOCK].x = (INT16)x;
        pbi->mbi.Mv[U_BLOCK].y = (INT16)y;
        pbi->mbi.Mv[V_BLOCK].x = (INT16)x;
        pbi->mbi.Mv[V_BLOCK].y = (INT16)y;
    }
    else
    {
        switch (mode)
        {
        case CODE_INTER_NEAREST_MV:
            x = pbi->mbi.NearestInterMVect.x;
            y = pbi->mbi.NearestInterMVect.y;
            break;
        case CODE_INTER_NEAR_MV:
            x = pbi->mbi.NearInterMVect.x;
            y = pbi->mbi.NearInterMVect.y;
            break;
        case CODE_GOLD_NEAREST_MV:
            VP6_FindNearestandNextNearest(pbi, MBrow, MBcol, VP6_GOLDEN_FRAME, &type);
            x = pbi->mbi.NearestGoldMVect.x;
            y = pbi->mbi.NearestGoldMVect.y;
            break;
        case CODE_GOLD_NEAR_MV:
            VP6_FindNearestandNextNearest(pbi, MBrow, MBcol, VP6_GOLDEN_FRAME, &type);
            x = pbi->mbi.NearGoldMVect.x;
            y = pbi->mbi.NearGoldMVect.y;
            break;
        case CODE_INTER_PLUS_MV:
            VP6_decodeMotionVector(pbi, &mv, CODE_INTER_PLUS_MV);
            x = mv.x;
            y = mv.y;
            break;
        case CODE_GOLDEN_MV:
            VP6_FindNearestandNextNearest(pbi, MBrow, MBcol, VP6_GOLDEN_FRAME, &type);
            VP6_decodeMotionVector(pbi, &mv, CODE_GOLDEN_MV);
            x = mv.x;
            y = mv.y;
            break;
        default:
            x = 0;
            y = 0;
            break;
        }

        pbi->MBMotionVector[MBrow * pbi->MBCols + MBcol].x = (INT16)x;
        pbi->MBMotionVector[MBrow * pbi->MBCols + MBcol].y = (INT16)y;

        // One vector and mode for all six blocks.
        for (k = 0; k < 6; k++)
        {
            pbi->mbi.Mv[k].x = (INT16)x;
            pbi->mbi.Mv[k].y = (INT16)y;
            pbi->mbi.BlockMode[k] = mode;
        }
    }
}

#endif // VP6_DECODEMODE_INL
