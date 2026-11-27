// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's mode decision: for every macroblock the intra error, the errors of the inter and golden frame
/// modes with their candidate and searched motion vectors and of four vectors (one per luma block), each weighed by
/// its estimated bit cost or, with rate-distortion optimization (RdOpt), by actually coding the macroblock; the
/// chosen mode and vectors go into the fragment info, with the frame's mode and vector statistics.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter and local
/// names are Skate 2's where it has them; the static tables' names are reconstructions).

#include <stdlib.h>
#include <string.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/decodemv.h"
#include "encodemode.h"
#include "mcomp.h"

/// The decoder's out-of-line copy (this file does not include recon.inl, which defines it __forceinline).
void VP6_ReconstructBlock(PB_INSTANCE *pbi, BLOCK_POSITION bp);

/// Intra macroblocks get a quarter of the fragments as the initial count of every error bin.
#define ERROR_BINS              128

/// Macroblock errors (>> 8) are clamped to this range before they are summed into the frame's errors.
#define MIN_MB_ERROR            100
#define MAX_MB_ERROR            20000

/// A macroblock error above this (and well above the intra error) counts towards the frame's motion score.
#define MOTION_SCORE_ERROR      0x5000

/// "No result yet" for the errors and rate-distortion values of the searches.
#define LARGE_ERROR             0x10000000

/// Intra threshold per quantizer index (IntraThresh = value << 12).
static const UINT32 IntraThreshTable[64] =
{
    47, 46, 45, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28,
    27, 26, 25, 25, 24, 24, 23, 23, 22, 21, 21, 20, 19, 19, 18, 18,
    17, 17, 17, 16, 16, 15, 15, 14, 14, 13, 13, 12, 12, 11, 11, 10,
    9,  9,  9,  7,  6,  6,  5,  4,  4,  3,  3,  2,  1,  0,  0,  0,
};

/// Weight (128 = 1) of the intra error in the error an inter mode must beat, per quantizer index.
static const UINT32 IntraErrorWeight[64] =
{
    128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
    128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
    128, 128, 128, 128, 128, 128, 126, 122, 120, 118, 116, 114, 112, 110, 108, 106,
    104, 102, 100, 98,  94,  90,  88,  84,  80,  76,  72,  64,  56,  48,  32,  32,
};

/// Error per estimated bit of mode cost, per quantizer index (ErrorPerBit).
static const UINT32 ErrorPerBitTable[64] =
{
    300, 250, 200, 180, 170, 160, 150, 145, 140, 130, 120, 114, 110, 102, 98, 95,
    90,  85,  80,  78,  76,  74,  72,  70,  68,  64,  62,  58,  56,  54,  52, 50,
    49,  48,  47,  46,  45,  44,  43,  42,  41,  40,  39,  38,  37,  36,  35, 34,
    33,  33,  32,  31,  30,  27,  24,  19,  17,  15,  12,  9,   7,   4,   2,  1,
};

/// The error four vectors must save over the best macroblock mode, per quantizer index (MinImprovementForFourMV =
/// value << 12).
static const UINT32 FourMvThreshTable[64] =
{
    250, 225, 210, 200, 195, 180, 165, 150, 140, 130, 120, 114, 110, 102, 98, 95,
    90,  85,  80,  78,  76,  74,  72,  70,  68,  64,  62,  58,  56,  54,  52, 50,
    49,  48,  47,  46,  45,  44,  43,  42,  41,  40,  39,  38,  37,  36,  35, 34,
    33,  33,  32,  31,  30,  27,  24,  19,  17,  15,  12,  9,   7,   4,   2,  1,
};

/// MvEpbCorrection per tenth of the last frame's macroblocks that coded a new vector.
static const UINT32 MvEpbCorrectionTable[10] = { 650, 500, 400, 300, 250, 200, 150, 100, 75, 50 };

/// Rate-distortion lambda (before the new vector usage scale) and its divisor, per quantizer index.
static const UINT32 RdLambdaTable[64] =
{
    700, 650, 600, 550, 450, 450, 400, 375, 350, 325, 300, 275, 250, 225, 200, 190,
    180, 170, 160, 151, 142, 134, 126, 119, 112, 106, 100, 95,  90,  85,  80,  75,
    70,  66,  62,  58,  54,  50,  47,  44,  41,  38,  35,  33,  31,  29,  27,  25,
    23,  21,  19,  17,  15,  13,  11,  9,   7,   5,   3,   2,   3,   1,   1,   1,
};
static const UINT32 RdDivisorTable[64] =
{
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 2, 4,
};

/// Lambda scale (128 = 1) per tenth of the last frame's macroblocks that coded a new vector.
static const UINT32 NewMvUsageRdScale[10] = { 120, 125, 130, 140, 150, 165, 180, 195, 200, 220 };

/// Bits taken off a new vector's rate per tenth of the last frame's macroblocks that coded a new vector.
static const UINT32 NewMvUsageRateBias[10] = { 36, 15, 12, 4, 3, 2, 1, 0, 0, 0 };

/**
  \brief The reconstruction error of the current 8x8 block: the sum of its squared pixel errors plus twice the
         largest one, times 64.
  \param cpi  The encoder instance (pb.mbi.Source and Recon locate the block).
  \return     The error.
*/
// 0x83CE8050
unsigned int ComputeBlockReconError(CP_INSTANCE *cpi)
{
    UINT32 i;
    UINT32 j;
    int Error = 0;
    int MaxError = 0;
    int PixelError;
    UINT8 *SrcPtr = &cpi->yuv1ptr[cpi->pb.mbi.Source];
    UINT8 *ReconPtr = &cpi->pb.ThisFrameRecon[cpi->pb.mbi.Recon];

    for (i = 0; i < 8; i++)
    {
        for (j = 0; j < 8; j++)
        {
            PixelError = XX_LUT[SrcPtr[j] - ReconPtr[j]];
            Error += PixelError;
            if (PixelError > MaxError)
                MaxError = PixelError;
        }

        SrcPtr += cpi->pb.mbi.CurrentSourceStride;
        ReconPtr += cpi->pb.mbi.CurrentReconStride;
    }

    return (Error + 2 * MaxError) << 6;
}

/**
  \brief Saves what coding a macroblock changes (the macroblock info, its above and left block contexts and the last
         DC values), so a trial coding can be undone.
  \param cpi    The encoder instance.
  \param MBcol  The macroblock column.
*/
// 0x83CE8168
void RdSaveMbContext(CP_INSTANCE *cpi, UINT32 MBcol)
{
    PB_INSTANCE *pbi = &cpi->pb;

    memcpy(&cpi->CopyMbi, &pbi->mbi, sizeof(pbi->mbi));

    memcpy(cpi->AboveCopyY, &pbi->fc.AboveY[MBcol * 2], sizeof(cpi->AboveCopyY));
    memcpy(&cpi->AboveCopyU, &pbi->fc.AboveU[MBcol], sizeof(cpi->AboveCopyU));
    memcpy(&cpi->AboveCopyV, &pbi->fc.AboveV[MBcol], sizeof(cpi->AboveCopyV));

    memcpy(cpi->LeftYCopy, pbi->fc.LeftY, sizeof(cpi->LeftYCopy));
    memcpy(&cpi->LeftUCopy, &pbi->fc.LeftU, sizeof(cpi->LeftUCopy));
    memcpy(&cpi->LeftVCopy, &pbi->fc.LeftV, sizeof(cpi->LeftVCopy));

    memcpy(cpi->LastDcYCopy, pbi->fc.LastDcY, sizeof(cpi->LastDcYCopy));
    memcpy(cpi->LastDcUCopy, pbi->fc.LastDcU, sizeof(cpi->LastDcUCopy));
    memcpy(cpi->LastDcVCopy, pbi->fc.LastDcV, sizeof(cpi->LastDcVCopy));
}

/**
  \brief Restores what RdSaveMbContext saved.
  \param cpi    The encoder instance.
  \param MBcol  The macroblock column.
*/
// 0x83CE8320
void RdRestoresMbContext(CP_INSTANCE *cpi, UINT32 MBcol)
{
    PB_INSTANCE *pbi = &cpi->pb;

    memcpy(&pbi->fc.AboveY[MBcol * 2], cpi->AboveCopyY, sizeof(cpi->AboveCopyY));
    memcpy(&pbi->fc.AboveU[MBcol], &cpi->AboveCopyU, sizeof(cpi->AboveCopyU));
    memcpy(&pbi->fc.AboveV[MBcol], &cpi->AboveCopyV, sizeof(cpi->AboveCopyV));

    memcpy(pbi->fc.LeftY, cpi->LeftYCopy, sizeof(cpi->LeftYCopy));
    memcpy(&pbi->fc.LeftU, &cpi->LeftUCopy, sizeof(cpi->LeftUCopy));
    memcpy(&pbi->fc.LeftV, &cpi->LeftVCopy, sizeof(cpi->LeftVCopy));

    memcpy(pbi->fc.LastDcY, cpi->LastDcYCopy, sizeof(cpi->LastDcYCopy));
    memcpy(pbi->fc.LastDcU, cpi->LastDcUCopy, sizeof(cpi->LastDcUCopy));
    memcpy(pbi->fc.LastDcV, cpi->LastDcVCopy, sizeof(cpi->LastDcVCopy));

    memcpy(&pbi->mbi, &cpi->CopyMbi, sizeof(pbi->mbi));
}

