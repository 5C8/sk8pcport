// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's per-macroblock path: prediction and subtraction of a block, DC prediction, forward transform,
/// quantization and tokenization of a block, its reconstruction into the encoder's copy of the decoded frame, and the
/// loop over the macroblocks of a frame.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names are
/// Skate 2's). It includes the decoder's recon.inl: the binary emits the encoder's own out-of-line copy of
/// VP6_PredictFilteredBlock (0x83CF2C38, map `f i`, plain buffer) first, and EncodeBlock inlines VP6_ReconstructBlock;
/// the Xenon filter and reconstruction helpers are the decoder's out-of-line copies (criticalpath.obj).

#include <string.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/decodemode.h"
#include "../../decode/cmn/decodemv.h"
#include "../../decode/cmn/recon.inl"

/// FrameType of a key frame.
#define BASE_FRAME              0

/**
  \brief Forms the prediction of a block for its macroblock's mode and subtracts it from the source block, leaving
         the difference in DCTDataBuffer: the filtered motion-compensated prediction, the last or golden frame
         unmoved, or 128 for intra blocks.
  \param cpi    The encoder instance (the current macroblock).
  \param bp     Which block of the macroblock.
  \param MBrow  Macroblock row (unused).
  \param MBcol  Macroblock column (unused).
*/
// 0x83CF2DD8
void PredictBlock(CP_INSTANCE *cpi, BLOCK_POSITION bp, UINT32 MBrow, UINT32 MBcol)
{
    PB_INSTANCE *pbi = &cpi->pb;

    if (VP6_ModeUsesMC[pbi->mbi.Mode])
    {
        VP6_PredictFilteredBlock(pbi, cpi->DCTDataBuffer, bp);
        SubtractBlock(cpi->yuv1ptr + pbi->mbi.Source, cpi->DCTDataBuffer, pbi->mbi.CurrentSourceStride);
    }
    else if (pbi->mbi.Mode == CODE_INTER_NO_MV)
    {
        Sub8(cpi->yuv1ptr + pbi->mbi.Source, pbi->LastFrameRecon + pbi->mbi.Recon, cpi->DCTDataBuffer, 0, 0,
             pbi->mbi.CurrentSourceStride, pbi->mbi.CurrentReconStride);
    }
    else if (pbi->mbi.Mode == CODE_USING_GOLDEN)
    {
        Sub8(cpi->yuv1ptr + pbi->mbi.Source, pbi->GoldenFrame + pbi->mbi.Recon, cpi->DCTDataBuffer, 0, 0,
             pbi->mbi.CurrentSourceStride, pbi->mbi.CurrentReconStride);
    }
    else if (pbi->mbi.Mode == CODE_INTRA)
    {
        Sub8_128(cpi->yuv1ptr + pbi->mbi.Source, cpi->DCTDataBuffer, 0, 0, pbi->mbi.CurrentSourceStride);
    }
}

/**
  \brief Subtracts the predicted DC value from a block's transformed DC coefficient (the encoder's side of
         VP6_PredictDC): the average of the left and above neighbors predicted from the same reference frame, the
         one that is, or else the frame's last DC value; scaled by the DC dequantization factor.
  \param cpi     The encoder instance (the current macroblock's mode, DCT_codes).
  \param bp      Which block of the macroblock.
  \param LastDC  The plane's last DC value per reference frame.
  \param Above   The block's above context.
  \param Left    The block's left context.
*/
// 0x83CF3080
void PredictDCE(CP_INSTANCE *cpi, BLOCK_POSITION bp, INT16 *LastDC, BLOCK_CONTEXT *Above, BLOCK_CONTEXT *Left)
{
    UINT8 Frame = (UINT8)VP6_Mode2Frame[cpi->pb.mbi.Mode];
    UINT8 Count = 0;
    INT32 Avg = 0;

    if (Frame == Left->Frame)
    {
        Count = 1;
        Avg = Left->Dc;
    }

    if (Frame == Above->Frame)
    {
        Avg += Above->Dc;
        Count++;
    }

    if (Count == 0)
        Avg = LastDC[Frame];
    else if (Count == 2)
        Avg = (Avg + ((Avg & 0x8000) != 0)) >> 1;   // halves the 16-bit sum, rounding toward zero

    cpi->DCT_codes[0] -= cpi->pb.quantizer->dequant_coeffs[VP6_QTableSelect[bp]][0] * Avg;
}

