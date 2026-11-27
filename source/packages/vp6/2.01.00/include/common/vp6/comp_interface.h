// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder ("compressor") interface: library setup, encoder instances, configuration and settings, and
/// frame encoding from YUV.
/// The vp6 libraries shipped without debug info, so this header was rebuilt from the binary (vfwcomp_if.c and
/// Comp_Globals.c of vp6encode) and the Skate 2 PDB (vp6 2.02.01: parameter names, C_SETTING,
/// YUV_INPUT_BUFFER_CONFIG); which public header held each declaration is an inference (UNPROVEN). The functions
/// have C linkage (unmangled in the binary) although the library was compiled as C++.

#ifndef VP6_COMP_INTERFACE_H
#define VP6_COMP_INTERFACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"
#include "vp6/vp60_comp_interface.h"

/// An encoder instance (48000 bytes in vp6 2.02.01), private to the library: created by StartEncoder. Its first
/// member is the PB_INSTANCE that reconstructs the coded frames.
struct CP_INSTANCE;
struct PB_INSTANCE;

/// Settings of ChangeCompressorSetting: force a key frame, a fixed quantizer (0-63), the first-pass file,
/// C_SET_EXPERIMENTAL_MIN to C_SET_EXPERIMENTAL_MAX (256 experimental values), test mode, internal size ("%d %d
/// %d %d" string), recovery / golden frame. This version ignores C_SET_FIRSTPASS_FILE, C_SET_CHECKPROTECT and
/// C_SET_REFERENCEFRAME.
enum C_SETTING
{
    C_SET_KEY_FRAME = 0,
    C_SET_FIXED_Q = 1,
    C_SET_FIRSTPASS_FILE = 2,
    C_SET_EXPERIMENTAL_MIN = 3,
    C_SET_EXPERIMENTAL_MAX = 258,
    C_SET_CHECKPROTECT = 259,
    C_SET_TESTMODE = 260,
    C_SET_INTERNAL_SIZE = 261,
    C_SET_RECOVERY_FRAME = 262,
    C_SET_REFERENCEFRAME = 263,
    C_SET_GOLDENFRAME = 264,
};

/// A YUV 4:2:0 frame to encode (36 bytes): plane sizes, strides and plane pointers. EncodeFrameYuv copies it into
/// the encoder instance.
struct YUV_INPUT_BUFFER_CONFIG
{
    int YWidth;
    int YHeight;
    int YStride;
    int UVWidth;
    int UVHeight;
    int UVStride;
    char *YBuffer;
    char *UBuffer;
    char *VBuffer;
};

#ifdef __cplusplus
extern "C" {
#endif

void VPEInitLibrary();
void VPEDeInitLibrary();

int StartEncoder(CP_INSTANCE **cpi, COMP_CONFIG_VP6 *CompConfig);
int StopEncoder(CP_INSTANCE **cpi);

void ChangeEncoderConfig(CP_INSTANCE *cpi, COMP_CONFIG_VP6 *CompConfig);
void ChangeCompressorSetting(CP_INSTANCE *cpi, C_SETTING Setting, int Value);

/// Encodes one frame into OutPutPtr; returns the size of the coded frame and sets *is_key for a key frame.
unsigned int EncodeFrameYuv(CP_INSTANCE *cpi, YUV_INPUT_BUFFER_CONFIG *YuvInputData, unsigned char *OutPutPtr,
                            unsigned int *is_key);

// The encoder's rate-control state (104 bytes; the state type is not in either PDB): VPGetState copies it to
// state when state is not NULL and returns its size, VPSetState restores it.
int VPGetState(CP_INSTANCE *cpi, void *state);
void VPSetState(CP_INSTANCE *cpi, void *state);

/// The encoder's reconstruction decoder instance (its first member, so the function is a bare return).
PB_INSTANCE *VPGetPB(CP_INSTANCE *cpi);

#ifdef __cplusplus
}
#endif

#endif // VP6_COMP_INTERFACE_H