/**
  \brief Codes one block as a trial (EncodeBlock with the token rate counted instead of coded) and adds its rate
         and reconstruction error. Optionally keeps the block's contexts after coding, per mode, for the mode
         decision to restore once the macroblock's mode is chosen.
  \param cpi                 The encoder instance.
  \param MBrow               Macroblock row.
  \param MBcol               Macroblock column.
  \param bp                  The block.
  \param Rate                Incremented by the block's token bits.
  \param Dist                Incremented by the block's reconstruction error.
  \param SaveBlockDcContext  Nonzero to keep the contexts in MbDcContexts[mode][bp].
*/
// 0x83CE8490
void EncodeBlock_RD(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol, BLOCK_POSITION bp, UINT32 *Rate, UINT32 *Dist,
                    int SaveBlockDcContext)
{
    PB_INSTANCE *pbi = &cpi->pb;

    PredictBlock(cpi, bp, MBrow, MBcol);
    fdct_short(cpi->DCTDataBuffer, cpi->DCT_codes);
    PredictDCE(cpi, bp, pbi->mbi.LastDc, pbi->mbi.Above, pbi->mbi.Left);
    VP6_quantize(pbi->quantizer, cpi->DCT_codes, pbi->mbi.Coeffs[bp], (UINT8)bp);

    pbi->FragCoefEOB = TokenizeFrag_RD(cpi, pbi->mbi.Coeffs[bp], pbi->mbi.Plane != 0, Rate);

    // Decode the block back as the decoder will see it.
    VP6_PredictDC(pbi, bp, pbi->mbi.LastDc, pbi->mbi.Above, pbi->mbi.Left);
    pbi->idct[pbi->FragCoefEOB](pbi->mbi.Coeffs[bp], pbi->quantizer->dequant_coeffs[VP6_QTableSelect[bp]],
                                pbi->ReconDataBuffer);
    VP6_ReconstructBlock(pbi, bp);

    *Dist += GetBlockReconErr(cpi);

    VP6_UpdateContextA(pbi, pbi->mbi.Above, bp);
    VP6_UpdateContext(pbi, pbi->mbi.Left, bp);

    if (SaveBlockDcContext)
    {
        memcpy(&cpi->MbDcContexts[pbi->mbi.Mode][bp].Above, pbi->mbi.Above, sizeof(BLOCK_CONTEXT));
        cpi->MbDcContexts[pbi->mbi.Mode][bp].AbovePtr = pbi->mbi.Above;
        memcpy(&cpi->MbDcContexts[pbi->mbi.Mode][bp].Left, pbi->mbi.Left, sizeof(BLOCK_CONTEXT));
        cpi->MbDcContexts[pbi->mbi.Mode][bp].LeftPtr = pbi->mbi.Left;
        cpi->MbDcContexts[pbi->mbi.Mode][bp].LastDc = *pbi->mbi.LastDc;
        cpi->MbDcContexts[pbi->mbi.Mode][bp].LastDcPtr = pbi->mbi.LastDc;
    }
}

/**
  \brief Codes the macroblock as a trial with the modes and vectors set in its fragments (SetMBMotionVectorsAndMode)
         and returns its rate and distortion; the contexts are restored afterwards.
  \param cpi           The encoder instance.
  \param FragsToCheck  The macroblock's six fragment indices.
  \param MBrow         Macroblock row.
  \param MBcol         Macroblock column.
  \param Rate          The token bits of the six blocks.
  \param Dist          Their reconstruction error.
*/
// 0x83CE8770
void EncodeMacroBlock_RD(CP_INSTANCE *cpi, UINT32 *FragsToCheck, UINT32 MBrow, UINT32 MBcol, UINT32 *Rate,
                         UINT32 *Dist)
{
    PB_INSTANCE *pbi = &cpi->pb;
    int i;

    RdSaveMbContext(cpi, MBcol);

    *Rate = 0;
    *Dist = 0;

    for (i = 0; i < 6; i++)
    {
        pbi->mbi.Mv[i].x = pbi->FragInfo[FragsToCheck[i]].MVectorX;
        pbi->mbi.Mv[i].y = pbi->FragInfo[FragsToCheck[i]].MVectorY;
    }

    // Luma (the source and reconstruction positions and strides were set up by PickMacroBlockMode)
    pbi->mbi.LastDc = pbi->fc.LastDcY;
    pbi->mbi.Left = &pbi->fc.LeftY[0];
    pbi->mbi.Recon = pbi->mbi.ReconPtr[0];
    pbi->mbi.Source = pbi->mbi.SourcePtr[0];
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2];
    EncodeBlock_RD(cpi, MBrow, MBcol, TOP_LEFT_Y_BLOCK, Rate, Dist, 1);

    pbi->mbi.Left = &pbi->fc.LeftY[0];
    pbi->mbi.Recon = pbi->mbi.ReconPtr[1];
    pbi->mbi.Source = pbi->mbi.SourcePtr[1];
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
    EncodeBlock_RD(cpi, MBrow, MBcol, TOP_RIGHT_Y_BLOCK, Rate, Dist, 1);

    pbi->mbi.Recon = pbi->mbi.ReconPtr[2];
    pbi->mbi.Left = &pbi->fc.LeftY[1];
    pbi->mbi.Source = pbi->mbi.SourcePtr[2];
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2];
    EncodeBlock_RD(cpi, MBrow, MBcol, BOTTOM_LEFT_Y_BLOCK, Rate, Dist, 1);

    pbi->mbi.Left = &pbi->fc.LeftY[1];
    pbi->mbi.Source = pbi->mbi.SourcePtr[3];
    pbi->mbi.Recon = pbi->mbi.ReconPtr[3];
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
    EncodeBlock_RD(cpi, MBrow, MBcol, BOTTOM_RIGHT_Y_BLOCK, Rate, Dist, 1);

    // Chroma: vectors in eighth pixels
    pbi->mbi.Recon = pbi->mbi.ReconPtr[4];
    pbi->mbi.MvShift = 3;
    pbi->mbi.MvModMask = 7;
    pbi->mbi.Source = pbi->mbi.SourcePtr[4];
    pbi->mbi.Left = &pbi->fc.LeftU;
    pbi->mbi.LastDc = pbi->fc.LastDcU;
    pbi->mbi.FrameReconStride = pbi->Configuration.UVStride;
    pbi->mbi.Plane = 1;
    pbi->mbi.FrameSourceStride = pbi->Configuration.VideoFrameWidth >> 1;
    pbi->mbi.CurrentSourceStride = pbi->Configuration.VideoFrameWidth >> 1;
    pbi->mbi.CurrentReconStride = pbi->Configuration.UVStride;
    pbi->mbi.Above = &pbi->fc.AboveU[MBcol];
    EncodeBlock_RD(cpi, MBrow, MBcol, U_BLOCK, Rate, Dist, 1);

    pbi->mbi.Recon = pbi->mbi.ReconPtr[5];
    pbi->mbi.Source = pbi->mbi.SourcePtr[5];
    pbi->mbi.Plane = 2;
    pbi->mbi.Left = &pbi->fc.LeftV;
    pbi->mbi.LastDc = pbi->fc.LastDcV;
    pbi->mbi.Above = &pbi->fc.AboveV[MBcol];
    EncodeBlock_RD(cpi, MBrow, MBcol, V_BLOCK, Rate, Dist, 1);

    RdRestoresMbContext(cpi, MBcol);
}

/**
  \brief The rate-distortion value of a trial coding: the rate scaled by the quantizer's lambda (and the last
         frame's new vector usage), plus the distortion.
  \param cpi   The encoder instance.
  \param Rate  The bits.
  \param Dist  The reconstruction error.
  \return      The value.
*/
// 0x83CE8B00
unsigned int RdFunction(CP_INSTANCE *cpi, UINT32 Rate, UINT32 Dist)
{
    UINT32 Lambda = RdLambdaTable[cpi->pb.quantizer->FrameQIndex];
    UINT32 Divisor = RdDivisorTable[cpi->pb.quantizer->FrameQIndex];

    Lambda = (NewMvUsageRdScale[cpi->LastFrameNewMvUsage] * Lambda) >> 7;
    if (Lambda < 1)
        Lambda = 1;

    return Lambda * Rate / Divisor + Dist;
}

/**
  \brief The estimated bit cost of a macroblock mode (modeCost).
  \param cpi    The encoder instance.
  \param MBrow  Macroblock row.
  \param MBcol  Macroblock column.
  \param mode   The coding mode.
  \return       The cost.
*/
// 0x83CE8B60
unsigned int RdModeCost(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol, UINT8 mode)
{
    return modeCost(cpi, MBrow, MBcol, (CODING_MODE)mode);
}

/**
  \brief Sets one fragment's coding mode and motion vector.
  \param pbi        The decoder instance of the encoder.
  \param FragIndex  The fragment.
  \param MV         The vector.
  \param Mode       The coding mode.
*/
// 0x83CE8B68
void SetFragMotionVectorAndMode(PB_INSTANCE *pbi, int FragIndex, MOTION_VECTOR *MV, CODING_MODE Mode)
{
    pbi->FragInfo[FragIndex].FragCodingMode = Mode;
    pbi->FragInfo[FragIndex].MVectorX = MV->x;
    pbi->FragInfo[FragIndex].MVectorY = MV->y;
}

