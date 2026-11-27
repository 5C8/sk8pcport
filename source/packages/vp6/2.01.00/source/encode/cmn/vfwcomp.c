// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's frame level: the PSNR of the reconstructed frame, the key frame context and spatial resampling,
/// the scan order prediction, and the coding of a first, key or inter frame (rate targets from the buffer model,
/// golden frame decisions, automatic key frames and dropped frames).
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names and
/// the static tables' names are Skate 2's; local names and constants are reconstructions).

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/misc_common.h"
#include "../../decode/cmn/quantize.h"
#include "../../decode/cmn/vputil_if.h"

/// FrameType of a key frame and of an inter frame.
#define BASE_FRAME              0
#define NORMAL_FRAME            1

/// The PSNR of a perfect (or almost perfect) reconstruction.
#define MAX_PSNR                60.0

/// Border of the reconstruction buffers: luma and chroma pixels on each side.
#define Y_BORDER                48
#define UV_BORDER               24

/// Frames at least this wide may update the scan order from the coefficient statistics.
#define LARGE_FRAME_WIDTH       480

/// Key frames whose sizes and distances the key frame context averages.
#define KEY_FRAME_CONTEXT       5

/// The largest spatial resampling step (SizeStep).
#define MAX_SIZE_STEP           5

/// Golden frames are only considered below this quantizer index.
#define GF_MAX_Q_INDEX          60

/// Last band of each of the 16 scan order bands (coefficient positions in probability order).
static const unsigned char EndpointLookup[16] = { 1, 4, 10, 12, 15, 19, 21, 26, 28, 34, 36, 42, 48, 53, 57, 63 };

/// Weights of the key frame context, oldest key frame first (the binary folds them into AdjustKeyFrameContext).
static const unsigned int PriorKeyFrameWeight[KEY_FRAME_CONTEXT] = { 1, 2, 3, 4, 5 };

/// Golden frame boost (percent of a frame) by quantizer index.
static const unsigned int GfuDataRateBoost[64] =
{
    1150, 1150, 1150, 1150, 1200, 1200, 1200, 1200, 1250, 1250, 1250, 1250, 1350, 1350, 1350, 1350,
    1250, 1250, 1250, 1250, 1100, 1100, 1050, 1050, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000,
     950,  950,  950,  950,  950,  950,  950,  950,  900,  900,  900,  900,  900,  900,  850,  850,
     800,  800,  750,  600,  500,  400,  350,  300,  250,  200,  150,  125,  100,   75,   50,    0
};

/// Correction of the golden frame boost (percent) by motion complexity (GfuMotionComplexity).
static const unsigned int GfuMotionCorrection[32] =
{
    100, 95, 90, 85, 80, 75, 70, 65, 60, 55, 50, 45, 40, 35, 30, 25,
     20, 15, 10,  5,  5,  4,  4,  3,  3,  2,  2,  1,  1,  0,  0,  0
};

/// Correction of the golden frame boost (128ths) by how much the last golden frame was used (GfUsage / 8).
static const unsigned int GfUsageCorrection[16] = { 8, 16, 32, 64, 80, 96, 112, 120, 128, 128, 128, 128, 128, 128, 128, 128 };

/// Frames dropped by the rate control (counted, never read).
static unsigned int TotDropFrameCount;

/**
  \brief The PSNR of a plane (or frame) from its sum of squared errors (255 peak), at most MAX_PSNR.
  \param Samples  The samples (pixels) of the plane.
  \param Sse      Their sum of squared errors.
  \return         The PSNR in dB.
*/
static double SseToPsnr(UINT32 Samples, double Sse)
{
    double Psnr;

    if (Sse > 0.0)
        Psnr = 10.0 * log10((Samples * 255.0 * 255.0) / Sse);
    else
        Psnr = MAX_PSNR;

    if (Psnr > MAX_PSNR)
        Psnr = MAX_PSNR;

    return Psnr;
}

/// Adds a PSNR to the running total, minimum and maximum of a plane.
#define ACCUMULATE_PSNR(Psnr, Tot, Min, Max)    \
    (Tot) += (Psnr);                            \
    if ((Psnr) < (Min))                         \
        (Min) = (Psnr);                         \
    if ((Psnr) > (Max))                         \
        (Max) = (Psnr)

