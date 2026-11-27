// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AnimCommandSystem_lib: the anim command system sources (command buffers and the user command
/// interface, data buffers, the fetch/pose/SQT/set-data job engines, batched memcpy jobs and the
/// SQT/pose anim tools) compiled as one translation unit.

// The original is packages\animcommandsystem\0.00.01\source\animcommandsystem_lib.cpp (PDB). The
// include order is the one the binary shows (.rdata order of the sources' __FILE__ strings, function
// addresses; Rewrite\bulkunits.tsv); animtools.cpp and usercmds.cpp have no code, data or __FILE__
// string, so nothing places them: they come last.
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/userCmdsCmdBuff.cpp"
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/animcommandsystem.cpp"
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/dataBuf.cpp"
#include "packages/animcommandsystem/0.00.01/source/animlib/cmn/animtoolsSQT.cpp"
#include "packages/animcommandsystem/0.00.01/source/animlib/cmn/animtoolspose.cpp"
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/cmdSys.cpp"
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/PoseEngine/poseEngine.cpp"
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/SQTEngine/sqtEngine.cpp"
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/FetchEngine/fetchEngine.cpp"
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/SetDataEngine/setDataEngine.cpp"
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/batchedmemcpy.cpp"
#include "packages/animcommandsystem/0.00.01/source/animlib/cmn/animtools.cpp"
#include "packages/animcommandsystem/0.00.01/source/CmdLib/cmn/usercmds.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x8378DE28: AnimCmdSys::SQTDataInternal::SQTDataInternal (compiler-generated)
// 0x8378DE30: AnimCmdSys::SQTDataInternal::operator=(const AnimCmdSys::SQTDataInternal &) (compiler-generated)
// 0x837915D8: eastl::fixed_vector_allocator<4,188,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<4,188,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x837A6FC0: eastl::fixed_vector<void *,188,1,eastl::allocator>::~fixed_vector (compiler-generated)
// The unit's other compiler output: the scalar deleting destructors of its classes and the atexit
// destructor of gMemMutex.
