// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 motion vector entropy decoder setup: the key frame default probabilities and the reading of their updates
/// from an inter frame's header.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's; the tables are the binary's data).

#include "vp6/type_aliases.h"

#include "pbdll.h"
#include "decodemv.h"

/// Probabilities that the frame header updates a motion vector probability (0x825405FC), per component: is-short,
/// sign, the 7 short-tree and the 8 long-bit probabilities.
const unsigned char VP6_MvUpdateProbs[2][17] =
{
    { 237, 246, 253, 253, 254, 254, 254, 254, 254, 254, 254, 254, 254, 254, 250, 250, 252 },
    { 231, 243, 245, 253, 254, 254, 254, 254, 254, 254, 254, 254, 254, 254, 251, 251, 254 },
};

/// Key frame short-vector tree probabilities (0x82540620).
const unsigned char DefaultMvShortProbs[2][7] =
{
    { 225, 146, 172, 147, 214,  39, 156 },
    { 204, 170, 119, 235, 140, 230, 228 },
};

/// Key frame long-vector bit probabilities (0x82540630).
const unsigned char DefaultMvLongProbs[2][8] =
{
    { 247, 210, 135,  68, 138, 220, 239, 246 },
    { 244, 184, 201,  44, 173, 221, 239, 253 },
};

/// Key frame is-short probabilities (0x82540640).
const unsigned char DefaultIsShortProbs[2] = { 162, 164 };

/// Key frame sign probabilities (0x82540644).
const unsigned char DefaultSignProbs[2] = { 128, 128 };

/**
  \brief Reads the motion vector probability updates of an inter frame's header (7 bits each, never 0).
  \param pbi        The decoder instance (its first partition).
  \param FrameType  The frame type (not used).
*/
// 0x83CDEFD0
void VP6_ConfigureMvEntropyDecoder(PB_INSTANCE *pbi, UINT8 FrameType)
{
    int i;
    UINT32 j;
    UINT32 MvUpdateProbsOffset;

    (void)FrameType;

    for (i = 0; i < 2; i++)
    {
        if (VP6_DecodeBool(&pbi->br, VP6_MvUpdateProbs[i][0]))
        {
            pbi->IsMvShortProb[i] = (UINT8)(VP6_bitread(&pbi->br, 7) << 1);
            if (pbi->IsMvShortProb[i] == 0)
                pbi->IsMvShortProb[i] = 1;
        }

        if (VP6_DecodeBool(&pbi->br, VP6_MvUpdateProbs[i][1]))
        {
            pbi->MvSignProbs[i] = (UINT8)(VP6_bitread(&pbi->br, 7) << 1);
            if (pbi->MvSignProbs[i] == 0)
                pbi->MvSignProbs[i] = 1;
        }
    }

    // Short vector tree
    for (i = 0; i < 2; i++)
    {
        MvUpdateProbsOffset = 2;
        for (j = 0; j < 7; j++)
        {
            if (VP6_DecodeBool(&pbi->br, VP6_MvUpdateProbs[i][MvUpdateProbsOffset]))
            {
                pbi->MvShortProbs[i][j] = (UINT8)(VP6_bitread(&pbi->br, 7) << 1);
                if (pbi->MvShortProbs[i][j] == 0)
                    pbi->MvShortProbs[i][j] = 1;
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
            if (VP6_DecodeBool(&pbi->br, VP6_MvUpdateProbs[i][MvUpdateProbsOffset]))
            {
                pbi->MvSizeProbs[i][j] = (UINT8)(VP6_bitread(&pbi->br, 7) << 1);
                if (pbi->MvSizeProbs[i][j] == 0)
                    pbi->MvSizeProbs[i][j] = 1;
            }
            MvUpdateProbsOffset++;
        }
    }
}