/**
  \brief Measures the PSNR of the reconstructed frame against its source, per plane and for the whole frame, and
         adds them to the running totals, minimums and maximums.
  \param cpi  The encoder instance.
  \return     The PSNR of the whole frame.
*/
// 0x83CE4F70
double CalcPSNR(CP_INSTANCE *cpi)
{
    UINT32 i;
    UINT32 j;
    int Sse;
    int TotalSse = 0;
    int Diff;
    double Psnr;
    UINT32 Width;
    UINT32 Height;
    UINT8 *Source;
    UINT8 *Recon;
    UINT8 *SrcPtr;
    UINT8 *ReconPtr;
    int ReconStride;

    Sse = 0;
    ClearSysState();

    // The source the encoder coded (the pre-processed copy when the pre-processor runs).
    if (cpi->PreProcFilterLevel == 0)
        Source = cpi->yuv1ptr;
    else
        Source = cpi->yuv0ptr;
    Recon = cpi->pb.LastFrameRecon;

    // Y
    ReconStride = cpi->pb.Configuration.YStride;
    SrcPtr = &Source[cpi->pb.YDataOffset];
    Width = cpi->pb.Configuration.VideoFrameWidth;
    Height = cpi->pb.Configuration.VideoFrameHeight;
    ReconPtr = &Recon[cpi->pb.ReconYDataOffset + Y_BORDER * (ReconStride + 1)];
    for (i = 0; i < Height; i++)
    {
        for (j = 0; j < Width; j++)
        {
            Diff = SrcPtr[j] - ReconPtr[j];
            Sse += Diff * Diff;
            TotalSse += Diff * Diff;
        }
        SrcPtr += Width;
        ReconPtr += ReconStride;
    }
    Psnr = SseToPsnr(cpi->pb.YPlaneSize, Sse);
    ACCUMULATE_PSNR(Psnr, cpi->TotYPsnr, cpi->MinYPsnr, cpi->MaxYPsnr);

    // U
    Sse = 0;
    ReconStride = cpi->pb.Configuration.UVStride;
    Height = cpi->pb.Configuration.VideoFrameHeight >> 1;
    SrcPtr = &Source[cpi->pb.UDataOffset];
    Width = cpi->pb.Configuration.VideoFrameWidth >> 1;
    ReconPtr = &Recon[cpi->pb.ReconUDataOffset + UV_BORDER * (ReconStride + 1)];
    for (i = 0; i < Height; i++)
    {
        for (j = 0; j < Width; j++)
        {
            Diff = SrcPtr[j] - ReconPtr[j];
            Sse += Diff * Diff;
            TotalSse += Diff * Diff;
        }
        SrcPtr += Width;
        ReconPtr += ReconStride;
    }
    Psnr = SseToPsnr(cpi->pb.UVPlaneSize, Sse);
    ACCUMULATE_PSNR(Psnr, cpi->TotUPsnr, cpi->MinUPsnr, cpi->MaxUPsnr);

    // V
    Sse = 0;
    ReconStride = cpi->pb.Configuration.UVStride;
    Height = cpi->pb.Configuration.VideoFrameHeight >> 1;
    SrcPtr = &Source[cpi->pb.VDataOffset];
    Width = cpi->pb.Configuration.VideoFrameWidth >> 1;
    ReconPtr = &Recon[cpi->pb.ReconVDataOffset + UV_BORDER * (ReconStride + 1)];
    for (i = 0; i < Height; i++)
    {
        for (j = 0; j < Width; j++)
        {
            Diff = SrcPtr[j] - ReconPtr[j];
            Sse += Diff * Diff;
            TotalSse += Diff * Diff;
        }
        SrcPtr += Width;
        ReconPtr += ReconStride;
    }
    Psnr = SseToPsnr(cpi->pb.UVPlaneSize, Sse);
    ACCUMULATE_PSNR(Psnr, cpi->TotVPsnr, cpi->MinVPsnr, cpi->MaxVPsnr);

    // The whole frame
    Psnr = SseToPsnr(cpi->pb.YPlaneSize + 2 * cpi->pb.UVPlaneSize, TotalSse);
    ACCUMULATE_PSNR(Psnr, cpi->TotPsnr, cpi->MinPsnr, cpi->MaxPsnr);

    return Psnr;
}

/**
  \brief Makes the next frame a key frame.
  \param cpi  The encoder instance.
*/
// 0x83CE5398
void SetupKeyFrame(CP_INSTANCE *cpi)
{
    VP6_SetFrameType(&cpi->pb, BASE_FRAME);
}

/**
  \brief After a key frame: adds it to the key frame context (the sizes and distances of the last five key frames)
         and derives the inter frame target from the weighted average key frame size and rate.
  \param cpi  The encoder instance.
*/
// 0x83CE53A0
void AdjustKeyFrameContext(CP_INSTANCE *cpi)
{
    UINT32 i;
    UINT32 AvKeyFrameBits = 0;
    UINT32 AvKeyFrameFrequency = 0;
    UINT32 TotalWeight = 0;
    UINT32 AvKeyFramesPerSecond;

    cpi->TotKeyFrameBytes += cpi->ThisFrameSize / 8;

    for (i = 0; i < KEY_FRAME_CONTEXT; i++)
    {
        if (i < KEY_FRAME_CONTEXT - 1)
        {
            // Shift the older key frames down.
            cpi->PriorKeyFrameSize[i] = cpi->PriorKeyFrameSize[i + 1];
            cpi->PriorKeyFrameDistance[i] = cpi->PriorKeyFrameDistance[i + 1];
        }
        else
        {
            // The newest key frame: this one.
            cpi->PriorKeyFrameSize[KEY_FRAME_CONTEXT - 1] = cpi->ThisFrameSize;
            cpi->PriorKeyFrameDistance[KEY_FRAME_CONTEXT - 1] = cpi->LastKeyFrame;
        }
        AvKeyFrameBits += PriorKeyFrameWeight[i] * cpi->PriorKeyFrameSize[i];
        AvKeyFrameFrequency += PriorKeyFrameWeight[i] * cpi->PriorKeyFrameDistance[i];
        TotalWeight += PriorKeyFrameWeight[i];
    }
    AvKeyFrameBits /= TotalWeight;
    AvKeyFrameFrequency /= TotalWeight;

    // The bits per inter frame that the key frames (at their average size and rate) leave of the bandwidth; the
    // rates are in hundredths.
    AvKeyFramesPerSecond = 100 * cpi->Configuration.OutputFrameRate / AvKeyFrameFrequency;
    if (100 * cpi->Configuration.TargetBandwidth > AvKeyFramesPerSecond * AvKeyFrameBits &&
        100 * cpi->Configuration.OutputFrameRate - AvKeyFramesPerSecond != 0)
    {
        cpi->InterFrameTarget = (100 * cpi->Configuration.TargetBandwidth - AvKeyFramesPerSecond * AvKeyFrameBits) /
                                (100 * cpi->Configuration.OutputFrameRate - AvKeyFramesPerSecond);
    }
    else
    {
        cpi->InterFrameTarget = 1;
    }

    // At least a third of the frame's share of the bandwidth.
    if (cpi->InterFrameTarget < cpi->PerFrameBandwidth / 3)
        cpi->InterFrameTarget = cpi->PerFrameBandwidth / 3;

    cpi->LastKeyFrame = 1;
    cpi->LastKeyFrameSize = cpi->ThisFrameSize;
}

