// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's frame coding loop: codes the macroblocks of a frame, measures the cost of the tokens, and
/// recodes at another quantizer until the frame size falls inside the rate control's limits; then packs the frame
/// and updates the reference frames.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names are
/// Skate 2's; local names and the inline helpers are reconstructions).

#include <string.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/misc_common.h"
#include "../../decode/cmn/TokenEntropy.h"
#include "encodemode.h"
#include "encodemv.h"

/// FrameType of a key frame.
#define BASE_FRAME              0

/// Number of DCT tokens (the token alphabet of one context).
#define TOKEN_COUNT             12

/// Number of zero run lengths with their own statistics.
#define ZRL_COUNT               64

/**
  \brief Computes the Shannon (entropy) cost of the frame's tokens from their counts (DC, AC per plane type,
         preceding token class and band, zero run lengths) and the per-token cost estimates of the next mode
         decision.
  \param cpi  The encoder instance.
  \return     The bits the tokens of the frame cost.
*/
// 0x83CE7640
UINT32 VP6_ShannonCost(CP_INSTANCE *cpi)
{
    UINT32 Bits = 0;
    UINT32 Sum;
    UINT32 Prob;
    UINT32 TokenCost;
    UINT32 i;
    UINT32 j;
    UINT32 t;
    UINT32 Band;
    UINT32 Prec;
    UINT32 Plane;

    // Per token: its probability (count over the context's total, 1 to 254 in 255ths) gives its cost, plus its extra
    // bits; the cost estimate is in quarter-units of VP6_ProbCost (at least 1; 256 for a context without tokens).
    for (i = 0; i < 2; i++)
    {
        Sum = 0;
        for (t = 0; t < TOKEN_COUNT; t++)
            Sum += cpi->FrameDcTokenDist[i][t];

        if (Sum)
        {
            for (t = 0; t < TOKEN_COUNT; t++)
            {
                Prob = (255 * cpi->FrameDcTokenDist[i][t]) / Sum;
                if (Prob > 254)
                    Prob = 254;
                else if (Prob == 0)
                    Prob = 1;

                TokenCost = VP6_ProbCost[Prob];
                Bits += ExtraBitLengths_VP6[t] * cpi->FrameDcTokenDist[i][t] +
                        ((cpi->FrameDcTokenDist[i][t] * TokenCost) >> 8);
                cpi->EstDcTokenCosts[i][t] = TokenCost >> 2;
                if (cpi->EstDcTokenCosts[i][t] == 0)
                    cpi->EstDcTokenCosts[i][t] = 1;
            }
        }
        else
        {
            for (t = 0; t < TOKEN_COUNT; t++)
                cpi->EstDcTokenCosts[i][t] = 256;
        }
    }

    for (Prec = 0; Prec < 2; Prec++)
    {
        for (Band = 0; Band < 6; Band++)
        {
            for (Plane = 0; Plane < 3; Plane++)
            {
                Sum = 0;
                for (t = 0; t < TOKEN_COUNT; t++)
                    Sum += cpi->FrameAcTokenDist[Plane][Prec][Band][t];

                if (Sum)
                {
                    for (t = 0; t < TOKEN_COUNT; t++)
                    {
                        Prob = (255 * cpi->FrameAcTokenDist[Plane][Prec][Band][t]) / Sum;
                        if (Prob > 254)
                            Prob = 254;
                        else if (Prob == 0)
                            Prob = 1;

                        TokenCost = VP6_ProbCost[Prob];
                        Bits += ExtraBitLengths_VP6[t] * cpi->FrameAcTokenDist[Plane][Prec][Band][t] +
                                ((cpi->FrameAcTokenDist[Plane][Prec][Band][t] * TokenCost) >> 8);
                        cpi->EstAcTokenCosts[Plane][Prec][Band][t] = TokenCost >> 2;
                        if (cpi->EstAcTokenCosts[Plane][Prec][Band][t] == 0)
                            cpi->EstAcTokenCosts[Plane][Prec][Band][t] = 1;
                    }
                }
                else
                {
                    for (t = 0; t < TOKEN_COUNT; t++)
                        cpi->EstAcTokenCosts[Plane][Prec][Band][t] = 256;
                }
            }
        }
    }

    for (i = 0; i < 2; i++)
    {
        Sum = 0;
        for (j = 0; j < ZRL_COUNT; j++)
            Sum += cpi->FrameZrlDist[i][j];

        if (Sum)
        {
            for (j = 0; j < ZRL_COUNT; j++)
            {
                Prob = (255 * cpi->FrameZrlDist[i][j]) / Sum;
                if (Prob > 255)
                    Prob = 255;
                else if (Prob == 0)
                    Prob = 1;

                TokenCost = VP6_ProbCost[Prob];
                Bits += (cpi->FrameZrlDist[i][j] * TokenCost) >> 8;
                cpi->EstZrlCosts[i][j] = TokenCost >> 2;
            }
        }
        else
        {
            // Binary bug, kept: j is ZRL_COUNT after the sum, so this sets the entry past the row (the next row's
            // first) instead of the whole row.
            cpi->EstZrlCosts[i][j] = 192;
        }
    }

    return Bits;
}