/**
  \brief The mode decision of a key frame: every macroblock is intra; picks frame or field coding per macroblock
         (lower vertical variance) for interlaced input, resets the error bins and sums the intra errors.
  \param cpi  The encoder instance.
  \return     The frame's intra error (macroblock errors >> 8, each clamped to 100 .. 20000).
*/
// 0x83CE8BB0
unsigned int PickIntra(CP_INSTANCE *cpi)
{
    PB_INSTANCE *pbi = &cpi->pb;
    UINT32 MBrow;
    UINT32 MBcol;
    UINT32 FragIndex = 0;
    UINT32 UVFragIndex;
    UINT32 i;
    UINT32 Error;
    UINT32 IntraError = 0;
    int InterlacedMBs = 0;
    UINT32 BelowOffset = pbi->HFragments;
    UINT32 BelowRightOffset = BelowOffset + 1;

    for (i = 0; i < ERROR_BINS; i++)
        cpi->ErrorBins[i] = pbi->UnitFragments >> 2;

    for (cpi->ModeMvCostEstimate = 0, MBrow = BORDER_MBS; MBrow < pbi->MBRows - BORDER_MBS; MBrow++)
    {
        for (MBcol = BORDER_MBS; MBcol < pbi->MBCols - BORDER_MBS; MBcol++)
        {
            cpi->MBCodingMode = CODE_INTRA;

            pbi->mbi.Source = (pbi->Configuration.VideoFrameWidth * (MBrow - BORDER_MBS) + MBcol - BORDER_MBS) * 16 +
                              pbi->YDataOffset;
            pbi->mbi.Recon = (pbi->Configuration.YStride * MBrow + MBcol) * 16 + pbi->ReconYDataOffset;

            // Field coding when the fields vary less vertically than the frame
            if (pbi->Configuration.Interlaced && GetMBFrameVertVar(cpi) > GetMBFieldVertVar(cpi))
            {
                InterlacedMBs++;
                pbi->mbi.Interlaced = 1;
                pbi->MBInterlaced[MBrow * pbi->MBCols + MBcol] = 1;
                pbi->mbi.SourcePtr[2] = pbi->mbi.Source + pbi->Configuration.VideoFrameWidth;
                pbi->mbi.CurrentSourceStride = 2 * pbi->Configuration.VideoFrameWidth;
            }
            else
            {
                pbi->mbi.Interlaced = 0;
                pbi->MBInterlaced[MBrow * pbi->MBCols + MBcol] = 0;
                pbi->mbi.SourcePtr[2] = pbi->mbi.Source + 8 * pbi->Configuration.VideoFrameWidth;
                pbi->mbi.CurrentSourceStride = pbi->Configuration.VideoFrameWidth;
            }

            pbi->mbi.SourcePtr[0] = pbi->mbi.Source;
            pbi->mbi.SourcePtr[1] = pbi->mbi.Source + 8;
            pbi->mbi.SourcePtr[3] = pbi->mbi.SourcePtr[2] + 8;

            // All six fragments intra
            pbi->FragInfo[FragIndex].FragCodingMode = cpi->MBCodingMode;
            pbi->FragInfo[FragIndex + 1].FragCodingMode = cpi->MBCodingMode;
            pbi->FragInfo[FragIndex + BelowOffset].FragCodingMode = cpi->MBCodingMode;
            pbi->FragInfo[FragIndex + BelowRightOffset].FragCodingMode = cpi->MBCodingMode;

            // The chroma fragment of the macroblock (from its bottom right luma fragment)
            UVFragIndex = ((FragIndex + BelowRightOffset) / (2 * pbi->HFragments)) * (pbi->HFragments >> 1) +
                          ((FragIndex + BelowRightOffset) % pbi->HFragments >> 1);
            pbi->FragInfo[pbi->YPlaneFragments + UVFragIndex].FragCodingMode = cpi->MBCodingMode;
            pbi->FragInfo[pbi->YPlaneFragments + pbi->UVPlaneFragments + UVFragIndex].FragCodingMode =
                cpi->MBCodingMode;

            Error = GetMBIntraError(cpi) >> 8;
            if (Error < MIN_MB_ERROR)
                Error = MIN_MB_ERROR;
            else if (Error > MAX_MB_ERROR)
                Error = MAX_MB_ERROR;
            IntraError += Error;

            FragIndex += 2;
        }

        // Skip the macroblock row's second row of fragments
        FragIndex += pbi->HFragments;
    }

    pbi->probInterlaced = 255 - 254 * InterlacedMBs / pbi->MacroBlocks;

    return IntraError;
}

/**
  \brief Sets the macroblock's mode and gives all six of its fragments that mode and vector.
  \param cpi           The encoder instance.
  \param FragIndexes   The macroblock's six fragment indices.
  \param Mode          The coding mode.
  \param MotionVector  The vector.
*/
// 0x83CE8EA8
void SetMBMotionVectorsAndMode(CP_INSTANCE *cpi, UINT32 *FragIndexes, CODING_MODE Mode, MOTION_VECTOR *MotionVector)
{
    cpi->pb.mbi.Mode = Mode;

    SetFragMotionVectorAndMode(&cpi->pb, FragIndexes[0], MotionVector, Mode);
    SetFragMotionVectorAndMode(&cpi->pb, FragIndexes[1], MotionVector, Mode);
    SetFragMotionVectorAndMode(&cpi->pb, FragIndexes[2], MotionVector, Mode);
    SetFragMotionVectorAndMode(&cpi->pb, FragIndexes[3], MotionVector, Mode);
    SetFragMotionVectorAndMode(&cpi->pb, FragIndexes[4], MotionVector, Mode);
    SetFragMotionVectorAndMode(&cpi->pb, FragIndexes[5], MotionVector, Mode);
}

/**
  \brief Tries a macroblock mode with a given vector: its inter error plus its mode cost, or with RdOpt the
         rate-distortion value of coding it. Keeps it when it beats the best so far (with RdOpt also when its error
         and distortion are under half of the best ones).
  \param cpi           The encoder instance.
  \param FragsToCheck  The macroblock's six fragment indices.
  \param mode          The mode to try.
  \param ThisMVector   Its vector.
  \param MBrow         Macroblock row.
  \param MBcol         Macroblock column.
  \param Frame         The reference frame's reconstruction.
  \param BestMode      The best mode so far.
  \param Error         The best error so far.
  \param mv            The best vector so far.
  \param FourError     The four luma blocks' errors of this mode.
  \param BestRate      The best rate so far (RdOpt).
  \param BestDist      The best distortion so far (RdOpt).
  \param BestRd        The best rate-distortion value so far (RdOpt).
*/
// 0x83CE9080
void PickBetterMBMode(CP_INSTANCE *cpi, UINT32 *FragsToCheck, CODING_MODE mode, MOTION_VECTOR *ThisMVector,
                      UINT32 MBrow, UINT32 MBcol, UINT8 *Frame, CODING_MODE *BestMode, UINT32 *Error,
                      MOTION_VECTOR *mv, UINT32 *FourError, UINT32 *BestRate, UINT32 *BestDist, UINT32 *BestRd)
{
    UINT32 ModeCost;
    UINT32 ThisError;
    UINT32 Rate;
    UINT32 Dist;
    UINT32 Rd;

    if (cpi->RdOpt)
        ModeCost = RdModeCost(cpi, MBrow, MBcol, (UINT8)mode);
    else
        ModeCost = modeCost(cpi, MBrow, MBcol, mode);

    ThisError = cpi->ErrorPerBit * ModeCost;
    if (cpi->RdOpt || ThisError <= *Error)
    {
        ThisError += GetMBInterError(cpi, cpi->yuv1ptr, Frame, ThisMVector, FourError);

        if (cpi->RdOpt)
        {
            SetMBMotionVectorsAndMode(cpi, FragsToCheck, mode, ThisMVector);
            EncodeMacroBlock_RD(cpi, FragsToCheck, MBrow, MBcol, &Rate, &Dist);
            Rate += ModeCost;
            Rd = RdFunction(cpi, Rate, Dist);

            if (Rd < *BestRd || (ThisError < *Error >> 1 && Dist < *BestDist >> 1))
            {
                *BestRd = Rd;
                *BestRate = Rate;
                *BestDist = Dist;
                *BestMode = mode;
                *Error = ThisError;
                *mv = *ThisMVector;
            }
        }
        else if (ThisError < *Error)
        {
            *BestMode = mode;
            *Error = ThisError;
            *mv = *ThisMVector;
        }
    }
}