/**
  \brief Scales the coded frame size to a ratio of the input size (rounded up to whole macroblocks), resizes the
         encoder and the source to it, and scales the key frame target by the change in size.
  \param cpi     The encoder instance.
  \param hscale  Horizontal ratio: the width is multiplied by hratio / hscale.
  \param hratio  See hscale.
  \param vscale  Vertical ratio: the height is multiplied by vratio / vscale.
  \param vratio  See vscale.
*/
// 0x83CE5518
void ResizeFrameTo(CP_INSTANCE *cpi, int hscale, int hratio, int vscale, int vratio)
{
    int Width = cpi->YuvInputData.YWidth;
    int Height = cpi->YuvInputData.YHeight;
    int NewWidth;
    int NewHeight;

    NewWidth = ((Width * hratio + hscale - 1) / hscale + 15) / 16 * 16;
    NewHeight = ((Height * vratio + vscale - 1) / vscale + 15) / 16 * 16;

    cpi->InputConfig.YWidth = NewWidth;
    cpi->InputConfig.YStride = NewWidth;
    cpi->InputConfig.YHeight = NewHeight;
    cpi->InputConfig.UVWidth = NewWidth / 2;
    cpi->InputConfig.UVStride = NewWidth / 2;
    cpi->InputConfig.UVHeight = NewHeight / 2;

    ChangeEncoderSize(cpi, NewWidth, NewHeight);
    CopyOrResize(cpi, 1);

    cpi->KeyFrameDataTarget = cpi->KeyFrameDataTargetOrig * (NewWidth + NewHeight) / (Width + Height);
    if (cpi->KeyFrameDataTarget > (int)cpi->Configuration.TargetBandwidth / 2)
        cpi->KeyFrameDataTarget = (int)cpi->Configuration.TargetBandwidth / 2;
}

/**
  \brief Resizes the coded frame for the current spatial resampling step (or the forced internal size). Interlaced
         frames are scaled less vertically (fields).
  \param cpi  The encoder instance.
*/
// 0x83CE5628
void ResizeFrame(CP_INSTANCE *cpi)
{
    int hscale = 1;
    int hratio = 1;
    int vscale = 1;
    int vratio = 1;

    if (cpi->ForceInternalSize)
    {
        ResizeFrameTo(cpi, cpi->ForceHScale, cpi->ForceHRatio, cpi->ForceVScale, cpi->ForceVRatio);
        return;
    }

    // Ratios per step: 4/5, 3/5 or 1/2 of the width and height.
    if (cpi->pb.Configuration.Interlaced)
    {
        switch (cpi->SizeStep)
        {
        case 1:
            hscale = 5;
            hratio = 4;
            break;
        case 2:
            hscale = 5;
            hratio = 3;
            break;
        case 3:
            hscale = 2;
            hratio = 1;
            break;
        case 4:
            hscale = 5;
            hratio = 3;
            vscale = 2;
            vratio = 1;
            break;
        case 5:
            hscale = 2;
            hratio = 1;
            vscale = 2;
            vratio = 1;
            break;
        }
    }
    else
    {
        switch (cpi->SizeStep)
        {
        case 1:
            hscale = 5;
            hratio = 4;
            break;
        case 2:
            hscale = 5;
            hratio = 4;
            vscale = 5;
            vratio = 4;
            break;
        case 3:
            hscale = 5;
            hratio = 3;
            vscale = 5;
            vratio = 4;
            break;
        case 4:
            hscale = 5;
            hratio = 3;
            vscale = 5;
            vratio = 3;
            break;
        case 5:
            hscale = 2;
            hratio = 1;
            vscale = 2;
            vratio = 1;
            break;
        }
    }

    ResizeFrameTo(cpi, hscale, hratio, vscale, vratio);
}

