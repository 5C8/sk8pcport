// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The trigger volume bulk-build unit (triggervolume_lib.obj, sk8/code/trigger): compiles the
/// trigger volume sources as one translation unit. Below: the compiler-generated functions the PDB
/// attributes to the unit.

// The original is sk8\code\trigger\triggervolume_lib.cpp (PDB). The include order is the one the
// binary shows (.rdata order of the sources' __FILE__ strings, dynamic initializer order, function
// addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/trigger/triggervolumetemporarygroup.cpp"
#include "sk8/code/trigger/triggervolumemessagegroup.cpp"
#include "sk8/code/trigger/triggervolumegroup.cpp"
#include "sk8/code/trigger/triggervolumemanager.cpp"
#include "sk8/code/trigger/triggervolumeutils.cpp"
#include "sk8/code/trigger/triggervolumeocttree.cpp"
#include "sk8/code/trigger/triggervolumedebugmenu.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83092E20: eastl::fixed_vector<Sk8::cTriggerVolumeTemporaryGroup *,16,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x830931F0: eastl::fixed_vector<cMenuItem *,16,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x83093818: eastl::map<unsigned __int64,pegasus::tTriggerInstance const *,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,256,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x830943C8: eastl::fixed_map<unsigned __int64,pegasus::tTriggerInstance const *,256,1,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// The unit's other compiler output: the scalar deleting destructors of its classes
// (cManagedOctTree<tTriggerInstance const *,256>, the trigger volume groups, tree, manager and debug
// menu) and the atexit destructors (0x84332038..0x84332338) of the 25 console variables that the
// unit's sources and the headers they include define as statics (kDefaultTemporaryTriggerRenderState,
// the kShow*TriggerVolume* switches, TriggerVolumeUtils sizes, kDoOBBTest, audio and back end settings).
