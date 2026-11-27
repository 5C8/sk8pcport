// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The EASTL bulk-build unit (BB_runtime.obj): its sources compiled
/// as one translation unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives module
// BB_runtime.obj (EASTL.lib) the sources below (DBI module source list). Order: the address of each
// member's first function in the module's line table (a bulk unit emits its members' code in
// include order); members with no code there sit at their alphabetical place. On the Xbox these
// sources were one translation unit: file statics are shared and the dynamic initializers run in
// this order.
#include "packages/EASTL/1.05.01/source/allocator.cpp"
#include "packages/EASTL/1.05.01/source/assert.cpp"
#include "packages/EASTL/1.05.01/source/fixed_pool.cpp"
#include "packages/EASTL/1.05.01/source/hashtable.cpp"
#include "packages/EASTL/1.05.01/source/intrusive_list.cpp"
#include "packages/EASTL/1.05.01/source/red_black_tree.cpp"
#include "packages/EASTL/1.05.01/source/string.cpp"   // no code in the final build