/**
  \brief Predicts the scan order bands of the next frame from this frame's nonzero coefficient counts: the AC
         positions sorted by how often they were nonzero, cut into the 16 bands of EndpointLookup (each band in
         natural order).
  \param cpi  The encoder instance (writes NewScanOrderBands).
*/
// 0x83CE5778
void PredictScanOrder(CP_INSTANCE *cpi)
{
    UINT32 i;
    UINT32 j;
    UINT32 k;
    UINT32 Sum;
    UINT32 Start;
    UINT32 End;
    UINT32 Temp;
    UINT32 tmp[BLOCK_SIZE][2];    // per AC position (1 to 63): probability of nonzero (255ths), position

    for (i = 1; i < BLOCK_SIZE; i++)
    {
        Sum = cpi->FrameNzCount[i][0] + cpi->FrameNzCount[i][1];
        if (Sum)
            tmp[i][0] = 255 * cpi->FrameNzCount[i][1] / Sum;
        else
            tmp[i][0] = 0;
        tmp[i][1] = i;
    }

    // Sort by probability, most often nonzero first.
    for (i = 1; i < BLOCK_SIZE - 1; i++)
    {
        for (j = i + 1; j > 1; j--)
        {
            if (tmp[j][0] > tmp[j - 1][0])
            {
                Temp = tmp[j - 1][0];
                tmp[j - 1][0] = tmp[j][0];
                tmp[j][0] = Temp;
                Temp = tmp[j - 1][1];
                tmp[j - 1][1] = tmp[j][1];
                tmp[j][1] = Temp;
            }
        }
    }

    // Each band: its positions back in natural order, then assigned the band.
    End = 0;
    for (i = 0; i < 16; i++)
    {
        Start = End + 1;
        End = EndpointLookup[i];

        for (j = Start; j < End; j++)
        {
            for (k = j + 1; k > Start; k--)
            {
                if (tmp[k][1] < tmp[k - 1][1])
                {
                    Temp = tmp[k - 1][0];
                    tmp[k - 1][0] = tmp[k][0];
                    tmp[k][0] = Temp;
                    Temp = tmp[k - 1][1];
                    tmp[k - 1][1] = tmp[k][1];
                    tmp[k][1] = Temp;
                }
            }
        }

        for (j = Start; j <= End; j++)
            cpi->NewScanOrderBands[tmp[j][1]] = (UINT8)i;
    }
}

/**
  \brief Codes the frame (scan order, macroblocks, packing) and updates the rate control after it: the bits per
         macroblock correction, the key frame context, the byte count, the buffer level, the drop frame decision of
         the next frame and the average quantizer.
  \param cpi  The encoder instance.
*/
// 0x83CE5920
void UpdateFrame(CP_INSTANCE *cpi)
{
    // A key frame starts from the default scan order; later frames may predict theirs from the statistics.
    if (VP6_GetFrameType(&cpi->pb) == BASE_FRAME)
    {
        if (cpi->pb.Configuration.Interlaced)
            memcpy(cpi->pb.ScanBands, DefaultInterlacedScanBands, BLOCK_SIZE);
        else
            memcpy(cpi->pb.ScanBands, DefaultNonInterlacedScanBands, BLOCK_SIZE);
    }

    if (cpi->CurrentFrame > 1 && !cpi->ErrorResilliantMode &&
        (cpi->pb.Configuration.Interlaced || cpi->AllowScanOrderUpdates))
    {
        PredictScanOrder(cpi);
    }
    else
    {
        if (cpi->pb.Configuration.Interlaced)
            memcpy(cpi->NewScanOrderBands, DefaultInterlacedScanBands, BLOCK_SIZE);
        else
            memcpy(cpi->NewScanOrderBands, DefaultNonInterlacedScanBands, BLOCK_SIZE);
    }
    BuildScanOrder(&cpi->pb, cpi->NewScanOrderBands);

    EncodeData(cpi);

    if (VP6_GetFrameType(&cpi->pb) != BASE_FRAME)
        UpdateBpbCorrectionFactor(cpi, cpi->ThisFrameSize);
    if (VP6_GetFrameType(&cpi->pb) == BASE_FRAME)
        AdjustKeyFrameContext(cpi);

    cpi->TotalByteCount += cpi->ThisFrameSize / 8;

    if (cpi->BufferedMode)
    {
        // A frame far over its target with the buffer below optimal drops the next frame.
        if (cpi->DropFramesAllowed && cpi->BufferLevel < cpi->OptimalBufferLevel &&
            (int)cpi->ThisFrameSize > 4 * cpi->ThisFrameTarget)
        {
            cpi->DropFrame = 1;
        }

        cpi->MaxDropCount = cpi->ThisFrameSize / cpi->ThisFrameTarget;
        if (cpi->MaxDropCount > cpi->MaxConsecDroppedFrames)
            cpi->MaxDropCount = cpi->MaxConsecDroppedFrames;
    }

    cpi->BytesOffTarget += cpi->PerFrameBandwidth - cpi->ThisFrameSize;
    if (cpi->MaxAllowedDatarate)
    {
        cpi->BufferLevel += cpi->MaxAllowedDatarate * cpi->PerFrameBandwidth / 100 - cpi->ThisFrameSize;
        if (cpi->BufferLevel > cpi->MaxBufferLevel)
            cpi->BufferLevel = cpi->MaxBufferLevel;
    }
    else
    {
        cpi->BufferLevel = cpi->BytesOffTarget;
    }

    if (VP6_GetFrameType(&cpi->pb) == BASE_FRAME)
        cpi->LastKeyFrameBufferLevel = cpi->BufferLevel;

    if (cpi->pb.FrameType == BASE_FRAME)
        cpi->pb.AvgFrameQIndex = cpi->pb.quantizer->FrameQIndex;
    else
        cpi->pb.AvgFrameQIndex = (cpi->pb.quantizer->FrameQIndex + 3 * cpi->pb.AvgFrameQIndex + 2) >> 2;
}