/**
  \brief Codes one block: prediction and difference, forward DCT, DC prediction, quantization and tokenization,
         then decodes it back (DC prediction, dequantization and inverse DCT, reconstruction) into the current
         frame, and updates the block contexts.
  \param cpi    The encoder instance (the current macroblock).
  \param MBrow  Macroblock row.
  \param MBcol  Macroblock column.
  \param bp     Which block of the macroblock.
  \param Block  The block's fragment index (unused).
*/
// 0x83CF3150
void EncodeBlock(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol, BLOCK_POSITION bp, UINT32 Block)
{
    PB_INSTANCE *pbi = &cpi->pb;

    PredictBlock(cpi, bp, MBrow, MBcol);
    fdct_short(cpi->DCTDataBuffer, cpi->DCT_codes);
    PredictDCE(cpi, bp, pbi->mbi.LastDc, pbi->mbi.Above, pbi->mbi.Left);
    VP6_quantize(pbi->quantizer, cpi->DCT_codes, pbi->mbi.Coeffs[bp], (UINT8)bp);

    pbi->FragCoefEOB = (UINT8)TokenizeFrag(cpi, pbi->mbi.Coeffs[bp], pbi->mbi.Plane != 0, pbi->mbi.Above,
                                           pbi->mbi.Left);

    // Decode the block back as the decoder will see it.
    VP6_PredictDC(pbi, bp, pbi->mbi.LastDc, pbi->mbi.Above, pbi->mbi.Left);
    pbi->idct[pbi->FragCoefEOB](pbi->mbi.Coeffs[bp], pbi->quantizer->dequant_coeffs[VP6_QTableSelect[bp]],
                                pbi->ReconDataBuffer);
    VP6_ReconstructBlock(pbi, bp);

    pbi->CodedBlockIndex++;
    VP6_UpdateContextA(pbi, pbi->mbi.Above, bp);
    VP6_UpdateContext(pbi, pbi->mbi.Left, bp);
}