/**
  \brief Tries a macroblock mode with a searched vector (quick search, then an exhaustive search when allowed and
         the error is still high; or only the exhaustive search): its inter error plus its mode and vector costs, or
         with RdOpt the rate-distortion value of coding it. Keeps it when it beats the best so far.
  \param cpi                The encoder instance.
  \param FragsToCheck       The macroblock's six fragment indices.
  \param mode               The mode to try (CODE_INTER_PLUS_MV or CODE_GOLDEN_MV).
  \param Frame              The reference frame's reconstruction.
  \param MBrow              Macroblock row.
  \param MBcol              Macroblock column.
  \param BestMode           The best mode so far.
  \param Error              The best error so far.
  \param BestMV             The best vector so far.
  \param FullSearchEnabled  Nonzero to allow the exhaustive search after the quick one.
  \param FourErrors         The four luma blocks' errors of the vector found.
  \param BestRate           The best rate so far (RdOpt).
  \param BestDist           The best distortion so far (RdOpt).
  \param BestRd             The best rate-distortion value so far (RdOpt).
*/
// 0x83CE9228
void PickBetterMBModeAndMV(CP_INSTANCE *cpi, UINT32 *FragsToCheck, CODING_MODE mode, UINT8 *Frame, UINT32 MBrow,
                           UINT32 MBcol, CODING_MODE *BestMode, UINT32 *Error, MOTION_VECTOR *BestMV,
                           int FullSearchEnabled, UINT32 *FourErrors, UINT32 *BestRate, UINT32 *BestDist,
                           UINT32 *BestRd)
{
    UINT32 ModeCost;
    UINT32 ThisError;
    UINT32 TempError;
    UINT32 MvCost;
    UINT32 Rate;
    UINT32 Dist;
    UINT32 Rd;
    short x;
    short y;
    MOTION_VECTOR ThisMV;
    MOTION_VECTOR InterMVectEx;

    if (cpi->RdOpt)
        ModeCost = RdModeCost(cpi, MBrow, MBcol, (UINT8)mode);
    else
        ModeCost = modeCost(cpi, MBrow, MBcol, mode);

    if (cpi->RdOpt || cpi->ErrorPerBit * ModeCost <= *Error)
    {
        if (cpi->QuickCompress)
        {
            ThisError = GetMBMVInterError(cpi, mode, Frame, &ThisMV, FourErrors);

            if (FullSearchEnabled && ThisError > cpi->ExhaustiveSearchThresh && *Error > cpi->ExhaustiveSearchThresh)
            {
                TempError = GetMBMVExhaustiveSearch(cpi, mode, Frame, &InterMVectEx, FourErrors);
                if (TempError < ThisError)
                {
                    ThisError = TempError;
                    ThisMV.x = InterMVectEx.x;
                    ThisMV.y = InterMVectEx.y;
                }
            }
        }
        else
        {
            ThisError = GetMBMVExhaustiveSearch(cpi, mode, Frame, &ThisMV, FourErrors);
        }

        cpi->bc.BitCounter = 0;

        // The vector is coded against the nearest one when that comes from an adjacent macroblock
        x = ThisMV.x;
        y = ThisMV.y;
        if (mode == CODE_INTER_PLUS_MV)
        {
            if (cpi->pb.mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
            {
                x = ThisMV.x - cpi->pb.mbi.NearestInterMVect.x;
                y = ThisMV.y - cpi->pb.mbi.NearestInterMVect.y;
            }
        }
        else if (cpi->pb.mbi.NearestGMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            x = ThisMV.x - cpi->pb.mbi.NearestGoldMVect.x;
            y = ThisMV.y - cpi->pb.mbi.NearestGoldMVect.y;
        }

        MvCost = cpi->EstMvCostPtrX[x] + cpi->EstMvCostPtrY[y];
        ThisError = (cpi->MVErrorPerBit + (ThisError >> 13)) * MvCost + cpi->ErrorPerBit * ModeCost + ThisError;

        if (cpi->RdOpt)
        {
            SetMBMotionVectorsAndMode(cpi, FragsToCheck, mode, &ThisMV);
            EncodeMacroBlock_RD(cpi, FragsToCheck, MBrow, MBcol, &Rate, &Dist);
            Rate = Rate - NewMvUsageRateBias[cpi->LastFrameNewMvUsage] + MvCost + ModeCost;
            Rd = RdFunction(cpi, Rate, Dist);

            if (Rd < *BestRd || (ThisError < *Error >> 1 && Dist < *BestDist >> 1))
            {
                *BestRd = Rd;
                *BestRate = Rate;
                *BestDist = Dist;
                *BestMode = mode;
                *Error = ThisError;
                BestMV->x = ThisMV.x;
                BestMV->y = ThisMV.y;
            }
        }
        else if (ThisError < *Error)
        {
            *BestMode = mode;
            *Error = ThisError;
            BestMV->x = ThisMV.x;
            BestMV->y = ThisMV.y;
        }
    }
}

/**
  \brief Tries a block mode of a four-vector macroblock with a given vector: its error plus its mode cost, or (RdOpt
         above 1) the rate-distortion value of coding the block. Keeps it when it beats the best so far.
  \param cpi          The encoder instance.
  \param Frame        The reference frame's reconstruction (unused).
  \param MBrow        Macroblock row.
  \param MBcol        Macroblock column.
  \param Block        The luma block (0 .. 3).
  \param ThisMode     The block mode to try.
  \param ThisMv       Its vector.
  \param ThisError    Its prediction error.
  \param BestMode     The best block mode so far.
  \param BestError    The best error so far.
  \param BestMv       The best vector so far.
  \param BestRdValue  The best rate-distortion value so far.
*/
// 0x83CE9538
void PickBetterBMode(CP_INSTANCE *cpi, UINT8 *Frame, UINT32 MBrow, UINT32 MBcol, UINT32 Block, CODING_MODE ThisMode,
                     MOTION_VECTOR *ThisMv, UINT32 ThisError, CODING_MODE *BestMode, UINT32 *BestError,
                     MOTION_VECTOR *BestMv, UINT32 *BestRdValue)
{
    PB_INSTANCE *pbi = &cpi->pb;
    UINT32 ModeCost;
    UINT32 Rate;
    UINT32 Dist;
    UINT32 Rd;

    ModeCost = blockModeCost(cpi, MBrow, MBcol, ThisMode);
    ThisError += cpi->ErrorPerBit * ModeCost;

    if (cpi->RdOpt > 1)
    {
        Rate = 0;
        Dist = 0;
        RdSaveMbContext(cpi, MBcol);

        pbi->mbi.Mode = ThisMode;
        pbi->mbi.Mv[Block] = *ThisMv;
        pbi->mbi.LastDc = pbi->fc.LastDcY;
        pbi->mbi.Recon = pbi->mbi.ReconPtr[Block];
        pbi->mbi.Source = pbi->mbi.SourcePtr[Block];

        // Binary bug, kept: the above context is the one of the block to the right (EncodeMacroBlock_RD uses
        // AboveY[MBcol * 2] for the left blocks and AboveY[MBcol * 2 + 1] for the right ones).
        switch (Block)
        {
        case 1:
            pbi->mbi.Left = &pbi->fc.LeftY[0];
            pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 2];
            break;
        case 2:
            pbi->mbi.Left = &pbi->fc.LeftY[1];
            pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
            break;
        case 3:
            pbi->mbi.Left = &pbi->fc.LeftY[1];
            pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 2];
            break;
        case 0:
            pbi->mbi.Left = &pbi->fc.LeftY[0];
            pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
            break;
        default:
            pbi->mbi.Left = &pbi->fc.LeftY[0];
            pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
            break;
        }

        EncodeBlock_RD(cpi, MBrow, MBcol, (BLOCK_POSITION)Block, &Rate, &Dist, 0);
        RdRestoresMbContext(cpi, MBcol);

        Rate += ModeCost;
        Rd = RdFunction(cpi, Rate, Dist);

        if (Rd < *BestRdValue || ThisError < *BestError >> 1)
        {
            *BestMode = ThisMode;
            *BestError = ThisError;
            *BestRdValue = Rd;
            *BestMv = *ThisMv;
        }
    }
    else if (ThisError < *BestError)
    {
        *BestMode = ThisMode;
        *BestError = ThisError;
        *BestMv = *ThisMv;
    }
}

