// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The rwstdc bulk-build unit (BB_runtime.rwstdc.obj): its sources compiled
/// as one translation unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives module
// BB_runtime.rwstdc.cpp (rwstdc.lib) the sources below (DBI module source list). Order: the address of each
// member's first function in the module's line table (a bulk unit emits its members' code in
// include order); members with no code there sit at their alphabetical place. On the Xbox these
// sources were one translation unit: file statics are shared and the dynamic initializers run in
// this order.
#include "packages/rwstdc/1.02.00/source/rwcrc16.cpp"
#include "packages/rwstdc/1.02.00/source/rwcrc32.cpp"
#include "packages/rwstdc/1.02.00/source/rwmemfill.cpp"
#include "packages/rwstdc/1.02.00/source/rwmemory.cpp"
#include "packages/rwstdc/1.02.00/source/rwstdstring.cpp"
#include "packages/rwstdc/1.02.00/source/rwstringconvert.cpp"
#include "packages/rwstdc/1.02.00/source/rwstringn.cpp"
#include "packages/rwstdc/1.02.00/source/rwstringparse.cpp"
#include "packages/rwstdc/1.02.00/source/rwstringprint.cpp"
#include "packages/rwstdc/1.02.00/source/rwwstring.cpp"
#include "packages/rwstdc/1.02.00/source/rwwstringconvert.cpp"
#include "packages/rwstdc/1.02.00/source/rwwstringn.cpp"
#include "packages/rwstdc/1.02.00/source/rwwstringparse.cpp"
#include "packages/rwstdc/1.02.00/source/rwwstringprint.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/rwstdc/1.02.00/source/host/xenon/rwmemcpy.cpp"
#else
#include "packages/rwstdc/1.02.00/source/host/generic/rwmemcpy.cpp"   // PC twin
#endif
