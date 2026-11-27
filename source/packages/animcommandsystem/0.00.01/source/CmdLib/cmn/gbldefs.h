// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Global definitions header of animcommandsystem (0.00.01\source\CmdLib\cmn): limits and flags the
/// system's sources share.
///
/// Recreated (files1): the PDB names it in the file lists of 1 module (AnimCommandSystem_lib.obj), but no
/// function or line record of the binary comes from it, so no code from it survives. Its declarations and
/// includes are unknown (the PDB keeps no type source lines). misc41: the constants below were defined in
/// both animcommandsystem.cpp and userCmdsCmdBuff.cpp (and used by sqtEngine.cpp), which the unity build
/// compiles as one TU; this header is their likely home (placement UNPROVEN).

#ifndef ANIMCOMMANDSYSTEM_CMN_GBLDEFS_H
#define ANIMCOMMANDSYSTEM_CMN_GBLDEFS_H

#if defined _MSC_VER
    #pragma once
#endif

// Flag on an n-blend input location (n-blend list SQT ids): the location is a fixed SQT buffer.
#define ACS_NBLEND_FIXED_SQT 0x80000000

namespace AnimCmdSys {

enum
{
    kMaxBonesPerCharacter = 160,    // bones of a character's skeleton
    kMaxReuseBufferCmds = 8         // reuse buffer commands in one command set
};

} // namespace AnimCmdSys

#endif // ANIMCOMMANDSYSTEM_CMN_GBLDEFS_H