/**
  \brief Tries a block mode of a four-vector macroblock with a searched vector: its error plus its mode and vector
         costs, or (RdOpt above 1) the rate-distortion value of coding the block. Keeps it when it beats the best so
         far.
  \param cpi                The encoder instance.
  \param Frame              The reference frame's reconstruction.
  \param MBrow              Macroblock row.
  \param MBcol              Macroblock column.
  \param Block              The luma block (0 .. 3).
  \param ThisMode           The block mode to try (CODE_INTER_PLUS_MV).
  \param BestMode           The best block mode so far.
  \param BestError          The best error so far.
  \param BestMV             The best vector so far.
  \param BestRdValue        The best rate-distortion value so far.
  \param FullSearchEnabled  Unused.
*/
// 0x83CE9788
void PickBetterBModeAndMV(CP_INSTANCE *cpi, UINT8 *Frame, UINT32 MBrow, UINT32 MBcol, UINT32 Block,
                          CODING_MODE ThisMode, CODING_MODE *BestMode, UINT32 *BestError, MOTION_VECTOR *BestMV,
                          UINT32 *BestRdValue, int FullSearchEnabled)
{
    PB_INSTANCE *pbi = &cpi->pb;
    UINT32 ModeCost;
    UINT32 ErrorCost;
    UINT32 ThisError;
    UINT32 MvCost;
    UINT32 Rate;
    UINT32 Dist;
    UINT32 Rd;
    short x;
    short y;
    MOTION_VECTOR ThisMV;

    ModeCost = blockModeCost(cpi, MBrow, MBcol, ThisMode);
    ErrorCost = cpi->ErrorPerBit * ModeCost;

    if (cpi->RdOpt || ErrorCost <= *BestError)
    {
        if (cpi->QuickCompress)
            ThisError = GetBMVSearch(cpi, Frame, &ThisMV);
        else
            ThisError = GetBMVExhaustiveSearch(cpi, Frame, &ThisMV);
        ThisError += ErrorCost;

        // The vector is coded against the nearest one when that comes from an adjacent macroblock
        x = ThisMV.x;
        y = ThisMV.y;
        if (pbi->mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            y = ThisMV.y - pbi->mbi.NearestInterMVect.y;
            x = ThisMV.x - pbi->mbi.NearestInterMVect.x;
        }

        MvCost = cpi->EstMvCostPtrX[x] + cpi->EstMvCostPtrY[y];
        ThisError = (cpi->MVErrorPerBit + (ThisError >> 13)) * MvCost + ThisError;

        if (cpi->RdOpt > 1)
        {
            Rate = 0;
            Dist = 0;
            RdSaveMbContext(cpi, MBcol);

            pbi->mbi.Mode = ThisMode;
            pbi->mbi.Mv[Block].x = ThisMV.x;
            pbi->mbi.Mv[Block].y = ThisMV.y;
            pbi->mbi.LastDc = pbi->fc.LastDcY;
            pbi->mbi.Recon = pbi->mbi.ReconPtr[Block];
            pbi->mbi.Source = pbi->mbi.SourcePtr[Block];

            // Binary bug, kept: the above context is the one of the block to the right (see PickBetterBMode).
            switch (Block)
            {
            case 0:
                pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
                pbi->mbi.Left = &pbi->fc.LeftY[0];
                break;
            case 1:
                pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 2];
                pbi->mbi.Left = &pbi->fc.LeftY[0];
                break;
            case 2:
                pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
                pbi->mbi.Left = &pbi->fc.LeftY[1];
                break;
            case 3:
                pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 2];
                pbi->mbi.Left = &pbi->fc.LeftY[1];
                break;
            }

            EncodeBlock_RD(cpi, MBrow, MBcol, (BLOCK_POSITION)Block, &Rate, &Dist, 0);
            RdRestoresMbContext(cpi, MBcol);

            Rate += MvCost + ModeCost;
            Rd = RdFunction(cpi, Rate, Dist);

            if (Rd < *BestRdValue || ThisError < *BestError >> 1)
            {
                *BestMode = ThisMode;
                *BestError = ThisError;
                *BestRdValue = Rd;
                BestMV->x = ThisMV.x;
                BestMV->y = ThisMV.y;
            }
        }
        else if (ThisError < *BestError)
        {
            *BestMode = ThisMode;
            *BestError = ThisError;
            BestMV->x = ThisMV.x;
            BestMV->y = ThisMV.y;
        }
    }
}

/**
  \brief Picks the mode and vector of one luma block of a four-vector macroblock: no vector, the nearest and near
         vectors (when nonzero), then a searched vector when the error is still high (always with RdOpt above 1).
  \param cpi        The encoder instance.
  \param MBrow      Macroblock row.
  \param MBcol      Macroblock column.
  \param Block      The luma block (0 .. 3).
  \param BestMode   The block's mode.
  \param BestMVect  Its vector.
  \param BestError  Its error.
*/
// 0x83CE9A90
void PickBlockMode(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol, UINT32 Block, CODING_MODE *BestMode,
                   MOTION_VECTOR *BestMVect, UINT32 *BestError)
{
    MOTION_VECTOR BestSoFarMVect;
    MOTION_VECTOR ZeroMVect;
    UINT32 BestSoFarError = LARGE_ERROR;
    CODING_MODE BestSoFarMode = CODE_INTER_NO_MV;
    UINT32 BestSoFarRdValue = LARGE_ERROR;

    BestSoFarMVect.x = 0;
    BestSoFarMVect.y = 0;
    ZeroMVect.x = 0;
    ZeroMVect.y = 0;

    PickBetterBMode(cpi, cpi->pb.LastFrameRecon, MBrow, MBcol, Block, CODE_INTER_NO_MV, &ZeroMVect,
                    cpi->ZeroError[Block], &BestSoFarMode, &BestSoFarError, &BestSoFarMVect, &BestSoFarRdValue);

    if (cpi->pb.mbi.NearestInterMVect.x != 0 || cpi->pb.mbi.NearestInterMVect.y != 0)
        PickBetterBMode(cpi, cpi->pb.LastFrameRecon, MBrow, MBcol, Block, CODE_INTER_NEAREST_MV,
                        &cpi->pb.mbi.NearestInterMVect, cpi->NearestError[Block], &BestSoFarMode, &BestSoFarError,
                        &BestSoFarMVect, &BestSoFarRdValue);

    if (cpi->pb.mbi.NearInterMVect.x != 0 || cpi->pb.mbi.NearInterMVect.y != 0)
        PickBetterBMode(cpi, cpi->pb.LastFrameRecon, MBrow, MBcol, Block, CODE_INTER_NEAR_MV,
                        &cpi->pb.mbi.NearInterMVect, cpi->NearError[Block], &BestSoFarMode, &BestSoFarError,
                        &BestSoFarMVect, &BestSoFarRdValue);

    if (cpi->RdOpt > 1 || BestSoFarError > cpi->MinErrorForBlockMVSearch)
        PickBetterBModeAndMV(cpi, cpi->pb.LastFrameRecon, MBrow, MBcol, Block, CODE_INTER_PLUS_MV, &BestSoFarMode,
                             &BestSoFarError, &BestSoFarMVect, &BestSoFarRdValue, 1);

    *BestMode = BestSoFarMode;
    *BestError = BestSoFarError;
    BestMVect->x = BestSoFarMVect.x;
    BestMVect->y = BestSoFarMVect.y;
}

/**
  \brief Adds a vector to the frame's motion vector statistics.
  \param cpi  The encoder instance.
  \param x    Horizontal component.
  \param y    Vertical component.
*/
#define ADD_MV_STATS(cpi, x, y)                     \
    do                                              \
    {                                               \
        (cpi)->FrameMvStats.NumMvs++;               \
        (cpi)->FrameMvStats.SumAbsX += abs(x);      \
        (cpi)->FrameMvStats.SumAbsY += abs(y);      \
        (cpi)->FrameMvStats.SumX += (x);            \
        (cpi)->FrameMvStats.SumY += (y);            \
        (cpi)->FrameMvStats.SumXSq += (x) * (x);    \
        (cpi)->FrameMvStats.SumYSq += (y) * (y);    \
    } while (0)

/// Puts back the above and left contexts and the last DC value one block's trial coding in a mode left
/// (EncodeBlock_RD keeps them in MbDcContexts).
#define RESTORE_BLOCK_CONTEXT(cpi, Mode, Block)                                                                    \
    do                                                                                                             \
    {                                                                                                              \
        memcpy((cpi)->MbDcContexts[Mode][Block].AbovePtr, &(cpi)->MbDcContexts[Mode][Block].Above,                 \
               sizeof(BLOCK_CONTEXT));                                                                             \
        memcpy((cpi)->MbDcContexts[Mode][Block].LeftPtr, &(cpi)->MbDcContexts[Mode][Block].Left,                   \
               sizeof(BLOCK_CONTEXT));                                                                             \
        *(cpi)->MbDcContexts[Mode][Block].LastDcPtr = (cpi)->MbDcContexts[Mode][Block].LastDc;                     \
    } while (0)

