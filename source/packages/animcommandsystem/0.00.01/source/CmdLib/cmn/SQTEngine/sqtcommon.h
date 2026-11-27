// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sqt common header of animcommandsystem (0.00.01\source\CmdLib\cmn\SQTEngine).
///
/// Recreated (files1): the PDB names it in the file lists of 1 module (AnimCommandSystem_lib.obj), but no
/// function or line record of the binary comes from it, so no code from it survives. Its declarations and
/// includes are unknown (the PDB keeps no type source lines). The job data records below are types the PDB
/// has without a source line; they are here for the name of their job namespace.

#ifndef ANIMCOMMANDSYSTEM_SQTENGINE_SQTCOMMON_H
#define ANIMCOMMANDSYSTEM_SQTENGINE_SQTCOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

namespace AnimCmdSys {
namespace sqtBlendSQTs {

struct SQTOpData;

/// SQTProcessEngine job header and op record for blending SQT (scale, quaternion, translation) poses.
struct SQTJobData
{
    unsigned int numSQTOps;
    unsigned short numBones;
    unsigned short TrajNode;
    int *BoneMirrorList;
    SQTOpData *jobData;
};

struct SQTOpData
{
    unsigned int SQTInput1;
    unsigned int SQTInput2;
    unsigned int SQTOutput;
    unsigned int extraOutput;
    unsigned int NBlendSQTPtrs[5];
    unsigned int NBlendCoefList;
    float alpha;
    unsigned char cmdtype;
    unsigned char ArbitraryShort;
    unsigned short ArbitraryInt;
};

} // namespace sqtBlendSQTs
} // namespace AnimCmdSys

#endif // ANIMCOMMANDSYSTEM_SQTENGINE_SQTCOMMON_H
