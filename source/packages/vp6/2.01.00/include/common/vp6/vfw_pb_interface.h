// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 decoder ("playback", PB) interface: library setup, decoder instances, frame decoding to YUV (on the
/// calling thread or as EA::Jobs jobs) and decoder parameters.
/// The vp6 libraries shipped without debug info, so this header was rebuilt from the binary (vfwpbdll_if.c and
/// pb_globals.c of vp6decode) and the Skate 2 PDB (vp6 2.02.01: parameter names, PB_COMMAND_TYPE); which public
/// header held each declaration is an inference (UNPROVEN). The functions have C linkage (unmangled in the binary)
/// although the library was compiled as C++.

#ifndef VP6_VFW_PB_INTERFACE_H
#define VP6_VFW_PB_INTERFACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job_manager/job_affinity.h"
#include "vp6/codec_common_interface.h"
#include "vp6/type_aliases.h"

namespace EA {
namespace Jobs {

class JobScheduler;

} // namespace Jobs
} // namespace EA

/// A decoder instance (19396 bytes in vp6 2.02.01), private to the library: created by VP6_StartDecoder.
struct PB_INSTANCE;

/// Parameters of VP6_GetPbParam / VP6_SetPbParam. This version handles PBC_SET_POSTPROC (the post-processing
/// level; setting it to 9 is ignored) and asserts on PBC_SET_REFERENCEFRAME and PBC_SET_ADDNOISE.
enum PB_COMMAND_TYPE
{
    PBC_SET_POSTPROC = 0,
    PBC_SET_CPUFREE = 1,
    PBC_MAX_PARAM = 2,
    PBC_SET_TESTMODE = 3,
    PBC_SET_PBSTRUCT = 4,
    PBC_SET_BLACKCLAMP = 5,
    PBC_SET_WHITECLAMP = 6,
    PBC_SET_REFERENCEFRAME = 7,
    PBC_SET_DEINTERLACEMODE = 8,
    PBC_SET_ADDNOISE = 9,
};

/// Called by the decode job when a frame is decoded: the frame number VP6_DecodeFrameToYUV_JOB was given, the
/// decoded YUV frame and its size, and the three user data pointers. (The typedef name is a reconstruction: the PDBs
/// show only the pointer type.)
typedef void (*VP6_DECODE_CALLBACK)(int frameNumber, char *YUVBuffer, int srcWidth, int srcHeight, void *userData1,
                                    void *userData2, void *userData3);

#ifdef __cplusplus
extern "C" {
#endif

/// The decoder's version string ("6.1.0.5").
const char *VP60D_GetVersionNumber();

void VP6_VPInitLibrary();
void VP6_VPDeInitLibrary();

int VP6_StartDecoder(PB_INSTANCE **pbi, unsigned int ImageWidth, unsigned int ImageHeight, bool useSPU,
                     EA::Jobs::JobScheduler *jobScheduler, EA::Jobs::JobAffinity jobAffinity);
int VP6_StopDecoder(PB_INSTANCE **pbi);

void VP6_GetPbParam(PB_INSTANCE *pbi, PB_COMMAND_TYPE Command, unsigned int *Parameter);
void VP6_SetPbParam(PB_INSTANCE *pbi, PB_COMMAND_TYPE Command, unsigned int Parameter);

void VP6_GetYUVConfig(PB_INSTANCE *pbi, YUV_BUFFER_CONFIG *YuvConfig);

int VP6_DecodeFrameToYUV(PB_INSTANCE *pbi, char *VideoBufferPtr, unsigned int ByteCount, unsigned int ImageWidth,
                         unsigned int ImageHeight);
int VP6_DecodeFrameToYUV_JOB(PB_INSTANCE *pbi, char *VideoBufferPtr, unsigned int ByteCount, unsigned int ImageWidth,
                             unsigned int ImageHeight, int frameNumber, VP6_DECODE_CALLBACK decodeCallbackFcn,
                             void *cbUserData1, void *cbUserData2, void *cbUserData3);

unsigned char *VP6_GetPtrToYPlane(PB_INSTANCE *pbi);
unsigned char *VP6_GetPtrToUPlane(PB_INSTANCE *pbi);
unsigned char *VP6_GetPtrToVPlane(PB_INSTANCE *pbi);

#ifdef __cplusplus
}
#endif

#endif // VP6_VFW_PB_INTERFACE_H
