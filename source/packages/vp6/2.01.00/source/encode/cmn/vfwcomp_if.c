// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder interface: starting and stopping an encoder, its configuration (rate control, buffer model,
/// encoding mode, frame size and spatial resampling), the compressor settings, the copy of the input frame and the
/// encoding of one frame, and saving / restoring the rate control state.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names and
/// the statics' names are Skate 2's; local names, the state record and constants are reconstructions). It was
/// compiled as C++; the public interface (comp_interface.h) has C linkage. CopyOrResize's assert is on the line the
/// binary passes (817).

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/misc_common.h"
#include "../../decode/cmn/postproc_if.h"
#include "../../decode/cmn/quantize.h"
#include "../../decode/cmn/vputil_if.h"
#include "mcomp.h"
#include "twopass.h"
#include "vp60eversion.h"

/// FrameType of a key frame.
#define BASE_FRAME              0

/// "Not set" value of the COMP_CONFIG_VP6 members that the encoding mode then sets (QuickCompress, Pass,
/// TwoPassVBRMaxSection).
#define CONFIG_UNSET            (-999)

/// Frame rates above this are clamped.
#define MAX_FRAME_RATE          1000

/// Frames after which the average inter frame quantizer counts the frames' own quantizers in full.
#define NI_WARMUP_FRAMES        150

/// The rate control state VPGetState saves and VPSetState restores (104 bytes; no PDB has the type).
struct VP6_RATE_STATE
{
    unsigned int PriorKeyFrameSize[5];
    unsigned int PriorKeyFrameDistance[5];
    __int64 CurrentFrame;
    unsigned int LastFrameSize;
    int DropCount;
    __int64 KeyFrameCount;
    __int64 TotKeyFrameBytes;
    unsigned int LastKeyFrameSize;
    int LastKeyFrame;
    __int64 TotalByteCount;
    unsigned int ActiveWorstQuality;
    double BpbCorrectionFactor;
};

/// Bytes coded since the first frame (counted, never read).
static int ClipBytes;

/**
  \brief The encoder version.
  \return  The version string ("6.0.12.0").
*/
// 0x83CDF8F8
const char *VP60E_GetVersionNumber(void)
{
    return vp60eVersion;
}

/**
  \brief Changes the coded frame size (rounded up to whole macroblocks): rebuilds the frame details and the
         decoder's and encoder's frame buffers. On a failed allocation the buffers allocated so far are freed.
  \param cpi     The encoder instance.
  \param Width   The new width.
  \param Height  The new height.
*/
// 0x83CDF908
void ChangeEncoderSize(CP_INSTANCE *cpi, UINT32 Width, UINT32 Height)
{
    cpi->pb.Configuration.VideoFrameHeight = (Height + 15) & ~15;
    cpi->pb.Configuration.VideoFrameWidth = (Width + 15) & ~15;
    cpi->pb.YPlaneSize = 4095;    // set again by VP6_InitFrameDetails

    if (!VP6_InitFrameDetails(&cpi->pb))
        return;

    if (!EAllocateFragmentInfo(cpi))
    {
        VP6_DeleteFragmentInfo(&cpi->pb);
        VP6_DeleteFrameInfo(&cpi->pb);
        return;
    }

    if (!EAllocateFrameInfo(cpi))
    {
        VP6_DeleteFragmentInfo(&cpi->pb);
        VP6_DeleteFrameInfo(&cpi->pb);
        EDeleteFragmentInfo(cpi);
        return;
    }

    InitMotionCompensation(cpi);
}

