// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The unlockable section's bulk-build unit (unlockable_lib.obj, which compiled UnlockableLocationMan.cpp):
/// the list of the compiler-generated functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module unlockable_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in unlockable_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/unlockable/UnlockableLocationMan.cpp"

// The functions below were emitted by the compiler (PDB: compiler generated, no source line): the
// implicit destructors of the fixed_hash_map UnlockableLocationMan keeps its environment instance
// contexts in (mUnlockableEnviroInstanceContextMap) and of its hash_map base. EASTL declares neither.
// 0x8309FA18: eastl::hash_map<unsigned __int64,Sk8::UnlockableLocationMan::tUnlockableEnviroInstanceContext,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::fixed_hashtable_allocator<130,24,128,8,0,0,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x8309FD80: eastl::fixed_hash_map<unsigned __int64,Sk8::UnlockableLocationMan::tUnlockableEnviroInstanceContext,128,129,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// The unit's other compiler output: the vector deleting destructor of Sk8::UnlockableLocationMan
// (0x830A00A8).