/**
  \brief Codes one macroblock: takes its interlace flag and its blocks' modes and motion vectors from the mode
         decision (MBInterlaced, FragInfo), then codes its four luma and two chroma blocks, setting up for each the
         contexts, source and reconstruction positions and vector precision.
  \param cpi    The encoder instance.
  \param MBrow  Macroblock row (border included).
  \param MBcol  Macroblock column (border included).
*/
// 0x83CF3548
void EncodeMacroBlock(CP_INSTANCE *cpi, UINT32 MBrow, UINT32 MBcol)
{
    PB_INSTANCE *pbi = &cpi->pb;
    UINT32 SourcePointer;
    UINT32 ReconPointer;
    UINT32 NextBlock;
    UINT32 StrideMultiplier;
    UINT32 Blocks[6];
    int i;

    // Fragment indices of the six blocks (the fragment grid has no border).
    Blocks[0] = 2 * (pbi->HFragments * (MBrow - BORDER_MBS) + MBcol - BORDER_MBS);
    Blocks[1] = Blocks[0] + 1;
    Blocks[2] = Blocks[0] + pbi->HFragments;
    Blocks[3] = Blocks[2] + 1;
    Blocks[4] = pbi->YPlaneFragments + (pbi->HFragments >> 1) * (MBrow - BORDER_MBS) + MBcol - BORDER_MBS;
    Blocks[5] = pbi->UVPlaneFragments + Blocks[4];

    pbi->mbi.Interlaced = pbi->MBInterlaced[MBrow * pbi->MBCols + MBcol];

    // An interlaced macroblock's blocks take every other row: the strides double and the bottom blocks start one row
    // down instead of eight.
    if (pbi->mbi.Interlaced)
    {
        NextBlock = 1;
        StrideMultiplier = 2;
    }
    else
    {
        NextBlock = 8;
        StrideMultiplier = 1;
    }

    // Each block's mode and motion vector from the mode decision (the macroblock's mode ends up as the last
    // block's).
    pbi->mbi.Mode = (CODING_MODE)-1;
    for (i = 0; i < 6; i++)
    {
        pbi->mbi.Mode = (CODING_MODE)pbi->FragInfo[Blocks[i]].FragCodingMode;
        pbi->mbi.Mv[i].x = pbi->FragInfo[Blocks[i]].MVectorX;
        pbi->mbi.Mv[i].y = pbi->FragInfo[Blocks[i]].MVectorY;
    }

    // Luma: 16x16 pixels, vectors in quarter pixels. The source frame has no border, the reconstruction has one.
    pbi->mbi.Plane = 0;
    pbi->mbi.SourceY = MBrow * 16;
    pbi->mbi.LastDc = pbi->fc.LastDcY;
    pbi->mbi.MvShift = 2;
    pbi->mbi.CurrentSourceStride = pbi->Configuration.VideoFrameWidth * StrideMultiplier;
    pbi->mbi.FrameReconStride = pbi->Configuration.YStride;
    pbi->mbi.MvModMask = 3;
    pbi->mbi.SourceX = MBcol * 16;
    pbi->mbi.FrameSourceStride = pbi->Configuration.VideoFrameWidth;
    pbi->mbi.Left = &pbi->fc.LeftY[0];
    pbi->mbi.CurrentReconStride = pbi->Configuration.YStride * StrideMultiplier;
    ReconPointer = pbi->Configuration.YStride * MBrow * 16 + pbi->ReconYDataOffset + MBcol * 16;
    pbi->mbi.Recon = ReconPointer;
    SourcePointer = (MBrow * 16 - BORDER_MBS * 16) * pbi->Configuration.VideoFrameWidth + pbi->YDataOffset +
                    MBcol * 16 - BORDER_MBS * 16;
    pbi->mbi.Source = SourcePointer;
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2];
    EncodeBlock(cpi, MBrow, MBcol, TOP_LEFT_Y_BLOCK, Blocks[0]);

    pbi->mbi.Left = &pbi->fc.LeftY[0];
    pbi->mbi.Recon += 8;
    pbi->mbi.Source += 8;
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
    pbi->mbi.SourceX += 8;
    EncodeBlock(cpi, MBrow, MBcol, TOP_RIGHT_Y_BLOCK, Blocks[1]);

    pbi->mbi.Left = &pbi->fc.LeftY[1];
    pbi->mbi.Recon = ReconPointer + NextBlock * pbi->Configuration.YStride;
    pbi->mbi.Source = SourcePointer + NextBlock * pbi->Configuration.VideoFrameWidth;
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2];
    pbi->mbi.SourceX -= 8;
    pbi->mbi.SourceY += NextBlock;
    EncodeBlock(cpi, MBrow, MBcol, BOTTOM_LEFT_Y_BLOCK, Blocks[2]);

    pbi->mbi.Left = &pbi->fc.LeftY[1];
    pbi->mbi.Source += 8;
    pbi->mbi.Recon += 8;
    pbi->mbi.Above = &pbi->fc.AboveY[MBcol * 2 + 1];
    pbi->mbi.SourceX += 8;
    EncodeBlock(cpi, MBrow, MBcol, BOTTOM_RIGHT_Y_BLOCK, Blocks[3]);

    // Chroma: 8x8 pixels, vectors in eighth pixels.
    pbi->mbi.SourceY = MBrow * 8;
    pbi->mbi.Left = &pbi->fc.LeftU;
    pbi->mbi.MvShift = 3;
    pbi->mbi.FrameSourceStride = pbi->Configuration.VideoFrameWidth >> 1;
    pbi->mbi.Above = &pbi->fc.AboveU[MBcol];
    pbi->mbi.FrameReconStride = pbi->Configuration.UVStride;
    pbi->mbi.MvModMask = 7;
    pbi->mbi.Plane = 1;
    pbi->mbi.LastDc = pbi->fc.LastDcU;
    pbi->mbi.SourceX = MBcol * 8;
    pbi->mbi.CurrentSourceStride = pbi->Configuration.VideoFrameWidth >> 1;
    pbi->mbi.CurrentReconStride = pbi->Configuration.UVStride;
    pbi->mbi.Source = (pbi->mbi.SourceY - BORDER_MBS * 8) * pbi->mbi.CurrentSourceStride + pbi->UDataOffset +
                      pbi->mbi.SourceX - BORDER_MBS * 8;
    pbi->mbi.Recon = pbi->mbi.SourceY * pbi->mbi.CurrentReconStride + pbi->ReconUDataOffset + pbi->mbi.SourceX;
    EncodeBlock(cpi, MBrow, MBcol, U_BLOCK, Blocks[4]);

    pbi->mbi.LastDc = pbi->fc.LastDcV;
    pbi->mbi.Left = &pbi->fc.LeftV;
    pbi->mbi.Above = &pbi->fc.AboveV[MBcol];
    pbi->mbi.Plane = 2;
    pbi->mbi.Source = (pbi->mbi.SourceY - BORDER_MBS * 8) * pbi->mbi.CurrentSourceStride + pbi->VDataOffset +
                      pbi->mbi.SourceX - BORDER_MBS * 8;
    pbi->mbi.Recon = pbi->mbi.SourceY * pbi->mbi.CurrentReconStride + pbi->ReconVDataOffset + pbi->mbi.SourceX;
    EncodeBlock(cpi, MBrow, MBcol, V_BLOCK, Blocks[5]);
}