/**
  \brief Picks the frame rate dropping (every second or third frame) and the spatial resampling step from the bits
         per pixel the target rate allows.
  \param cpi         The encoder instance.
  \param CompConfig  The configuration (a zero frame rate becomes 30).
*/
// 0x83CDF9D0
void pickSizeStep(CP_INSTANCE *cpi, COMP_CONFIG_VP6 *CompConfig)
{
    int Width = (CompConfig->FrameSize >> 16) & 0xFFFF;
    int Height = CompConfig->FrameSize & 0xFFFF;
    double BitsPerPixel;

    if (CompConfig->FrameRate == 0)
        CompConfig->FrameRate = 30;
    if (Width == 0)
        Width = 320;
    if (Height == 0)
        Height = 240;

    BitsPerPixel = (double)CompConfig->TargetBitRate * 1024.0 / (CompConfig->FrameRate * Height * Width);
    if (BitsPerPixel < 0.03)
    {
        // Very low rates start at step 2 (4/5 of the size each way).
        cpi->SizeStep = 2;
        BitsPerPixel = (double)CompConfig->TargetBitRate * 1024.0 / (CompConfig->FrameRate * Height * Width * 4 / 5 * 4 / 5);
    }

    cpi->FrameRateInput = CompConfig->FrameRate;
    cpi->FrameRateDropFrames = 0;
    if (cpi->DropFramesAllowed)
    {
        if (BitsPerPixel > 0.025)
            cpi->FrameRateDropFrames = 0;
        else if (BitsPerPixel > 0.015)
            cpi->FrameRateDropFrames = 1;
        else
            cpi->FrameRateDropFrames = 2;
    }
    cpi->FrameRateDropCount = 0;

    cpi->Configuration.OutputFrameRate = CompConfig->FrameRate / (cpi->FrameRateDropFrames + 1);

    BitsPerPixel = (double)CompConfig->TargetBitRate * 1024.0 / (cpi->Configuration.OutputFrameRate * Height * Width);
    if (BitsPerPixel > 0.09)
        cpi->SizeStep = 0;
    else if (BitsPerPixel > 0.06)
        cpi->SizeStep = 1;
    else if (BitsPerPixel > 0.04)
        cpi->SizeStep = 2;
    else if (BitsPerPixel > 0.03)
        cpi->SizeStep = 3;
    else if (BitsPerPixel > 0.015)
        cpi->SizeStep = 4;
    else
        cpi->SizeStep = 5;
}