/**
  \brief Codes the first frame (a key frame): sets up the key frame context from the key frame target, the frame
         size and the inter frame target.
  \param cpi  The encoder instance.
*/
// 0x83CE5BB8
void CompressFirstFrame(CP_INSTANCE *cpi)
{
    int i;
    UINT32 KeyFrameRate;

    cpi->ErrorPerBit = 80;
    cpi->FrameNewMvCounter = 0;
    cpi->FrameModeCounter = 0;

    if (!cpi->AutoKeyFrameEnabled)
        cpi->ForceKeyFrameEvery = cpi->KeyFrameFrequency;

    for (i = 0; i < KEY_FRAME_CONTEXT; i++)
    {
        cpi->PriorKeyFrameSize[i] = cpi->KeyFrameDataTarget;
        cpi->PriorKeyFrameDistance[i] = cpi->ForceKeyFrameEvery;
    }

    cpi->KeyFrameCount = 1;
    cpi->LastKeyFrame = 1;
    cpi->TotKeyFrameBytes = 0;

    if ((cpi->AllowSpatialResampling && cpi->SizeStep) || cpi->ForceInternalSize)
        ResizeFrame(cpi);
    else
        CopyOrResize(cpi, 1);

    if (cpi->pb.Configuration.VideoFrameWidth >= LARGE_FRAME_WIDTH)
        cpi->AllowScanOrderUpdates = 1;
    else
        cpi->AllowScanOrderUpdates = 0;

    SetupKeyFrame(cpi);

    // What the key frames (at the key frame target, every KeyFrameFrequency frames) leave of the bandwidth.
    KeyFrameRate = cpi->Configuration.OutputFrameRate * cpi->KeyFrameDataTarget / cpi->KeyFrameFrequency;
    if (cpi->Configuration.TargetBandwidth > KeyFrameRate)
        cpi->InterFrameTarget = (cpi->Configuration.TargetBandwidth - KeyFrameRate) / cpi->Configuration.OutputFrameRate;
    else
        cpi->InterFrameTarget = 1;

    cpi->DropCount = 0;
    cpi->MaxDropCount = 0;
    cpi->ThisFrameTarget = cpi->KeyFrameDataTarget;

    cpi->InterError = cpi->IntraError = PickIntra(cpi);
    ClearSysState();

    RegulateQ(cpi, cpi->ThisFrameTarget);
    UpdateFrame(cpi);
}

/**
  \brief Codes a key frame: adjusts the spatial resampling step to the buffer level, then picks the quantizer (the
         average one plus the key frame boost, half of it for a forced key frame; in the second pass the boosted
         target) and codes the frame.
  \param cpi  The encoder instance.
*/
// 0x83CE5D70
void CompressKeyFrame(CP_INSTANCE *cpi)
{
    cpi->Configuration.ActiveWorstQuality = cpi->Configuration.WorstQuality;

    // Spatial resampling: a smaller frame when the buffer runs low, a larger one when it has recovered.
    if (cpi->BufferedMode && cpi->pass != 2)
    {
        if (cpi->BufferLevel < cpi->ResampleDownWaterMark && cpi->BufferLevel <= cpi->LastKeyFrameBufferLevel)
        {
            if (cpi->SizeStep < MAX_SIZE_STEP)
                cpi->SizeStep++;
        }
        else if (cpi->BufferLevel > 110 * cpi->OptimalBufferLevel / 100 ||
                 (cpi->BufferLevel > cpi->ResampleUpWaterMark && cpi->BufferLevel >= cpi->LastKeyFrameBufferLevel))
        {
            if (cpi->SizeStep > 0)
                cpi->SizeStep--;
        }
    }

    if ((cpi->AllowSpatialResampling && cpi->SizeStep != cpi->LastSizeStep) || cpi->ForceInternalSize)
        ResizeFrame(cpi);
    else
        CopyOrResize(cpi, 1);

    if (cpi->pb.Configuration.VideoFrameWidth >= LARGE_FRAME_WIDTH)
        cpi->AllowScanOrderUpdates = 1;
    else
        cpi->AllowScanOrderUpdates = 0;
    cpi->DropCount = 0;
    cpi->MaxDropCount = 0;
    cpi->KeyFrameCount++;

    SetupKeyFrame(cpi);
    cpi->ThisFrameTarget = cpi->KeyFrameDataTarget;

    cpi->InterError = cpi->IntraError = PickIntra(cpi);
    ClearSysState();

    cpi->KeyFrameBpbCorrectionFactor = 1.0;
    if (cpi->pass == 2)
    {
        if (cpi->KFForced == 1)
        {
            ClampAndUpdateQ(cpi, cpi->pb.AvgFrameQIndex + (FixedQKfBoostTable[cpi->pb.AvgFrameQIndex] >> 1));
        }
        else
        {
            cpi->ThisFrameTarget = ((cpi->KFBoost * cpi->InterFrameTarget) >> 4) + cpi->InterFrameTarget;
            RegulateQ(cpi, cpi->ThisFrameTarget);
        }
    }
    else
    {
        if (cpi->KFForced == 1)
            ClampAndUpdateQ(cpi, cpi->pb.AvgFrameQIndex + (FixedQKfBoostTable[cpi->pb.AvgFrameQIndex] >> 1));
        else
            ClampAndUpdateQ(cpi, cpi->pb.AvgFrameQIndex + FixedQKfBoostTable[cpi->pb.AvgFrameQIndex]);
    }

    UpdateFrame(cpi);
    cpi->LastSizeStep = cpi->SizeStep;
}

