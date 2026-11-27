// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's configuration: COMP_CONFIG_VP6, its MODE and END_USAGE settings, and the function that fills
/// in the defaults.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: the three types are the Skate 1 PDB's
/// (moved here from the former global PDB type header; fe_lib uses them through rwmovie's VideoEncoder_Vp6::SetupCompressionConfig);
/// Skate 2's file lists show comp_config.cpp, which defines comp_config_default_vp6, including this header and not
/// comp_interface.h. Placement of the types in this header rather than comp_interface.h is an inference (UNPROVEN).

#ifndef VP6_VP60_COMP_INTERFACE_H
#define VP6_VP60_COMP_INTERFACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

/// Encoding speed / quality trade-off; the two-pass modes are the passes of a two-pass encode.
enum MODE
{
    MODE_REALTIME = 0,
    MODE_GOODQUALITY = 1,
    MODE_BESTQUALITY = 2,
    MODE_FIRSTPASS = 3,
    MODE_SECONDPASS = 4,
};

/// What the stream is for: streamed from a server (buffer model applies) or played back from a local file.
enum END_USAGE
{
    USAGE_STREAM_FROM_SERVER = 0,
    USAGE_LOCAL_FILE_PLAYBACK = 1,
};

/// Configuration of a VP6 encoder instance (1712 bytes): StartEncoder and ChangeEncoderConfig take it;
/// comp_config_default_vp6 fills in the defaults.
struct COMP_CONFIG_VP6
{
    unsigned int FrameSize;
    unsigned int TargetBitRate;
    unsigned int FrameRate;
    unsigned int KeyFrameFrequency;
    unsigned int KeyFrameDataTarget;
    unsigned int Quality;
    int AllowDF;
    int QuickCompress;
    int AutoKeyFrameEnabled;
    int AutoKeyFrameThreshold;
    unsigned int MinimumDistanceToKeyFrame;
    int ForceKeyFrameEvery;
    int NoiseSensitivity;
    int AllowSpatialResampling;
    unsigned int HScale;
    unsigned int HRatio;
    unsigned int VScale;
    unsigned int VRatio;
    unsigned int ScalingMode;
    unsigned int Interlaced;
    int FixedQ;
    int StartingBufferLevel;
    int OptimalBufferLevel;
    int DropFramesWaterMark;
    int ResampleDownWaterMark;
    int ResampleUpWaterMark;
    int OutputFrameRate;
    int Speed;
    int ErrorResilientMode;
    int Profile;
    int DisableGolden;
    int VBMode;
    unsigned int BestAllowedQ;
    int UnderShootPct;
    int MaxAllowedDatarate;
    int MaximumBufferSize;
    int TwoPassVBREnabled;
    int TwoPassVBRBias;
    int TwoPassVBRMaxSection;
    int TwoPassVBRMinSection;
    int Pass;
    MODE Mode;
    END_USAGE EndUsage;
    char FirstPassFile[512];
    char SettingsFile[512];
    char RootDirectory[512];
    int PlaceHolder;
};

// C++ linkage (?comp_config_default_vp6@@YAXPAUCOMP_CONFIG_VP6@@@Z), unlike the encoder interface functions.
void comp_config_default_vp6(COMP_CONFIG_VP6 *pcc);

#endif // VP6_VP60_COMP_INTERFACE_H