/**
  \brief Applies a configuration: the rate targets and buffer model (in bits; the buffer sizes are given in
         seconds of the target rate), key frame and drop frame settings, the encoding mode's defaults, the frame
         rate, quality and frame size; then sets up the two-pass statistics.
  \param cpi         The encoder instance.
  \param CompConfig  The configuration.
*/
// 0x83CDFBF8
void ChangeEncoderConfig(CP_INSTANCE *cpi, COMP_CONFIG_VP6 *CompConfig)
{
    UINT32 Quality = CompConfig->Quality;
    int KeyFrameRate;

    cpi->BufferedMode = (CompConfig->OptimalBufferLevel > 0);
    cpi->AutoKeyFrameEnabled = CompConfig->AutoKeyFrameEnabled;
    cpi->MinimumDistanceToKeyFrame = CompConfig->MinimumDistanceToKeyFrame;
    cpi->ForceKeyFrameEvery = CompConfig->ForceKeyFrameEvery;
    cpi->PreProcFilterLevel = CompConfig->NoiseSensitivity;
    cpi->AllowSpatialResampling = (CompConfig->AllowSpatialResampling && cpi->BufferedMode);
    cpi->AutoKeyFrameThreshold = CompConfig->AutoKeyFrameThreshold;
    cpi->CPUUsed = CompConfig->Speed;

    // The rates are in kilobits.
    cpi->Configuration.TargetBandwidth = CompConfig->TargetBitRate * 1024;
    cpi->ActualTargetBitRate = cpi->Configuration.TargetBandwidth;
    cpi->OptimalBufferLevel = cpi->Configuration.TargetBandwidth * CompConfig->OptimalBufferLevel;
    cpi->StartingBufferLevel = CompConfig->StartingBufferLevel * cpi->Configuration.TargetBandwidth;
    cpi->MaxBufferLevel = cpi->Configuration.TargetBandwidth * CompConfig->MaximumBufferSize;
    cpi->DropFramesWaterMark = CompConfig->DropFramesWaterMark * cpi->OptimalBufferLevel / 100;
    cpi->ResampleDownWaterMark = CompConfig->ResampleDownWaterMark * cpi->OptimalBufferLevel / 100;
    cpi->ResampleUpWaterMark = CompConfig->ResampleUpWaterMark * cpi->OptimalBufferLevel / 100;

    cpi->DisableGolden = CompConfig->DisableGolden;
    cpi->VBMode = CompConfig->VBMode;
    cpi->BestAllowedQ = CompConfig->BestAllowedQ;
    cpi->UnderShootPct = CompConfig->UnderShootPct;
    cpi->MaxAllowedDatarate = CompConfig->MaxAllowedDatarate;
    cpi->MaximumBufferSize = CompConfig->MaximumBufferSize;
    cpi->TwoPassVBREnabled = CompConfig->TwoPassVBREnabled;
    cpi->TwoPassVBRBias = CompConfig->TwoPassVBRBias;
    cpi->TwoPassVBRMaxSection = CompConfig->TwoPassVBRMaxSection;
    cpi->TwoPassVBRMinSection = CompConfig->TwoPassVBRMinSection;
    cpi->Pass = CompConfig->Pass;
    cpi->ErrorResilliantMode = CompConfig->ErrorResilientMode;
    cpi->DropFramesAllowed = (CompConfig->AllowDF && cpi->BufferedMode);
    cpi->MaxConsecDroppedFrames = 4;
    cpi->QuickCompress = CompConfig->QuickCompress;

    if (CompConfig->TwoPassVBRMaxSection == CONFIG_UNSET)
        cpi->TwoPassVBRMaxSection = CompConfig->MaxAllowedDatarate;

    if (CompConfig->FixedQ > 0)
        cpi->FixedQ = 63 - CompConfig->Quality;
    else
        cpi->FixedQ = -1;

    // The mode's speed and pass, unless configured.
    switch (CompConfig->Mode)
    {
    case MODE_REALTIME:
        cpi->Speed = CompConfig->Speed;
        if (CompConfig->QuickCompress == CONFIG_UNSET)
            cpi->QuickCompress = 2;
        if (CompConfig->Pass == CONFIG_UNSET)
            cpi->Pass = 0;
        break;
    case MODE_GOODQUALITY:
        if (CompConfig->QuickCompress == CONFIG_UNSET)
            cpi->QuickCompress = 1;
        if (CompConfig->Pass == CONFIG_UNSET)
            cpi->Pass = 0;
        break;
    case MODE_BESTQUALITY:
        if (CompConfig->QuickCompress == CONFIG_UNSET)
            cpi->QuickCompress = 0;
        if (CompConfig->Pass == CONFIG_UNSET)
            cpi->Pass = 0;
        break;
    case MODE_FIRSTPASS:
        // The first pass codes every frame alike at a fixed quantizer, without key frames of its own.
        if (CompConfig->QuickCompress == CONFIG_UNSET)
            cpi->QuickCompress = 1;
        if (CompConfig->Pass == CONFIG_UNSET)
            cpi->Pass = 1;
        cpi->PreProcFilterLevel = 0;
        cpi->MinimumDistanceToKeyFrame = 0;
        cpi->AllowSpatialResampling = 0;
        cpi->DropFramesAllowed = 0;
        cpi->FixedQ = 32;
        cpi->ForceKeyFrameEvery = 99999;
        break;
    case MODE_SECONDPASS:
        if (CompConfig->QuickCompress == CONFIG_UNSET)
            cpi->QuickCompress = 1;
        if (CompConfig->Pass == CONFIG_UNSET)
            cpi->Pass = 2;
        break;
    }

    cpi->EndUsage = CompConfig->EndUsage;
    if (CompConfig->Mode < MODE_SECONDPASS && cpi->QuickCompress != 2)
        cpi->AutoWorstQ = 1;
    else
        cpi->AutoWorstQ = 0;

    // Local file playback: variable bit rate with a large buffer.
    if (CompConfig->EndUsage == USAGE_LOCAL_FILE_PLAYBACK && CompConfig->Mode < MODE_SECONDPASS)
    {
        cpi->VBMode = 1;
        cpi->MaxAllowedDatarate = 200;
        cpi->StartingBufferLevel = 4 * cpi->Configuration.TargetBandwidth;
        cpi->OptimalBufferLevel = 4 * cpi->Configuration.TargetBandwidth;
        cpi->MaxBufferLevel = 5 * cpi->Configuration.TargetBandwidth;
        cpi->TwoPassVBREnabled = 0;
    }
    else if (CompConfig->EndUsage == USAGE_LOCAL_FILE_PLAYBACK && CompConfig->Mode == MODE_SECONDPASS)
    {
        cpi->VBMode = 1;
        cpi->TwoPassVBREnabled = 1;
        cpi->MaxAllowedDatarate = 400;
        cpi->OptimalBufferLevel = 5 * cpi->Configuration.TargetBandwidth;
        cpi->StartingBufferLevel = 5 * cpi->Configuration.TargetBandwidth;
        cpi->MaxBufferLevel = 5 * cpi->Configuration.TargetBandwidth;
    }
    else
    {
        cpi->VBMode = 0;
        cpi->TwoPassVBREnabled = 0;
    }

    if (cpi->QuickCompress == 0)
        cpi->QuickCompress = 3;

    cpi->Configuration.OutputFrameRate = CompConfig->FrameRate;
    if (cpi->Configuration.OutputFrameRate < 1)
        cpi->Configuration.OutputFrameRate = CompConfig->OutputFrameRate;
    else if (cpi->Configuration.OutputFrameRate > MAX_FRAME_RATE)
        cpi->Configuration.OutputFrameRate = MAX_FRAME_RATE;

    cpi->KeyFrameDataTargetOrig = CompConfig->KeyFrameDataTarget * 1024;
    cpi->KeyFrameDataTarget = cpi->KeyFrameDataTargetOrig;
    if (cpi->KeyFrameDataTarget > (int)cpi->Configuration.TargetBandwidth / 2)
        cpi->KeyFrameDataTarget = (int)cpi->Configuration.TargetBandwidth / 2;
    cpi->KeyFrameFrequency = CompConfig->KeyFrameFrequency;

    cpi->BytesOffTarget = cpi->StartingBufferLevel;
    cpi->BufferLevel = cpi->StartingBufferLevel;
    cpi->LastKeyFrameBufferLevel = cpi->StartingBufferLevel;

    cpi->pb.Configuration.Interlaced = CompConfig->Interlaced;
    ConfigureQuality(cpi, Quality);

    // FrameSize holds the width in its upper and the height in its lower 16 bits.
    if (CompConfig->FrameSize != (UINT32)((cpi->YuvInputData.YWidth << 16) | cpi->YuvInputData.YHeight))
    {
        ChangeEncoderSize(cpi, (CompConfig->FrameSize >> 16) & 0xFFFF, CompConfig->FrameSize & 0xFFFF);
        cpi->InputConfig.YWidth = (CompConfig->FrameSize >> 16) & 0xFFFF;
        cpi->InputConfig.YStride = cpi->InputConfig.YWidth;
        cpi->InputConfig.YHeight = CompConfig->FrameSize & 0xFFFF;
        cpi->InputConfig.UVWidth = cpi->InputConfig.YWidth / 2;
        cpi->InputConfig.UVStride = cpi->InputConfig.UVWidth;
        cpi->SizeStep = 0;
        cpi->InputConfig.UVHeight = (CompConfig->FrameSize & 0xFFFF) >> 1;
    }

    if (cpi->BufferedMode)
        pickSizeStep(cpi, CompConfig);

    // The bits per frame, and what the key frames (at the key frame target) leave of them for inter frames.
    // (The binary compares the bandwidth as a signed value here.)
    cpi->InterFrameTarget = (int)cpi->Configuration.TargetBandwidth / cpi->Configuration.OutputFrameRate;
    cpi->PerFrameBandwidth = (int)cpi->Configuration.TargetBandwidth / cpi->Configuration.OutputFrameRate;
    KeyFrameRate = cpi->KeyFrameDataTarget * cpi->Configuration.OutputFrameRate / cpi->KeyFrameFrequency;
    if ((int)cpi->Configuration.TargetBandwidth > KeyFrameRate)
        cpi->InterFrameTarget = ((int)cpi->Configuration.TargetBandwidth - KeyFrameRate) / cpi->Configuration.OutputFrameRate;
    else
        cpi->InterFrameTarget = 1;

    cpi->pass = cpi->Pass;
    if (cpi->pass)
        Pass2Initialize(cpi, CompConfig);
}