/**
  \brief Codes the macroblocks of a frame: resets the token run state and, on a key frame, the mode and motion
         vector probabilities and mode costs; codes every macroblock inside the border, row by row; then closes
         the open DC and first-AC zero runs by storing their lengths in the tokens that started them.
  \param cpi  The encoder instance.
*/
// 0x83CF3A18
void EncodeFrameMbs(CP_INSTANCE *cpi)
{
    PB_INSTANCE *pbi = &cpi->pb;
    UINT32 MBrow;
    UINT32 MBcol;
    UINT32 MBRows = pbi->MBRows;
    UINT32 MBCols = pbi->MBCols;

    cpi->CurrentDcZeroRun[0] = 0;
    cpi->CurrentDcZeroRun[1] = 0;
    cpi->DcZeroRunStartPtr[0] = 0;
    cpi->DcZeroRunStartPtr[1] = 0;
    cpi->CurrentAc1EobRun[0] = 0;
    cpi->CurrentAc1EobRun[1] = 0;
    cpi->Ac1EobRunStartPtr[0] = 0;
    cpi->Ac1EobRunStartPtr[1] = 0;

    if (pbi->FrameType == BASE_FRAME)
    {
        // Key frame: default mode and motion vector probabilities.
        memcpy(pbi->IsMvShortProb, DefaultIsShortProbs, sizeof(pbi->IsMvShortProb));
        memcpy(pbi->MvShortProbs, DefaultMvShortProbs, sizeof(pbi->MvShortProbs));
        memcpy(pbi->MvSignProbs, DefaultSignProbs, sizeof(pbi->MvSignProbs));
        memcpy(pbi->MvSizeProbs, DefaultMvLongProbs, sizeof(pbi->MvSizeProbs));
        memcpy(pbi->probXmitted, VP6_BaselineXmittedProbs, sizeof(pbi->probXmitted));
        memset(pbi->MBModeProb, 128, sizeof(pbi->MBModeProb));
        memset(pbi->BModeProb, 128, sizeof(pbi->BModeProb));
        memset(pbi->probModeSame, 128, sizeof(pbi->probModeSame));
        memset(pbi->probMode, 128, sizeof(pbi->probMode));
        memset(pbi->predictionMode, 1, pbi->MacroBlocks);

        memset(cpi->MBModeCostNoNearest, 0, sizeof(cpi->MBModeCostNoNearest));
        memset(cpi->MBModeCostNoNear, 0, sizeof(cpi->MBModeCostNoNear));
        memset(cpi->MBModeCostBoth, 0, sizeof(cpi->MBModeCostBoth));
        memset(cpi->BModeCost, 0, sizeof(cpi->BModeCost));
    }
    else
    {
        pbi->LastMode = CODE_INTER_NO_MV;
    }

    VP6_ResetAboveContext(pbi);

    for (MBrow = BORDER_MBS; MBrow < MBRows - BORDER_MBS; MBrow++)
    {
        VP6_ResetLeftContext(pbi);

        for (MBcol = BORDER_MBS; MBcol < MBCols - BORDER_MBS; MBcol++)
            EncodeMacroBlock(cpi, MBrow, MBcol);
    }

    if (cpi->CurrentDcZeroRun[0] > 0)
    {
        cpi->DcZeroRunStartPtr[0]->Extra = cpi->CurrentDcZeroRun[0];
        cpi->CurrentDcZeroRun[0] = 0;
    }

    if (cpi->CurrentDcZeroRun[1] > 0)
    {
        cpi->DcZeroRunStartPtr[1]->Extra = cpi->CurrentDcZeroRun[1];
        cpi->CurrentDcZeroRun[1] = 0;
    }

    if (cpi->CurrentAc1EobRun[0] > 0)
    {
        cpi->Ac1EobRunStartPtr[0]->Extra = cpi->CurrentAc1EobRun[0];
        cpi->CurrentAc1EobRun[0] = 0;
    }

    if (cpi->CurrentAc1EobRun[1] > 0)
    {
        cpi->Ac1EobRunStartPtr[1]->Extra = cpi->CurrentAc1EobRun[1];
        cpi->CurrentAc1EobRun[1] = 0;
    }
}
