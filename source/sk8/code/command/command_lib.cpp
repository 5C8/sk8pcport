// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The command library's bulk-build unit (command_lib.obj): compiles commandData.cpp and
/// CommandManager.cpp as one translation unit (against the game's precompiled header,
/// sk8\code\pch.h, which the tree does not have). Below: the compiler-generated functions the PDB
/// attributes to the unit.

// The original is sk8\code\command\command_lib.cpp (PDB). The include order is the one the binary
// shows (function addresses and dynamic initializer order; Rewrite\bulkunits.tsv).
#include "sk8/code/command/commandData.cpp"
#include "sk8/code/command/CommandManager.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82A158D8: Sk8::ValueSyncToken<unsigned int>::~ValueSyncToken (compiler-generated)
// 0x82A188E0: eastl::map<unsigned int,Sk8::ICommandReceiver *,eastl::less<unsigned int>,eastl::fixed_node_pool<24,57,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82A18AA0: eastl::fixed_map<unsigned int,Sk8::ICommandReceiver *,57,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// The unit's other compiler output: the scalar deleting destructor of ValueSyncToken<unsigned int>.