/**
  \brief Creates an encoder instance, its frame info and quantizer, and applies the configuration.
  \param cpi         Receives the instance.
  \param CompConfig  The configuration.
  \return            1.
*/
// 0x83CE0270
int StartEncoder(CP_INSTANCE **cpi, COMP_CONFIG_VP6 *CompConfig)
{
    *cpi = CreateCPInstance();
    (*cpi)->pb.frameinfo = CreateFrameInfoInstance(&(*cpi)->pb.Configuration);
    (*cpi)->pb.quantizer = VP6_CreateQuantizer();

    ChangeEncoderConfig(*cpi, CompConfig);

    (*cpi)->CurrentFrame = 1;
    (*cpi)->BpbCorrectionFactor = 1.0;
    (*cpi)->KeyFrameBpbCorrectionFactor = 0.4;
    (*cpi)->GfuBpbCorrectionFactor = 2.0;
    (*cpi)->TotalByteCount = 0;
    (*cpi)->TotalMotionScore = 0;
    (*cpi)->NiTotQi = 0;
    (*cpi)->NiFrames = 0;
    (*cpi)->NiAvQi = (*cpi)->Configuration.WorstQuality;
    (*cpi)->ThisIsFirstFrame = 1;
    (*cpi)->DropFrame = 0;
    (*cpi)->MaxConsecDroppedFrames = 4;

    (*cpi)->TotPsnr = 0;
    (*cpi)->TotYPsnr = 0;
    (*cpi)->TotUPsnr = 0;
    (*cpi)->TotVPsnr = 0;
    (*cpi)->MinPsnr = 999;
    (*cpi)->MinYPsnr = 999;
    (*cpi)->MinUPsnr = 999;
    (*cpi)->MinVPsnr = 999;
    (*cpi)->MaxPsnr = 0;
    (*cpi)->MaxYPsnr = 0;
    (*cpi)->MaxUPsnr = 0;
    (*cpi)->MaxVPsnr = 0;

    return 1;
}

