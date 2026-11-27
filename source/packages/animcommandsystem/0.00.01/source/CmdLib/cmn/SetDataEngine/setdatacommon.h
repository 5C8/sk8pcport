// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Set data common header of animcommandsystem (0.00.01\source\CmdLib\cmn\SetDataEngine).
///
/// Recreated (files1): the PDB names it in the file lists of 1 module (AnimCommandSystem_lib.obj), but no
/// function or line record of the binary comes from it, so no code from it survives. Its declarations and
/// includes are unknown (the PDB keeps no type source lines). The job data records below are types the PDB
/// has without a source line; they are here for the name of their job namespace.

#ifndef ANIMCOMMANDSYSTEM_SETDATAENGINE_SETDATACOMMON_H
#define ANIMCOMMANDSYSTEM_SETDATAENGINE_SETDATACOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

namespace AnimCmdSys {
namespace setData {

struct SetOpData;

/// SetDataEngine job header and op record (16-byte aligned).
struct __declspec(align(16)) SetJobData
{
    unsigned int numSetDataOps;
    unsigned short numBones;
    SetOpData *jobData;
};

struct __declspec(align(16)) SetOpData
{
    unsigned char cmdtype;
    unsigned int InputPtr;
    unsigned int OutputPtr;
    unsigned char numUnits;
    unsigned int extraOutput;
    bool IsSQTData;
};

} // namespace setData
} // namespace AnimCmdSys

#endif // ANIMCOMMANDSYSTEM_SETDATAENGINE_SETDATACOMMON_H
