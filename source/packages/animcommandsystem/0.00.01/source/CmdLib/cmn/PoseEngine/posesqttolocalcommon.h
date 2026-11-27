// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pose sqt to local common header of animcommandsystem (0.00.01\source\CmdLib\cmn\PoseEngine).
///
/// Recreated (files1): the PDB names it in the file lists of 1 module (AnimCommandSystem_lib.obj), but no
/// function or line record of the binary comes from it, so no code from it survives. Its declarations and
/// includes are unknown (the PDB keeps no type source lines). The job data records below are types the PDB
/// has without a source line; they are here for the name of their job namespace.

#ifndef ANIMCOMMANDSYSTEM_POSEENGINE_POSESQTTOLOCALCOMMON_H
#define ANIMCOMMANDSYSTEM_POSEENGINE_POSESQTTOLOCALCOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

namespace AnimCmdSys {
namespace poseSQTtoLocal {

struct SQTtoLocalOpData
{
    unsigned int SQTInput;
    unsigned int MatrixOutput;
    unsigned int extraOutput;
    unsigned int Padding;
};

} // namespace poseSQTtoLocal
} // namespace AnimCmdSys

#endif // ANIMCOMMANDSYSTEM_POSEENGINE_POSESQTTOLOCALCOMMON_H