/**
  \brief Changes one compressor setting: key frame, fixed quantizer, test mode, internal size, recovery or golden
         frame, or one of the experimental values (some of which set the buffer and two-pass configuration; the
         pass value opens the "firstpass.fst" / "firstpass.sst" statistics files).
  \param cpi      The encoder instance.
  \param Setting  The setting.
  \param Value    Its value (for C_SET_INTERNAL_SIZE a string "hratio hscale vratio vscale").
*/
// 0x83CE03D8
void ChangeCompressorSetting(CP_INSTANCE *cpi, C_SETTING Setting, int Value)
{
    char Line[1024];
    int i;
    int MBs;
    double Q;

    switch (Setting)
    {
    case C_SET_KEY_FRAME:
        cpi->ThisIsKeyFrame = 1;
        break;

    case C_SET_FIXED_Q:
        if (Value >= 0 && Value <= 63)
            cpi->FixedQ = 63 - Value;
        break;

    case C_SET_FIRSTPASS_FILE:
        break;

    case C_SET_TESTMODE:
        cpi->pb.testMode = Value;
        break;

    case C_SET_INTERNAL_SIZE:
        sscanf((const char *)Value, "%d %d %d %d", &cpi->ForceHRatio, &cpi->ForceHScale, &cpi->ForceVRatio,
               &cpi->ForceVScale);
        cpi->ForceInternalSize = 1;
        cpi->ThisIsKeyFrame = 1;
        break;

    case C_SET_RECOVERY_FRAME:
        cpi->GfRecoveryFrame = 1;
        break;

    case C_SET_REFERENCEFRAME:
        break;

    case C_SET_GOLDENFRAME:
        cpi->pb.RefreshGoldenFrame = 1;
        break;

    default:
        if (Setting >= C_SET_EXPERIMENTAL_MIN && Setting <= C_SET_EXPERIMENTAL_MAX)
        {
            i = Setting - C_SET_EXPERIMENTAL_MIN;
            if (i >= (int)cpi->nExperimentals)
                cpi->nExperimentals = i + 1;
            cpi->Experimental[i] = Value;

            // Experimental values that set the configuration.
            switch (i)
            {
            case 0:
                cpi->DisableGolden = Value;
                break;
            case 1:
                cpi->VBMode = Value;
                break;
            case 2:
                cpi->BestAllowedQ = Value;
                break;
            case 3:
                cpi->UnderShootPct = Value;
                break;
            case 4:
                cpi->MaxAllowedDatarate = Value;
                break;
            case 5:
                cpi->MaximumBufferSize = Value;
                cpi->MaxBufferLevel = cpi->Configuration.TargetBandwidth * Value / 100 + cpi->OptimalBufferLevel;
                break;
            case 250:
                cpi->TwoPassVBREnabled = Value;
                break;
            case 251:
                cpi->TwoPassVBRBias = Value;
                break;
            case 252:
                cpi->TwoPassVBRMaxSection = Value;
                break;
            case 253:
                cpi->TwoPassVBRMinSection = Value;
                break;
            case 255:
                cpi->Pass = Value;
                cpi->pass = Value;
                if (Value == 2)
                {
                    // Second pass: read the first pass's totals and set the worst quality from them.
                    cpi->fs = fopen("firstpass.fst", "r");
                    cpi->ss = fopen("firstpass.sst", "r");
                    fgets(Line, sizeof(Line), cpi->fs);
                    fgets(Line, sizeof(Line), cpi->ss);

                    MBs = (cpi->pb.MBCols - 2 * BORDER_MBS) * (cpi->pb.MBRows - 2 * BORDER_MBS);
                    InputStats(cpi->ss, &cpi->fpmss);

                    Q = 63.0 - (log((double)cpi->Configuration.OutputFrameRate * cpi->fpmss.BitsPerMacroblock * MBs /
                                    cpi->Configuration.TargetBandwidth) / log(1.05) + 37.5);
                    if (Q < cpi->Configuration.WorstQuality)
                        Q = cpi->Configuration.WorstQuality;
                    if (Q > cpi->Configuration.ActiveBestQuality)
                        Q = cpi->Configuration.ActiveBestQuality;

                    cpi->Configuration.WorstQuality = (int)Q;
                    cpi->Configuration.ActiveWorstQuality = cpi->Configuration.WorstQuality;
                }
                else if (Value == 1)
                {
                    // First pass: create the statistics files.
                    cpi->fs = fopen("firstpass.fst", "w");
                    fprintf(cpi->fs, "%8s %8s %8s %8s %12s %12s %12s %12s %12s %12s %12s %12s %12s %12s \n", "", "#",
                            "key", "golden", "bits/mb", "sq bits/mb", "Inter", "Intra", "Motion", "VarX", "VarY",
                            "%Motion", "%NewMotion", "%Golden");
                    cpi->ss = fopen("firstpass.sst", "w");
                    fprintf(cpi->ss, "%8s %8s %8s %8s %12s %12s %12s %12s %12s %12s %12s %12s %12s %12s \n", "", "#",
                            "key", "golden", "bits/mb", "sq bits/mb", "Inter", "Intra", "Motion", "VarX", "VarY",
                            "%Motion", "%NewMotion", "%Golden");
                }
                break;
            }
        }
        break;
    }
}