/**
  \brief Codes an inter frame, or drops it, or codes a key frame instead. Sets the frame's target from the buffer
         model (and the active quality range), decides on dropping the frame, on a golden frame (from the motion of
         the last frame and the golden frame usage), picks the modes, and turns the frame into a key frame on a scene
         change.
  \param cpi          The encoder instance.
  \param FrameNumber  The frame's number (not used).
*/
// 0x83CE5FD0
void CompressFrame(CP_INSTANCE *cpi, UINT32 FrameNumber)
{
    UINT32 i;
    UINT32 InterError;
    UINT32 IntraError;
    int MBs;
    int OnePercentBits;
    int PercentHigh;
    int PercentLow;
    int CriticalBufferLevel;
    UINT32 MotionPct;
    UINT32 NewMotionPct;
    UINT32 MaxVariance;
    UINT32 MotionSpeed;
    UINT32 VarianceX;
    UINT32 VarianceY;
    UINT32 GfUsageIndex;
    UINT32 GoldenPct;

    cpi->KFForced = 0;
    CopyOrResize(cpi, 0);

    for (i = 0; i < cpi->pb.UnitFragments; i++)
    {
        cpi->pb.FragInfo[i].FragCodingMode = CODE_INTER_NO_MV;
        cpi->pb.FragInfo[i].MVectorX = 0;
        cpi->pb.FragInfo[i].MVectorY = 0;
    }

    VP6_SetFrameType(&cpi->pb, NORMAL_FRAME);
    cpi->ThisFrameTarget = cpi->InterFrameTarget;

    // The buffer model: raise the target while the buffer is above its optimal level, lower it below; the worst
    // quality follows the buffer level between a quarter of the optimal level and the optimal level.
    if (cpi->BufferedMode)
    {
        OnePercentBits = cpi->OptimalBufferLevel / 100 + 1;

        if (cpi->BufferLevel >= cpi->OptimalBufferLevel && cpi->BytesOffTarget >= cpi->OptimalBufferLevel)
        {
            if (cpi->BytesOffTarget > cpi->OptimalBufferLevel)
            {
                PercentHigh = (int)(100 * (cpi->BytesOffTarget - cpi->OptimalBufferLevel) / (cpi->TotalByteCount * 8));
                if (PercentHigh > 100)
                    PercentHigh = 100;
                else if (PercentHigh < 0)
                    PercentHigh = 0;

                cpi->ThisFrameTarget = cpi->ThisFrameTarget * (100 + PercentHigh / 2) / 100;
            }

            if (cpi->AutoWorstQ)
                cpi->Configuration.ActiveWorstQuality = cpi->NiAvQi;
            else
                cpi->Configuration.ActiveWorstQuality = cpi->Configuration.WorstQuality;
        }
        else
        {
            PercentLow = 0;
            if (cpi->EndUsage == USAGE_STREAM_FROM_SERVER && cpi->BufferLevel < cpi->OptimalBufferLevel)
            {
                PercentLow = (cpi->OptimalBufferLevel - cpi->BufferLevel) / OnePercentBits;
                if (PercentLow > 100)
                    PercentLow = 100;
                else if (PercentLow < 0)
                    PercentLow = 0;
            }
            else if (cpi->BytesOffTarget < 0)
            {
                // Over the clip's data rate: lower the target to win it back.
                PercentLow = (int)(100 * -cpi->BytesOffTarget / (cpi->TotalByteCount * 8));
                if (PercentLow > 100)
                    PercentLow = 100;
                else if (PercentLow < 0)
                    PercentLow = 0;
            }

            cpi->ThisFrameTarget = cpi->ThisFrameTarget * (100 - PercentLow / 2) / 100;
            if (cpi->UnderShootPct > 0 && cpi->UnderShootPct <= 100)
                cpi->ThisFrameTarget = cpi->UnderShootPct * cpi->ThisFrameTarget / 100;

            if (cpi->AutoWorstQ)
            {
                // Streaming: the lower of the buffer level and the clip's surplus; local playback: the surplus.
                if (cpi->EndUsage == USAGE_STREAM_FROM_SERVER)
                    CriticalBufferLevel = (cpi->BufferLevel < cpi->BytesOffTarget) ? cpi->BufferLevel : cpi->BytesOffTarget;
                else
                    CriticalBufferLevel = cpi->BytesOffTarget;

                if (CriticalBufferLevel < cpi->OptimalBufferLevel)
                {
                    if (CriticalBufferLevel > cpi->OptimalBufferLevel / 4)
                    {
                        cpi->Configuration.ActiveWorstQuality =
                            (cpi->NiAvQi - cpi->Configuration.WorstQuality) *
                                (CriticalBufferLevel - cpi->OptimalBufferLevel / 4) / (cpi->OptimalBufferLevel * 3 / 4) +
                            cpi->Configuration.WorstQuality;
                        if (cpi->Configuration.ActiveWorstQuality < cpi->Configuration.WorstQuality)
                            cpi->Configuration.ActiveWorstQuality = cpi->Configuration.WorstQuality;
                    }
                    else
                    {
                        cpi->Configuration.ActiveWorstQuality = cpi->Configuration.WorstQuality;
                    }
                }
                else
                {
                    cpi->Configuration.ActiveWorstQuality = cpi->NiAvQi;
                }
            }
            else
            {
                cpi->Configuration.ActiveWorstQuality = cpi->Configuration.WorstQuality;
            }
        }

        // The worst quality stays below the best allowed one.
        cpi->Configuration.ActiveBestQuality = 64 - cpi->BestAllowedQ;
        if (cpi->Configuration.ActiveWorstQuality > cpi->Configuration.ActiveBestQuality)
            cpi->Configuration.ActiveWorstQuality = cpi->Configuration.ActiveBestQuality - 1;
    }
    else
    {
        cpi->Configuration.ActiveWorstQuality = cpi->Configuration.WorstQuality;
    }

    // Drop the frame when the buffer is (nearly) empty.
    if (cpi->DropFramesAllowed && cpi->BufferedMode)
    {
        if (cpi->BufferLevel < cpi->PerFrameBandwidth ||
            (cpi->BufferLevel < cpi->DropFramesWaterMark && cpi->DropCount < cpi->MaxDropCount))
        {
            cpi->DropFrame = 1;
        }
    }

    if (!cpi->DropFrame)
    {
        if (!cpi->AutoKeyFrameEnabled && cpi->LastKeyFrame >= cpi->ForceKeyFrameEvery)
        {
            cpi->KFForced = 1;
            CompressKeyFrame(cpi);
            return;
        }

        ClearSysState();

        // Golden frame: from the motion of the last frame (the modes it used, the size and spread of its vectors).
        if (!cpi->DisableGolden && cpi->BufferedMode && cpi->pb.quantizer->FrameQIndex < GF_MAX_Q_INDEX &&
            cpi->LastKeyFrame >= cpi->GfUpdateInterval)
        {
            MotionPct = 0;
            NewMotionPct = 0;
            MaxVariance = 0;

            MBs = (cpi->pb.MBCols - 2 * BORDER_MBS) * (cpi->pb.MBRows - 2 * BORDER_MBS);
            if (MBs)
            {
                MotionPct = 100 * (MBs - cpi->ModeDist[CODE_INTER_FOURMV] - cpi->ModeDist[CODE_INTER_PLUS_MV] -
                                   cpi->ModeDist[CODE_INTRA]) / MBs;
                NewMotionPct = 100 * (MBs - cpi->ModeDist[CODE_INTER_FOURMV] - cpi->ModeDist[CODE_INTER_PLUS_MV] -
                                      cpi->ModeDist[CODE_INTRA] - cpi->ModeDist[CODE_INTER_NO_MV]) / MBs;
                cpi->fps.PercentMotion = MotionPct;
                cpi->fps.PercentNewMotion = NewMotionPct;
            }

            if (cpi->FrameMvStats.NumMvs)
            {
                if (cpi->FrameMvStats.SumAbsX > cpi->FrameMvStats.SumAbsY)
                    MotionSpeed = cpi->FrameMvStats.SumAbsX / cpi->FrameMvStats.NumMvs;
                else
                    MotionSpeed = cpi->FrameMvStats.SumAbsY / cpi->FrameMvStats.NumMvs;

                VarianceX = (cpi->FrameMvStats.SumXSq * cpi->FrameMvStats.NumMvs -
                             cpi->FrameMvStats.SumX * cpi->FrameMvStats.SumX) /
                            (cpi->FrameMvStats.NumMvs * cpi->FrameMvStats.NumMvs);
                VarianceY = (cpi->FrameMvStats.SumYSq * cpi->FrameMvStats.NumMvs -
                             cpi->FrameMvStats.SumY * cpi->FrameMvStats.SumY) /
                            (cpi->FrameMvStats.NumMvs * cpi->FrameMvStats.NumMvs);

                cpi->GfuMotionSpeed = MotionSpeed;
                cpi->fps.MotionSpeed = MotionSpeed;
                cpi->fps.VarianceX = VarianceX;
                cpi->fps.VarianceY = VarianceY;

                MaxVariance = (UINT32)((cpi->fps.VarianceX > cpi->fps.VarianceY) ? cpi->fps.VarianceX : cpi->fps.VarianceY);
                cpi->GfuMotionComplexity =
                    (UINT32)((cpi->fps.VarianceX * 0.25) + (cpi->fps.VarianceY * 0.25) + cpi->fps.MotionSpeed);
                if (cpi->GfuMotionComplexity > 31)
                    cpi->GfuMotionComplexity = 31;
            }
            else
            {
                cpi->GfuMotionSpeed = 0;
                cpi->GfuMotionComplexity = 0;
            }

            if (cpi->pass == 2)
            {
                if (cpi->pb.RefreshGoldenFrame == 1)
                {
                    // The golden frame takes its boost over the frames until the next one.
                    cpi->ThisFrameTarget = cpi->ThisFrameTarget * cpi->GfUpdateInterval * 100 /
                                           (cpi->GfUpdateInterval * 100 + cpi->GfuBoost);
                    cpi->ThisFrameTarget += cpi->ThisFrameTarget * cpi->GfuBoost / 100;
                }
                else if (cpi->FramesTillGfUpdateDue > 0)
                {
                    cpi->ThisFrameTarget = cpi->ThisFrameTarget * cpi->GfUpdateInterval * 100 /
                                           (cpi->GfUpdateInterval * 100 + cpi->GfuBoost);
                }
            }
            else if (cpi->FramesTillGfUpdateDue > 0)
            {
                cpi->ThisFrameTarget = cpi->ThisFrameTarget * cpi->GfUpdateInterval * 100 /
                                       (cpi->GfUpdateInterval * 100 + cpi->GfuBoost);
            }
            else
            {
                cpi->GfuBoost = GfuMotionCorrection[cpi->GfuMotionComplexity] *
                                GfuDataRateBoost[cpi->pb.quantizer->FrameQIndex] / 100;

                GfUsageIndex = cpi->GfUsage >> 3;
                if (GfUsageIndex <= 15)
                    cpi->GfuBoost = (GfUsageCorrection[GfUsageIndex] * cpi->GfuBoost) >> 7;
                else
                    cpi->GfuBoost = (GfUsageCorrection[15] * cpi->GfuBoost) >> 7;

                // A golden frame for a scene with enough, but slow and regular, motion and a worthwhile boost.
                if (MotionPct > 50 && NewMotionPct > 25 && cpi->GfuMotionSpeed <= 16 && cpi->GfuBoost >= 80 &&
                    MaxVariance <= 36)
                {
                    cpi->pb.RefreshGoldenFrame = 1;
                    cpi->ThisFrameTarget = cpi->ThisFrameTarget * cpi->GfUpdateInterval * 100 /
                                           (cpi->GfUpdateInterval * 100 + cpi->GfuBoost);
                    cpi->ThisFrameTarget += cpi->ThisFrameTarget * cpi->GfuBoost / 100;

                    // The faster the motion, the sooner the next golden frame (every 4 to 8 frames).
                    if (cpi->GfuMotionSpeed)
                    {
                        cpi->GfUpdateInterval = 48 / cpi->GfuMotionSpeed;
                        if (cpi->GfUpdateInterval < 4)
                            cpi->GfUpdateInterval = 4;
                        else if (cpi->GfUpdateInterval > 8)
                            cpi->GfUpdateInterval = 8;
                    }
                    else
                    {
                        cpi->GfUpdateInterval = 8;
                    }
                }
            }
        }

        if (cpi->QuickCompress == 0 || cpi->QuickCompress == 3)
            cpi->RdOpt = 2;

        RegulateQ(cpi, cpi->ThisFrameTarget - (cpi->ModeMvCostEstimate >> 6));
        PickModes(cpi, &InterError, &IntraError);

        MBs = (cpi->pb.MBCols - 2 * BORDER_MBS) * (cpi->pb.MBRows - 2 * BORDER_MBS);
        cpi->InterErrorb = InterError;
        cpi->InterError = InterError;
        cpi->IntraError = IntraError;

        // A scene change: much motion, intra coding nearly as good as inter, and errors far from the last frame's.
        if (cpi->AutoKeyFrameEnabled && cpi->pass < 2 &&
            (UINT32)(100 * cpi->MotionScore / (2 * MBs / 3)) > (UINT32)cpi->AutoKeyFrameThreshold &&
            cpi->LastKeyFrame > cpi->MinimumDistanceToKeyFrame && IntraError < 2 * InterError &&
            IntraError < 2000 * MBs + InterError &&
            (100 * abs((int)(InterError - cpi->LastInterError)) / cpi->LastInterError > 40 ||
             100 * abs((int)(cpi->LastIntraError - IntraError)) / cpi->LastIntraError > 40 ||
             5 * IntraError < 6 * InterError))
        {
            CompressKeyFrame(cpi);
        }
        else
        {
            cpi->LastKeyFrame++;
            ClearSysState();

            // Golden frame usage: a decaying average of the share of golden frame macroblocks.
            GoldenPct = 100 *
                        (cpi->ModeDist[CODE_GOLD_NEAR_MV] + cpi->ModeDist[CODE_GOLD_NEAREST_MV] +
                         cpi->ModeDist[CODE_GOLDEN_MV] + cpi->ModeDist[CODE_USING_GOLDEN]) /
                        (cpi->pb.UnitFragments >> 2);
            cpi->GfUsage = ((7 * cpi->GfUsage + 4) >> 3) + GoldenPct;
            cpi->fps.PercentGolden = GoldenPct;

            RegulateQ(cpi, cpi->ThisFrameTarget - (cpi->ModeMvCostEstimate >> 6));
            cpi->DropCount = 0;
            UpdateFrame(cpi);
        }
    }
    else
    {
        // Dropped: the frame's bandwidth stays in the buffer.
        cpi->BytesOffTarget += cpi->PerFrameBandwidth;
        if (cpi->MaxAllowedDatarate)
        {
            cpi->BufferLevel += cpi->PerFrameBandwidth * cpi->MaxAllowedDatarate / 100;
            if (cpi->BufferLevel > cpi->MaxBufferLevel)
                cpi->BufferLevel = cpi->MaxBufferLevel;
        }
        else
        {
            cpi->BufferLevel = cpi->BytesOffTarget;
        }

        cpi->DropFrame = 0;
        TotDropFrameCount++;
        cpi->DropCount++;
    }
}
