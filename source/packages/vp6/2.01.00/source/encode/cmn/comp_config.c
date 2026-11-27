// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The default VP6 encoder configuration.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (the parameter name
/// is Skate 2's).

#include <string.h>

#include "vp6/vp60_comp_interface.h"

/**
  \brief Fills an encoder configuration with the defaults: 300 kbit/s at 30 frames per second, quality 56, a key
         frame at least every 120 frames, good-quality mode streamed from a server, no scaling; the -999 values mean
         "not set" (the encoder then picks the setting itself).
  \param pcc  The configuration to fill.
*/
// 0x83CDF7B8
void comp_config_default_vp6(COMP_CONFIG_VP6 *pcc)
{
    pcc->MinimumDistanceToKeyFrame = 8;
    pcc->KeyFrameFrequency = 120;
    pcc->Quality = 56;
    pcc->ForceKeyFrameEvery = 120;
    pcc->TargetBitRate = 300;
    pcc->ResampleDownWaterMark = 35;
    pcc->DropFramesWaterMark = 20;
    pcc->ResampleUpWaterMark = 45;
    pcc->StartingBufferLevel = 4;
    pcc->OptimalBufferLevel = 5;
    pcc->OutputFrameRate = 30;
    pcc->Speed = 4;
    pcc->BestAllowedQ = 4;
    pcc->AutoKeyFrameEnabled = 1;
    pcc->HScale = 1;
    pcc->HRatio = 1;
    pcc->VScale = 1;
    pcc->VRatio = 1;
    pcc->Mode = MODE_GOODQUALITY;
    pcc->MaximumBufferSize = 6;
    pcc->TwoPassVBRBias = 70;
    pcc->TwoPassVBRMaxSection = 400;
    pcc->FrameSize = 0;
    pcc->FrameRate = 0;
    pcc->KeyFrameDataTarget = 0;
    pcc->AllowDF = 0;
    pcc->AutoKeyFrameThreshold = 90;
    pcc->NoiseSensitivity = 0;
    pcc->AllowSpatialResampling = 0;
    pcc->ScalingMode = 0;
    pcc->Interlaced = 0;
    pcc->FixedQ = 0;
    pcc->ErrorResilientMode = 0;
    pcc->Profile = 0;
    pcc->DisableGolden = 0;
    pcc->UnderShootPct = 90;
    pcc->MaxAllowedDatarate = 100;
    pcc->TwoPassVBRMinSection = 40;
    pcc->EndUsage = USAGE_STREAM_FROM_SERVER;
    pcc->QuickCompress = -999;
    pcc->Pass = -999;
    pcc->VBMode = -999;
    pcc->TwoPassVBREnabled = -999;
    pcc->SettingsFile[0] = 0;
    pcc->RootDirectory[0] = 0;
    strncpy(pcc->FirstPassFile, "firstpass.fpf", 512);
}