/**
  \brief Gets the frame to code into the encoder's source buffer: copies the input planes when the sizes match
         (otherwise only the plane pointers are set), then runs the temporal pre-filter over it.
  \param cpi           The encoder instance.
  \param ResetPreproc  Restart the pre-filter (a key frame).
*/
// 0x83CE0948
void CopyOrResize(CP_INSTANCE *cpi, int ResetPreproc)
{
    int i;
    unsigned char *Dst;
    char *Src;
    unsigned char *Base;
    YUV_BUFFER_CONFIG yuvConfig = cpi->InputConfig;

    if (cpi->InputConfig.YWidth == cpi->YuvInputData.YWidth && cpi->InputConfig.YHeight == cpi->YuvInputData.YHeight)
    {
        // Same size: the planes, one after the other in yuv1ptr.
        Src = cpi->YuvInputData.YBuffer;
        Dst = cpi->yuv1ptr;
        for (i = 0; i < cpi->YuvInputData.YHeight; i++)
        {
            memcpy(Dst, Src, cpi->YuvInputData.YWidth);
            Dst += cpi->YuvInputData.YWidth;
            Src += cpi->YuvInputData.YStride;
        }

        Src = cpi->YuvInputData.UBuffer;
        Dst = cpi->yuv1ptr + cpi->YuvInputData.YWidth * cpi->YuvInputData.YHeight;
        for (i = 0; i < cpi->YuvInputData.UVHeight; i++)
        {
            memcpy(Dst, Src, cpi->YuvInputData.UVWidth);
            Dst += cpi->YuvInputData.UVWidth;
            Src += cpi->YuvInputData.UVStride;
        }

        Src = cpi->YuvInputData.VBuffer;
        Dst = cpi->yuv1ptr + cpi->YuvInputData.YWidth * cpi->YuvInputData.YHeight * 5 / 4;
        for (i = 0; i < cpi->YuvInputData.UVHeight; i++)
        {
            memcpy(Dst, Src, cpi->YuvInputData.UVWidth);
            Dst += cpi->YuvInputData.UVWidth;
            Src += cpi->YuvInputData.UVStride;
        }
    }
    else
    {
        // Another size: only the plane pointers into yuv1ptr (this version does not scale).
        cpi->InputConfig.YBuffer = (char *)cpi->yuv1ptr;
        cpi->InputConfig.UBuffer = (char *)cpi->yuv1ptr + cpi->pb.Configuration.VideoFrameHeight * cpi->pb.Configuration.VideoFrameWidth;
        cpi->InputConfig.VBuffer = (char *)cpi->yuv1ptr + cpi->pb.Configuration.VideoFrameHeight * cpi->pb.Configuration.VideoFrameWidth * 5 / 4;
    }

    if (cpi->PreProcFilterLevel)
    {
#line 817
        assert(tempFilter != 0);

        if (ResetPreproc)
            cpi->preproc.frame = 0;

        // A bottom-up frame (negative stride) is filtered from its last line.
        if (yuvConfig.YStride < 0)
        {
            Base = cpi->yuv1ptr + (yuvConfig.YHeight - 1) * yuvConfig.YWidth + (yuvConfig.YHeight - 1) * yuvConfig.YStride;
            tempFilter(&cpi->preproc, Base, Base, yuvConfig.YWidth * yuvConfig.YHeight * 3 / 2, cpi->PreProcFilterLevel);
        }
        else
        {
            tempFilter(&cpi->preproc, cpi->yuv1ptr, cpi->yuv1ptr, yuvConfig.YWidth * yuvConfig.YHeight * 3 / 2,
                       cpi->PreProcFilterLevel);
        }
    }
}