/**
  \brief Picks the coding mode and vectors of one macroblock of an inter frame: frame or field coding, the intra
         error, the inter and golden frame modes with no, the nearest and the near vectors and with a searched
         vector, and four vectors; then records the choice in the fragment info and the frame's mode, vector and
         error statistics.
  \param cpi         The encoder instance.
  \param MBrow       Macroblock row.
  \param MBcol       Macroblock column.
  \param InterError  The frame's inter error (incremented).
  \param IntraError  The frame's intra error (incremented).
*/
// 0x83CE9C70
void PickMacroBlockMode(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol, UINT32 *InterError, UINT32 *IntraError)
{
    PB_INSTANCE *pbi = &cpi->pb;
    UINT32 YFragIndex;
    UINT32 UVFragIndex;
    UINT32 FragsToCheck[6];
    UINT32 UVSource;
    UINT32 UVRecon;
    UINT32 MBIntraError;
    UINT32 ThisIntraError;
    UINT32 IntraModeCost;
    UINT32 FourModeCost;
    UINT32 FourModeError;
    UINT32 TempError;
    UINT32 Error;
    UINT32 Rate;
    UINT32 Dist;
    UINT32 Rd;
    UINT32 BestError;
    UINT32 BestRate;
    UINT32 BestDist;
    UINT32 BestRd;
    UINT32 GoldenErrors[4];
    CODING_MODE BestMode;
    CODING_MODE FourMode[4];
    MOTION_VECTOR MVect;
    MOTION_VECTOR ZeroMVect;
    MOTION_VECTOR FourMVect[6];
    INT32 type;
    INT32 type2;
    int ErrorBin;
    int x;
    int y;
    short dx;
    short dy;
    int Block;

    // Fragment indices of the six blocks (the fragment grid has no border)
    YFragIndex = 2 * (pbi->HFragments * (MBrow - BORDER_MBS) + MBcol - BORDER_MBS);
    UVFragIndex = ((pbi->HFragments * (MBrow - BORDER_MBS)) >> 1) + MBcol - BORDER_MBS;
    FragsToCheck[0] = YFragIndex;
    FragsToCheck[1] = YFragIndex + 1;
    FragsToCheck[2] = YFragIndex + pbi->HFragments;
    FragsToCheck[3] = YFragIndex + pbi->HFragments + 1;
    FragsToCheck[4] = pbi->YPlaneFragments + UVFragIndex;
    FragsToCheck[5] = pbi->YPlaneFragments + pbi->UVPlaneFragments + UVFragIndex;

    // Luma: vectors in quarter pixels
    pbi->mbi.MvModMask = 3;
    pbi->mbi.MvShift = 2;
    pbi->mbi.FrameSourceStride = pbi->Configuration.VideoFrameWidth;
    pbi->mbi.FrameReconStride = pbi->Configuration.YStride;
    pbi->mbi.Plane = 0;
    pbi->mbi.Source = (pbi->Configuration.VideoFrameWidth * (MBrow - BORDER_MBS) + MBcol - BORDER_MBS) * 16 +
                      pbi->YDataOffset;
    pbi->mbi.Recon = (pbi->Configuration.YStride * MBrow + MBcol) * 16 + pbi->ReconYDataOffset;

    MVect.x = 0;
    MVect.y = 0;
    ZeroMVect.x = 0;
    ZeroMVect.y = 0;

    // Field coding when the fields vary less vertically than the frame: the blocks take every other row
    if (pbi->Configuration.Interlaced && GetMBFrameVertVar(cpi) > GetMBFieldVertVar(cpi))
    {
        pbi->mbi.Interlaced = 1;
        pbi->MBInterlaced[MBrow * pbi->MBCols + MBcol] = 1;
        pbi->mbi.SourcePtr[0] = pbi->mbi.Source;
        pbi->mbi.ReconPtr[0] = pbi->mbi.Recon;
        pbi->mbi.ReconPtr[2] = pbi->mbi.Recon + pbi->Configuration.YStride;
        pbi->mbi.SourcePtr[2] = pbi->mbi.Source + pbi->Configuration.VideoFrameWidth;
        pbi->mbi.SourcePtr[1] = pbi->mbi.Source + 8;
        pbi->mbi.ReconPtr[1] = pbi->mbi.Recon + 8;
        pbi->mbi.CurrentReconStride = 2 * pbi->Configuration.YStride;
        pbi->mbi.CurrentSourceStride = 2 * pbi->Configuration.VideoFrameWidth;
    }
    else
    {
        pbi->mbi.Interlaced = 0;
        pbi->MBInterlaced[MBrow * pbi->MBCols + MBcol] = 0;
        pbi->mbi.CurrentReconStride = pbi->Configuration.YStride;
        pbi->mbi.CurrentSourceStride = pbi->Configuration.VideoFrameWidth;
        pbi->mbi.SourcePtr[0] = pbi->mbi.Source;
        pbi->mbi.ReconPtr[0] = pbi->mbi.Recon;
        pbi->mbi.SourcePtr[2] = pbi->mbi.Source + 8 * pbi->Configuration.VideoFrameWidth;
        pbi->mbi.ReconPtr[2] = pbi->mbi.Recon + 8 * pbi->Configuration.YStride;
        pbi->mbi.SourcePtr[1] = pbi->mbi.Source + 8;
        pbi->mbi.ReconPtr[1] = pbi->mbi.Recon + 8;
    }
    pbi->mbi.SourcePtr[3] = pbi->mbi.SourcePtr[2] + 8;
    pbi->mbi.ReconPtr[3] = pbi->mbi.ReconPtr[2] + 8;

    // The chroma blocks are only coded by the rate-distortion trials
    if (cpi->RdOpt)
    {
        UVSource = ((pbi->Configuration.VideoFrameWidth >> 1) * (MBrow - BORDER_MBS) + MBcol - BORDER_MBS) * 8;
        UVRecon = (pbi->Configuration.UVStride * MBrow + MBcol) * 8;
        pbi->mbi.SourcePtr[4] = pbi->UDataOffset + UVSource;
        pbi->mbi.ReconPtr[4] = pbi->ReconUDataOffset + UVRecon;
        pbi->mbi.SourcePtr[5] = pbi->VDataOffset + UVSource;
        pbi->mbi.ReconPtr[5] = pbi->ReconVDataOffset + UVRecon;
    }

    VP6_FindNearestandNextNearest(pbi, MBrow, MBcol, VP6_PREVIOUS_FRAME, &type);
    VP6_FindNearestandNextNearest(pbi, MBrow, MBcol, VP6_GOLDEN_FRAME, &type2);

    // Intra
    MBIntraError = GetMBIntraError(cpi);
    TempError = MBIntraError >> 8;
    if (TempError < MIN_MB_ERROR)
        TempError = MIN_MB_ERROR;
    else if (TempError > MAX_MB_ERROR)
        TempError = MAX_MB_ERROR;
    *IntraError += TempError;

    IntraModeCost = modeCost(cpi, MBrow, MBcol, CODE_INTRA);
    BestMode = CODE_INTRA;
    ThisIntraError = cpi->ErrorPerBit * IntraModeCost + MBIntraError;

    // An inter mode must beat the (weighted) intra error plus the intra threshold, halved after an intra macroblock
    TempError = cpi->IntraThresh;
    if (cpi->MBCodingMode == CODE_INTRA)
        TempError >>= 1;
    BestError = TempError + IntraErrorWeight[pbi->quantizer->FrameQIndex] * (ThisIntraError >> 7);

    if (cpi->RdOpt)
    {
        SetMBMotionVectorsAndMode(cpi, FragsToCheck, CODE_INTRA, &ZeroMVect);
        EncodeMacroBlock_RD(cpi, FragsToCheck, MBrow, MBcol, &BestRate, &BestDist);
        BestRate += IntraModeCost;
        BestRd = RdFunction(cpi, BestRate, BestDist);
    }

    // The previous frame with no, the nearest and the near vector (not in a golden frame recovery frame)
    if (!cpi->GfRecoveryFrame)
        PickBetterMBMode(cpi, FragsToCheck, CODE_INTER_NO_MV, &ZeroMVect, MBrow, MBcol, pbi->LastFrameRecon,
                         &BestMode, &BestError, &MVect, cpi->ZeroError, &BestRate, &BestDist, &BestRd);

    if (!cpi->GfRecoveryFrame && (pbi->mbi.NearestInterMVect.x != 0 || pbi->mbi.NearestInterMVect.y != 0))
        PickBetterMBMode(cpi, FragsToCheck, CODE_INTER_NEAREST_MV, &pbi->mbi.NearestInterMVect, MBrow, MBcol,
                         pbi->LastFrameRecon, &BestMode, &BestError, &MVect, cpi->NearestError, &BestRate,
                         &BestDist, &BestRd);

    if (!cpi->GfRecoveryFrame && (pbi->mbi.NearInterMVect.x != 0 || pbi->mbi.NearInterMVect.y != 0))
        PickBetterMBMode(cpi, FragsToCheck, CODE_INTER_NEAR_MV, &pbi->mbi.NearInterMVect, MBrow, MBcol,
                         pbi->LastFrameRecon, &BestMode, &BestError, &MVect, cpi->NearError, &BestRate, &BestDist,
                         &BestRd);

    // The golden frame with no, the nearest and the near vector
    PickBetterMBMode(cpi, FragsToCheck, CODE_USING_GOLDEN, &ZeroMVect, MBrow, MBcol, pbi->GoldenFrame, &BestMode,
                     &BestError, &MVect, GoldenErrors, &BestRate, &BestDist, &BestRd);

    if (pbi->mbi.NearestGoldMVect.x != 0 || pbi->mbi.NearestGoldMVect.y != 0)
        PickBetterMBMode(cpi, FragsToCheck, CODE_GOLD_NEAREST_MV, &pbi->mbi.NearestGoldMVect, MBrow, MBcol,
                         pbi->GoldenFrame, &BestMode, &BestError, &MVect, GoldenErrors, &BestRate, &BestDist,
                         &BestRd);

    if (pbi->mbi.NearGoldMVect.x != 0 || pbi->mbi.NearGoldMVect.y != 0)
        PickBetterMBMode(cpi, FragsToCheck, CODE_GOLD_NEAR_MV, &pbi->mbi.NearGoldMVect, MBrow, MBcol,
                         pbi->GoldenFrame, &BestMode, &BestError, &MVect, GoldenErrors, &BestRate, &BestDist,
                         &BestRd);

    // The error histogram the speed settings take their search thresholds from (PickModes)
    ErrorBin = BestError >> 17;
    if (ErrorBin > ERROR_BINS - 1)
        cpi->ErrorBins[ERROR_BINS - 1]++;
    else
        cpi->ErrorBins[ErrorBin]++;

    // Searched vectors: the previous frame (full search allowed), then the golden frame
    if (!cpi->GfRecoveryFrame && BestError > cpi->MinErrorForMacroBlockMVSearch)
        PickBetterMBModeAndMV(cpi, FragsToCheck, CODE_INTER_PLUS_MV, pbi->LastFrameRecon, MBrow, MBcol, &BestMode,
                              &BestError, &MVect, 1, cpi->BestError, &BestRate, &BestDist, &BestRd);

    if (BestError > cpi->MinErrorForGoldenMVSearch)
        PickBetterMBModeAndMV(cpi, FragsToCheck, CODE_GOLDEN_MV, pbi->GoldenFrame, MBrow, MBcol, &BestMode,
                              &BestError, &MVect, 0, GoldenErrors, &BestRate, &BestDist, &BestRd);

    // Four vectors, one per luma block (the chroma blocks take their average)
    FourModeCost = modeCost(cpi, MBrow, MBcol, CODE_INTER_FOURMV);
    FourModeError = cpi->ErrorPerBit * FourModeCost;

    if (!cpi->GfRecoveryFrame && FourModeError + cpi->MinImprovementForFourMV < BestError)
    {
        Rate = 0;
        Dist = 0;

        for (Block = 0; Block < 4; Block++)
        {
            pbi->mbi.Recon = pbi->mbi.ReconPtr[Block];
            pbi->mbi.Source = pbi->mbi.SourcePtr[Block];
            PickBlockMode(cpi, MBrow, MBcol, Block, &FourMode[Block], &FourMVect[Block], &Error);
            FourModeError += Error;
        }

        // The chroma vector: the luma vectors' average, rounded away from zero
        x = (short)(FourMVect[0].x + FourMVect[1].x + FourMVect[2].x + FourMVect[3].x);
        if (x < 0)
            x -= 2;
        else
            x += 2;
        FourMVect[4].x = (short)(x / 4);
        FourMVect[5].x = (short)(x / 4);

        y = (short)(FourMVect[0].y + FourMVect[1].y + FourMVect[2].y + FourMVect[3].y);
        if (y < 0)
            y -= 2;
        else
            y += 2;
        FourMVect[4].y = (short)(y / 4);
        FourMVect[5].y = (short)(y / 4);

        if (cpi->RdOpt)
        {
            pbi->mbi.Mode = CODE_INTER_FOURMV;
            for (Block = 0; Block < 4; Block++)
                SetFragMotionVectorAndMode(pbi, FragsToCheck[Block], &FourMVect[Block], FourMode[Block]);
            SetFragMotionVectorAndMode(pbi, FragsToCheck[4], &FourMVect[4], CODE_INTER_FOURMV);
            SetFragMotionVectorAndMode(pbi, FragsToCheck[5], &FourMVect[5], CODE_INTER_FOURMV);

            EncodeMacroBlock_RD(cpi, FragsToCheck, MBrow, MBcol, &Rate, &Dist);
            Rate += FourModeCost;

            for (Block = 0; Block < 4; Block++)
            {
                Rate += blockModeCost(cpi, MBrow, MBcol, FourMode[Block]);

                if (FourMode[Block] == CODE_INTER_PLUS_MV)
                {
                    dx = FourMVect[Block].x;
                    dy = FourMVect[Block].y;
                    if (pbi->mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
                    {
                        dx -= pbi->mbi.NearestInterMVect.x;
                        dy -= pbi->mbi.NearestInterMVect.y;
                    }
                    Rate += cpi->EstMvCostPtrX[dx] + cpi->EstMvCostPtrY[dy];
                }
            }

            Rd = RdFunction(cpi, Rate, Dist);
            if (Rd < BestRd)
            {
                BestRate = Rate;
                BestError = FourModeError;
                BestMode = CODE_INTER_FOURMV;
            }
        }
        else if (FourModeError + cpi->MinImprovementForFourMV < BestError)
        {
            BestError = FourModeError;
            BestMode = CODE_INTER_FOURMV;
        }
    }

    // The frame's inter error: the best error without its mode cost
    if (BestMode == CODE_INTRA)
        TempError = ThisIntraError - modeCost(cpi, MBrow, MBcol, CODE_INTRA) * cpi->ErrorPerBit;
    else
        TempError = BestError - modeCost(cpi, MBrow, MBcol, BestMode) * cpi->ErrorPerBit;
    TempError >>= 8;
    if (TempError < MIN_MB_ERROR)
        TempError = MIN_MB_ERROR;
    else if (TempError > MAX_MB_ERROR)
        TempError = MAX_MB_ERROR;
    *InterError += TempError;

    cpi->ModeMvCostEstimate += modeCost(cpi, MBrow, MBcol, BestMode);

    // Mode statistics per mode context, and whether the mode repeats the last one
    if (pbi->mbi.NearestInterMVect.x != 0 || pbi->mbi.NearestInterMVect.y != 0)
    {
        if (pbi->mbi.NearInterMVect.x != 0 || pbi->mbi.NearInterMVect.y != 0)
            type = MODE_CONTEXT_NEAREST_AND_NEAR;
        else
            type = MODE_CONTEXT_NEAREST_ONLY;
    }
    else
    {
        type = MODE_CONTEXT_NO_NEAREST;
    }
    cpi->CountModeSameAsLast[type][BestMode] += (BestMode == cpi->MBCodingMode);
    cpi->CountModeDiffFrLast[type][BestMode] += (BestMode != cpi->MBCodingMode);
    cpi->MBModeCount[type][BestMode]++;
    cpi->MBCodingMode = (UINT8)BestMode;

    switch (BestMode)
    {
    case CODE_INTER_FOURMV:
        for (Block = 0; Block < 4; Block++)
        {
            cpi->BModeCount[FourMode[Block]]++;
            cpi->ModeMvCostEstimate += blockModeCost(cpi, MBrow, MBcol, FourMode[Block]);
        }

        for (Block = 0; Block < 4; Block++)
            SetFragMotionVectorAndMode(pbi, FragsToCheck[Block], &FourMVect[Block], FourMode[Block]);
        SetFragMotionVectorAndMode(pbi, FragsToCheck[4], &FourMVect[4], CODE_INTER_FOURMV);
        SetFragMotionVectorAndMode(pbi, FragsToCheck[5], &FourMVect[5], CODE_INTER_FOURMV);

        for (Block = 0; Block < 4; Block++)
        {
            if (FourMode[Block] == CODE_INTER_PLUS_MV)
            {
                dx = FourMVect[Block].x;
                dy = FourMVect[Block].y;
                if (pbi->mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
                {
                    dx = FourMVect[Block].x - pbi->mbi.NearestInterMVect.x;
                    dy = FourMVect[Block].y - pbi->mbi.NearestInterMVect.y;
                }

                cpi->MvBaselineDist[0][dx + 255]++;
                cpi->MvBaselineDist[1][dy + 255]++;
                ADD_MV_STATS(cpi, FourMVect[Block].x, FourMVect[Block].y);
                cpi->ModeMvCostEstimate += cpi->EstMvCostPtrX[dx] + cpi->EstMvCostPtrY[dy];
            }
        }

        cpi->FrameNewMvCounter += 4;
        cpi->FrameModeCounter += 4;
        if (MBrow >= cpi->FirstSixthBoundary && MBrow < cpi->LastSixthBoundary && BestError > MOTION_SCORE_ERROR &&
            2 * ThisIntraError < 5 * BestError)
            cpi->MotionScore++;
        break;

    case CODE_INTRA:
        SetMBMotionVectorsAndMode(cpi, FragsToCheck, BestMode, &ZeroMVect);
        if (MBrow >= cpi->FirstSixthBoundary && MBrow < cpi->LastSixthBoundary)
            cpi->MotionScore++;
        cpi->FrameModeCounter++;
        break;

    case CODE_INTER_PLUS_MV:
    case CODE_GOLDEN_MV:
        // A new vector: coded against the nearest one when that comes from an adjacent macroblock
        dx = MVect.x;
        dy = MVect.y;
        if (BestMode == CODE_INTER_PLUS_MV)
        {
            if (pbi->mbi.NearestMvIndex < MAX_NEAREST_ADJ_INDEX)
            {
                dx = MVect.x - pbi->mbi.NearestInterMVect.x;
                dy = MVect.y - pbi->mbi.NearestInterMVect.y;
            }
        }
        else if (pbi->mbi.NearestGMvIndex < MAX_NEAREST_ADJ_INDEX)
        {
            dy = MVect.y - pbi->mbi.NearestGoldMVect.y;
            dx = MVect.x - pbi->mbi.NearestGoldMVect.x;
        }

        SetMBMotionVectorsAndMode(cpi, FragsToCheck, BestMode, &MVect);
        if (MBrow >= cpi->FirstSixthBoundary && MBrow < cpi->LastSixthBoundary && BestError > MOTION_SCORE_ERROR &&
            2 * ThisIntraError < 5 * BestError)
            cpi->MotionScore++;

        cpi->MvBaselineDist[0][dx + 255]++;
        cpi->MvBaselineDist[1][dy + 255]++;
        cpi->FrameNewMvCounter++;
        cpi->FrameModeCounter++;
        cpi->ModeMvCostEstimate += cpi->EstMvCostPtrX[dx] + cpi->EstMvCostPtrY[dy];

        if (BestMode == CODE_INTER_PLUS_MV)
            ADD_MV_STATS(cpi, MVect.x, MVect.y);
        break;

    default:
        SetMBMotionVectorsAndMode(cpi, FragsToCheck, BestMode, &MVect);
        if (MBrow >= cpi->FirstSixthBoundary && MBrow < cpi->LastSixthBoundary && BestError > MOTION_SCORE_ERROR &&
            2 * ThisIntraError < 5 * BestError)
            cpi->MotionScore++;
        cpi->FrameModeCounter++;

        if (BestMode == CODE_INTER_NEAREST_MV || BestMode == CODE_INTER_NEAR_MV)
            ADD_MV_STATS(cpi, MVect.x, MVect.y);
        break;
    }

    cpi->ModeDist[BestMode]++;
    pbi->predictionMode[MBrow * pbi->MBCols + MBcol] = (char)BestMode;
    pbi->MBMotionVector[MBrow * pbi->MBCols + MBcol].x = pbi->FragInfo[FragsToCheck[3]].MVectorX;
    pbi->MBMotionVector[MBrow * pbi->MBCols + MBcol].y = pbi->FragInfo[FragsToCheck[3]].MVectorY;

    // Put back the block contexts the chosen mode's trial coding left (EncodeBlock_RD)
    if (cpi->RdOpt)
    {
        RESTORE_BLOCK_CONTEXT(cpi, BestMode, 0);
        RESTORE_BLOCK_CONTEXT(cpi, BestMode, 1);
        RESTORE_BLOCK_CONTEXT(cpi, BestMode, 2);
        RESTORE_BLOCK_CONTEXT(cpi, BestMode, 3);
        RESTORE_BLOCK_CONTEXT(cpi, BestMode, 4);
        RESTORE_BLOCK_CONTEXT(cpi, BestMode, 5);
    }
}

/**
  \brief The mode decision of an inter frame: sets the error and vector cost weights for the quantizer and the
         last frame's new vector usage, the search thresholds and functions for the speed setting, clears the
         frame's mode and vector statistics, then picks every macroblock's mode (PickMacroBlockMode).
  \param cpi         The encoder instance.
  \param InterError  The frame's inter error.
  \param IntraError  The frame's intra error.
  \return            0.
*/
// 0x83CEB4E8
unsigned int PickModes(CP_INSTANCE *cpi, UINT32 *InterError, UINT32 *IntraError)
{
    UINT32 MBrow;
    UINT32 MBcol;
    UINT32 i;
    UINT32 Sum;
    UINT32 Threshold;
    UINT8 QIndex;
    int InterlacedMBs = 0;

    // The vector cost correction follows how many macroblocks of the last frame coded a new vector
    if (cpi->FrameModeCounter)
    {
        cpi->LastFrameNewMvUsage = 10 * cpi->FrameNewMvCounter / cpi->FrameModeCounter;
        cpi->MvEpbCorrection = MvEpbCorrectionTable[cpi->LastFrameNewMvUsage];
    }
    else
    {
        cpi->MvEpbCorrection = 650;
        cpi->LastFrameNewMvUsage = 0;
    }

    cpi->FrameModeCounter = 0;
    cpi->FrameNewMvCounter = 0;
    cpi->bc.MeasureCost = 1;
    QIndex = (UINT8)cpi->pb.quantizer->FrameQIndex;

    memset(cpi->MvBaselineDist, 0, sizeof(cpi->MvBaselineDist));
    memset(cpi->MBModeCount, 0, sizeof(cpi->MBModeCount));
    memset(cpi->CountModeSameAsLast, 0, sizeof(cpi->CountModeSameAsLast));
    memset(cpi->CountModeDiffFrLast, 0, sizeof(cpi->CountModeDiffFrLast));
    memset(cpi->BModeCount, 0, sizeof(cpi->BModeCount));
    memset(cpi->ModeDist, 0, sizeof(cpi->ModeDist));
    memset(&cpi->FrameMvStats, 0, sizeof(cpi->FrameMvStats));
    cpi->ModeMvCostEstimate = 0;

    cpi->ErrorPerBit = ErrorPerBitTable[QIndex];
    if (cpi->ErrorPerBit < 1)
        cpi->ErrorPerBit = 1;
    cpi->MVErrorPerBit = (ErrorPerBitTable[QIndex] << 8) / cpi->MvEpbCorrection;

    *InterError = 0;
    *IntraError = 0;

    cpi->InterTripOutThresh = 5000 << 12;
    cpi->MotionScore = 0;
    cpi->MBCodingMode = CODE_INTER_NO_MV;
    cpi->IntraThresh = IntraThreshTable[QIndex] << 12;

    // Search thresholds and functions per speed setting
    switch (cpi->QuickCompress)
    {
    case 0:
        cpi->MinErrorForMacroBlockMVSearch = 0;
        cpi->MinErrorForGoldenMVSearch = 0;
        cpi->ExhaustiveSearchThresh = 0;
        cpi->MinErrorForBlockMVSearch = 0;
        break;

    case 1:
        cpi->MinErrorForMacroBlockMVSearch = 25 << 12;
        cpi->MinErrorForGoldenMVSearch = 40 << 12;
        cpi->ExhaustiveSearchThresh = 1000 << 12;
        cpi->MinErrorForBlockMVSearch = 50 << 12;
        break;

    case 2:
        cpi->MinErrorForMacroBlockMVSearch = 25 << 12;
        cpi->MinErrorForGoldenMVSearch = 40 << 12;
        cpi->ExhaustiveSearchThresh = 1000 << 12;
        cpi->MinErrorForBlockMVSearch = 50 << 12;
        cpi->FindMvViaSearch = FindMvVia3StepSearch;
        cpi->FindBestHalfPixelMv = FindBestFractionalPixelStep;
        cpi->FindBestQuarterPixelMv = FindBestFractionalPixelStep;

        if (cpi->Speed >= 1)
            cpi->FindMvViaSearch = FindMvViaDiamondSearch;
        if (cpi->Speed >= 2)
            cpi->FindBestQuarterPixelMv = SkipFractionalPixelStep;
        if (cpi->Speed >= 3)
            cpi->MinErrorForGoldenMVSearch = LARGE_ERROR;
        if (cpi->Speed >= 4)
            cpi->MinErrorForBlockMVSearch = LARGE_ERROR;
        if (cpi->Speed >= 14)
            cpi->FindBestHalfPixelMv = SkipFractionalPixelStep;

        // From speed 5 on the vector search thresholds skip the macroblocks with the lowest errors of the last
        // frame: (Speed - 5) tenths of them. Binary bug, kept: the macroblock count takes a border of 2 instead of
        // BORDER_MBS.
        if (cpi->Speed >= 5)
        {
            Sum = 0;
            Threshold = (cpi->pb.MBCols - 4) * (cpi->pb.MBRows - 4) * (cpi->Speed - 5);
            for (i = 0; i < ERROR_BINS; i++)
            {
                Sum += cpi->ErrorBins[i];
                if (10 * Sum > Threshold)
                    break;
            }

            cpi->MinErrorForMacroBlockMVSearch = (i + 1) << 17;
            cpi->ExhaustiveSearchThresh = (i + 1) << 23;
        }

        if (cpi->Speed >= 12)
            cpi->ExhaustiveSearchThresh = LARGE_ERROR;

        memset(cpi->ErrorBins, 0, sizeof(cpi->ErrorBins));
        break;

    case 3:
        cpi->RdOpt = 2;
        cpi->MinErrorForMacroBlockMVSearch = 25 << 12;
        cpi->MinErrorForGoldenMVSearch = 40 << 12;
        cpi->ExhaustiveSearchThresh = 1000 << 12;
        cpi->MinErrorForBlockMVSearch = 50 << 12;
        break;
    }

    // Luma: vectors in quarter pixels
    cpi->pb.mbi.FrameReconStride = cpi->pb.Configuration.YStride;
    cpi->pb.mbi.FrameSourceStride = cpi->pb.Configuration.VideoFrameWidth;
    cpi->pb.mbi.MvShift = 2;
    cpi->pb.mbi.Plane = 0;
    cpi->pb.mbi.MvModMask = 3;
    cpi->MinImprovementForFourMV = FourMvThreshTable[QIndex] << 12;

    // The motion score counts the macroblocks between the first and the last sixth of the rows
    cpi->FirstSixthBoundary = (cpi->pb.MBRows - 2 * BORDER_MBS) / 6 + 2;
    cpi->LastSixthBoundary = 5 * (cpi->pb.MBRows - 2 * BORDER_MBS) / 6 + 2;

    if (cpi->RdOpt)
        VP6_ResetAboveContext(&cpi->pb);

    for (MBrow = BORDER_MBS; MBrow < cpi->pb.MBRows - BORDER_MBS; MBrow++)
    {
        if (cpi->RdOpt)
            VP6_ResetLeftContext(&cpi->pb);

        for (MBcol = BORDER_MBS; MBcol < cpi->pb.MBCols - BORDER_MBS; MBcol++)
        {
            PickMacroBlockMode(cpi, MBrow, MBcol, InterError, IntraError);
            if (cpi->pb.MBInterlaced[MBrow * cpi->pb.MBCols + MBcol])
                InterlacedMBs++;
        }
    }

    cpi->pb.probInterlaced = 255 - 254 * InterlacedMBs /
                             ((cpi->pb.MBCols - 2 * BORDER_MBS) * (cpi->pb.MBRows - 2 * BORDER_MBS));

    ClearSysState();

    return 0;
}