/**
  \brief Clears the frame's token statistics and codes all its macroblocks (one pass of EncodeData).
  \param cpi  The encoder instance.
*/
static __forceinline void EncodeFramePass(CP_INSTANCE *cpi)
{
    memset(cpi->FrameDcTokenDist, 0, sizeof(cpi->FrameDcTokenDist));
    memset(cpi->FrameDcTokenDist2, 0, sizeof(cpi->FrameDcTokenDist2));
    memset(cpi->FrameAcTokenDist, 0, sizeof(cpi->FrameAcTokenDist));
    memset(cpi->FrameAcTokenDist2, 0, sizeof(cpi->FrameAcTokenDist2));
    memset(cpi->FrameNzCount, 0, sizeof(cpi->FrameNzCount));
    memset(cpi->FrameZrlDist, 0, sizeof(cpi->FrameZrlDist));
    cpi->FrameZeroCount[0] = 0;
    cpi->FrameZeroCount[1] = 0;
    cpi->pb.CodedBlockIndex = 0;
    cpi->CoeffTokenPtr = cpi->CoeffTokens;

    EncodeFrameMbs(cpi);
    ClearSysState();
}

/**
  \brief Codes the current frame: codes its macroblocks, and while the frame's size is outside the rate control's
         limits (too big at a quantizer above the lowest allowed, or too small at one below the highest), adjusts
         the quantizer by bisection and codes it again; recodes once more with an updated scan order when that is
         allowed; packs the frame, makes it the last frame (and the golden frame on a key frame or golden frame
         refresh), and updates the motion vector and mode cost estimates.
  \param cpi  The encoder instance.
  \return     TRUE.
*/
// 0x83CE7A68
UINT32 EncodeData(CP_INSTANCE *cpi)
{
    PB_INSTANCE *pbi = &cpi->pb;
    UINT32 FrameBits = 0;
    UINT32 ModeMvBits = cpi->ModeMvCostEstimate >> 6;
    UINT32 UpperLimit;
    UINT32 LowerLimit;
    UINT32 MinQ;
    UINT32 MaxQ;
    UINT32 MidQ;
    UINT32 LastQ;
    UINT32 TokenBits;
    unsigned char *Swap;
    int OverPercent;

    if (VP6_GetFrameType(pbi) == BASE_FRAME)
    {
        // A key frame may overshoot its target more when the buffer is full enough; it is coded at no worse
        // than quantizer 20.
        LowerLimit = 0;
        if (cpi->BufferedMode && cpi->BufferLevel >= cpi->OptimalBufferLevel)
            UpperLimit = (14 * cpi->ThisFrameTarget) / 8;
        else
            UpperLimit = (10 * cpi->ThisFrameTarget) / 8;

        MinQ = cpi->Configuration.ActiveWorstQuality;
        if (MinQ < 20)
            MinQ = 20;
    }
    else
    {
        if (!cpi->BufferedMode || cpi->pass == 2)
        {
            LowerLimit = 0;
            UpperLimit = (14 * cpi->ThisFrameTarget) / 8;
        }
        else if (cpi->BufferLevel < cpi->OptimalBufferLevel)
        {
            if (cpi->EndUsage == USAGE_LOCAL_FILE_PLAYBACK)
            {
                UpperLimit = (cpi->ThisFrameTarget > cpi->PerFrameBandwidth) ? 2 * cpi->ThisFrameTarget
                                                                            : 2 * cpi->PerFrameBandwidth;
                LowerLimit = (3 * cpi->ThisFrameTarget) / 8;
            }
            else
            {
                UpperLimit =
                    ((cpi->MaxAllowedDatarate > 125) ? cpi->MaxAllowedDatarate * cpi->ThisFrameTarget
                                                       : 125 * cpi->ThisFrameTarget) / 100;
                LowerLimit = (3 * cpi->ThisFrameTarget) / 8;
            }
        }
        else
        {
            if (cpi->EndUsage == USAGE_LOCAL_FILE_PLAYBACK)
            {
                UpperLimit = (cpi->ThisFrameTarget > cpi->PerFrameBandwidth) ? 2 * cpi->ThisFrameTarget
                                                                            : 2 * cpi->PerFrameBandwidth;
                LowerLimit = (4 * cpi->ThisFrameTarget) / 8;
            }
            else
            {
                UpperLimit =
                    ((cpi->MaxAllowedDatarate > 150) ? cpi->MaxAllowedDatarate * cpi->ThisFrameTarget
                                                       : 150 * cpi->ThisFrameTarget) / 100;
                LowerLimit = (5 * cpi->ThisFrameTarget) / 8;
            }
        }

        MinQ = cpi->Configuration.ActiveWorstQuality;
    }

    MaxQ = cpi->Configuration.ActiveBestQuality;
    if (MaxQ > 60)
        MaxQ = 60;

    do
    {
        EncodeFramePass(cpi);

        // Quick compression in buffered mode codes every frame once.
        if (cpi->QuickCompress == 2 && cpi->BufferedMode)
            break;

        TokenBits = VP6_ShannonCost(cpi);
        FrameBits = TokenBits + ModeMvBits;

        // Too big already at the worst quantizer in use: lower that bound by one step per 6% over the limit.
        if (pbi->quantizer->FrameQIndex == cpi->Configuration.ActiveWorstQuality &&
            cpi->Configuration.ActiveWorstQuality > cpi->Configuration.WorstQuality && FrameBits > UpperLimit)
        {
            OverPercent = (100 * (FrameBits - UpperLimit)) / UpperLimit;
            while (OverPercent > 0 && cpi->Configuration.ActiveWorstQuality > cpi->Configuration.WorstQuality)
            {
                cpi->Configuration.ActiveWorstQuality--;
                OverPercent -= 6;
                MinQ = cpi->Configuration.ActiveWorstQuality;
            }
        }

        if (!((FrameBits > UpperLimit && pbi->quantizer->FrameQIndex > MinQ) ||
              (FrameBits < LowerLimit && pbi->quantizer->FrameQIndex < MaxQ)))
            break;

        LastQ = pbi->quantizer->FrameQIndex;

        if (FrameBits > UpperLimit)
        {
            // Too big: the next quantizer lies between the lowest allowed and this one.
            MidQ = (pbi->quantizer->FrameQIndex + MinQ) >> 1;
            MaxQ = LastQ - 1;
            if (pbi->quantizer->FrameQIndex == 0)
                MaxQ = 0;

            UpdateBpbCorrectionFactor(cpi, FrameBits);
            RegulateQ(cpi, (VP6_GetFrameType(pbi) == BASE_FRAME) ? (int)UpperLimit : cpi->ThisFrameTarget);

            if (pbi->quantizer->FrameQIndex < MidQ)
                ClampAndUpdateQ(cpi, MidQ);
            else if (pbi->quantizer->FrameQIndex > MaxQ)
                ClampAndUpdateQ(cpi, MaxQ);
        }
        else
        {
            // Too small: the next quantizer lies between this one and the highest allowed.
            MidQ = (pbi->quantizer->FrameQIndex + MaxQ + 1) >> 1;
            MinQ = LastQ + 1;
            if (pbi->quantizer->FrameQIndex >= 63)
                MinQ = 63;

            UpdateBpbCorrectionFactor(cpi, FrameBits);
            RegulateQ(cpi, cpi->ThisFrameTarget);

            if (pbi->quantizer->FrameQIndex < MinQ)
                ClampAndUpdateQ(cpi, MinQ);
            else if (pbi->quantizer->FrameQIndex > MidQ)
                ClampAndUpdateQ(cpi, MidQ);
        }
    }
    while (pbi->quantizer->FrameQIndex != LastQ);

    // Code the frame once more with the scan order predicted from its coefficients.
    if ((pbi->Configuration.Interlaced || cpi->AllowScanOrderUpdates) && !cpi->ErrorResilliantMode &&
        cpi->QuickCompress != 2)
    {
        PredictScanOrder(cpi);
        BuildScanOrder(pbi, cpi->NewScanOrderBands);
        EncodeFramePass(cpi);
    }

    // Big frames code their tokens with Huffman codes rather than the boolean coder.
    if (FrameBits > 16000)
        pbi->UseHuffman = TRUE;
    else
        pbi->UseHuffman = FALSE;

    PackCodedVideo(cpi);

    // The reconstructed frame becomes the last frame.
    Swap = pbi->LastFrameRecon;
    pbi->LastFrameRecon = pbi->ThisFrameRecon;
    pbi->ThisFrameRecon = Swap;
    UpdateUMVBorder(pbi->frameinfo, pbi->LastFrameRecon);

    if (pbi->FrameType == BASE_FRAME || pbi->RefreshGoldenFrame)
        memcpy(pbi->GoldenFrame, pbi->LastFrameRecon, pbi->ReconYPlaneSize + 2 * pbi->ReconUVPlaneSize);

    ClearSysState();

    BuildMVCostEstimates(cpi);
    BuildModeCostEstimates(cpi);

    return TRUE;
}