/**
  \brief Encodes one frame (or drops it for the frame rate): copies the input, codes a first, key or inter frame,
         and updates the average quantizer, the counters and the two-pass statistics.
  \param cpi           The encoder instance.
  \param YuvInputData  The frame.
  \param OutPutPtr     Receives the coded frame.
  \param is_key        Set to whether the frame is a key frame.
  \return              The size of the coded frame in bytes (0 for a dropped frame or a failure).
*/
// 0x83CE0BC0
unsigned int EncodeFrameYuv(CP_INSTANCE *cpi, YUV_INPUT_BUFFER_CONFIG *YuvInputData, unsigned char *OutPutPtr,
                            unsigned int *is_key)
{
    // Frame rate dropping: skip FrameRateDropFrames frames after each coded one.
    if (cpi->FrameRateDropCount)
    {
        cpi->FrameRateDropCount--;
        return 0;
    }
    cpi->FrameRateDropCount = cpi->FrameRateDropFrames;

    // A frame of another size restarts the pre-processor.
    if (cpi->PreProcFilterLevel &&
        cpi->YuvInputData.YHeight * cpi->YuvInputData.YWidth * 3 / 2 != YuvInputData->YHeight * YuvInputData->YWidth * 3 / 2 &&
        !InitPreProc(&cpi->preproc, YuvInputData->YHeight * YuvInputData->YWidth * 3 / 2))
    {
        EDeleteFrameInfo(cpi);
        return 0;
    }

    *(YUV_INPUT_BUFFER_CONFIG *)&cpi->YuvInputData = *YuvInputData;
    cpi->DataOutputBuffer = OutPutPtr;
    cpi->pb.DataOutputInPtr = OutPutPtr;
    cpi->ThisFrameSize = 0;

    ClearSysState();

    cpi->pb.PredictionFilterMode = 0;
    cpi->pb.RefreshGoldenFrame = 0;
    cpi->pb.MultiStream = 1;
    cpi->pb.UseHuffman = 1;
    cpi->KFBoost = 4;

    if (cpi->pass == 2)
        Pass2Control(cpi);

    if (cpi->ThisIsFirstFrame)
    {
        ClipBytes = 0;
        cpi->NiAvQi = cpi->Configuration.WorstQuality;
        CompressFirstFrame(cpi);
        cpi->ThisIsFirstFrame = 0;
        cpi->ThisIsKeyFrame = 0;
    }
    else if (cpi->ThisIsKeyFrame)
    {
        CompressKeyFrame(cpi);
        cpi->ThisIsKeyFrame = 0;
    }
    else
    {
        CompressFrame(cpi, (UINT32)cpi->CurrentFrame);
    }

    // The average quantizer of the inter frames (not golden frames); the first frames count halfway to the worst.
    if (cpi->pb.FrameType != BASE_FRAME && !cpi->pb.RefreshGoldenFrame)
    {
        cpi->NiFrames++;
        if (cpi->NiFrames > NI_WARMUP_FRAMES)
            cpi->NiTotQi += cpi->pb.quantizer->FrameQIndex;
        else
            cpi->NiTotQi += (cpi->Configuration.WorstQuality + cpi->pb.quantizer->FrameQIndex + 1) >> 1;

        cpi->NiAvQi = cpi->NiTotQi / cpi->NiFrames;
        if (cpi->pb.quantizer->FrameQIndex < cpi->NiAvQi)
            cpi->NiAvQi = cpi->pb.quantizer->FrameQIndex + 1;
    }

    ClipBytes += cpi->ThisFrameSize >> 3;
    cpi->LastFrameSize = cpi->ThisFrameSize;
    cpi->CurrentFrame++;

    if (cpi->pb.RefreshGoldenFrame)
        cpi->FramesTillGfUpdateDue = cpi->GfUpdateInterval;
    if (cpi->FramesTillGfUpdateDue)
        cpi->FramesTillGfUpdateDue--;

    *is_key = (VP6_GetFrameType(&cpi->pb) == BASE_FRAME);

    ClearSysState();
    if (cpi->pass == 1)
        Pass1Output(cpi);

    cpi->GfRecoveryFrame = 0;
    cpi->pb.DataOutputInPtr = cpi->DataOutputBuffer;
    cpi->LastInterError = cpi->InterError;
    cpi->LastIntraError = cpi->IntraError;
    cpi->TotalBitsLeftInClip -= cpi->ThisFrameSize;

    return cpi->ThisFrameSize >> 3;
}

/**
  \brief Stops an encoder: writes the two-pass totals, closes the statistics files and frees the instance.
  \param cpi  The instance (set to NULL).
  \return     1.
*/
// 0x83CE0EC8
int StopEncoder(CP_INSTANCE **cpi)
{
    if (*cpi)
    {
        AvgStats(&(*cpi)->fpmss);
        if ((*cpi)->fpmss.count)
            OutputStats((*cpi)->ss, &(*cpi)->fpmss);

        if ((*cpi)->fs)
            fclose((*cpi)->fs);
        if ((*cpi)->ss)
            fclose((*cpi)->ss);

        VP6_DeleteFragmentInfo(&(*cpi)->pb);
        VP6_DeleteFrameInfo(&(*cpi)->pb);
        EDeleteFragmentInfo(*cpi);
        EDeleteFrameInfo(*cpi);
        VP6_DeleteQuantizer(&(*cpi)->pb.quantizer);
        DeleteFrameInfoInstance(&(*cpi)->pb.frameinfo);
        DeleteCPInstance(cpi);
    }

    return 1;
}

/**
  \brief Saves the rate control state.
  \param cpi    The encoder instance.
  \param state  Receives the state (a VP6_RATE_STATE), or NULL to only get its size.
  \return       The size of the state (104 bytes).
*/
// 0x83CE0FA0
int VPGetState(CP_INSTANCE *cpi, void *state)
{
    VP6_RATE_STATE *State = (VP6_RATE_STATE *)state;
    int i;

    if (State)
    {
        for (i = 0; i < 5; i++)
        {
            State->PriorKeyFrameSize[i] = cpi->PriorKeyFrameSize[i];
            State->PriorKeyFrameDistance[i] = cpi->PriorKeyFrameDistance[i];
        }
        State->CurrentFrame = cpi->CurrentFrame;
        State->LastFrameSize = cpi->LastFrameSize;
        State->DropCount = cpi->DropCount;
        State->KeyFrameCount = cpi->KeyFrameCount;
        State->TotKeyFrameBytes = cpi->TotKeyFrameBytes;
        State->LastKeyFrameSize = cpi->LastKeyFrameSize;
        State->LastKeyFrame = cpi->LastKeyFrame;
        State->TotalByteCount = cpi->TotalByteCount;
        State->ActiveWorstQuality = cpi->Configuration.ActiveWorstQuality;
        State->BpbCorrectionFactor = cpi->BpbCorrectionFactor;
    }

    return sizeof(VP6_RATE_STATE);
}

/**
  \brief Restores the rate control state saved by VPGetState.
  \param cpi    The encoder instance.
  \param state  The state (a VP6_RATE_STATE).
*/
// 0x83CE1058
void VPSetState(CP_INSTANCE *cpi, void *state)
{
    VP6_RATE_STATE *State = (VP6_RATE_STATE *)state;
    int i;

    for (i = 0; i < 5; i++)
    {
        cpi->PriorKeyFrameSize[i] = State->PriorKeyFrameSize[i];
        cpi->PriorKeyFrameDistance[i] = State->PriorKeyFrameDistance[i];
    }
    cpi->CurrentFrame = State->CurrentFrame;
    cpi->LastFrameSize = State->LastFrameSize;
    cpi->DropCount = State->DropCount;
    cpi->KeyFrameCount = State->KeyFrameCount;
    cpi->TotKeyFrameBytes = State->TotKeyFrameBytes;
    cpi->LastKeyFrameSize = State->LastKeyFrameSize;
    cpi->LastKeyFrame = State->LastKeyFrame;
    cpi->TotalByteCount = State->TotalByteCount;
    cpi->BpbCorrectionFactor = State->BpbCorrectionFactor;
    cpi->Configuration.ActiveWorstQuality = State->ActiveWorstQuality;
}

/**
  \brief The encoder's reconstruction decoder.
  \param cpi  The encoder instance.
  \return     Its PB_INSTANCE (the first member).
*/
// 0x83CE1100
PB_INSTANCE *VPGetPB(CP_INSTANCE *cpi)
{
    return &cpi->pb;
}
