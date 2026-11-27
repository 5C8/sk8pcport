// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The rwxml bulk-build unit (BB_runtime.rwxml.obj): its sources compiled
/// as one translation unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives module
// BB_runtime.rwxml.cpp (rwxml.lib) the sources below (DBI module source list). Order: the address of each
// member's first function in the module's line table (a bulk unit emits its members' code in
// include order); members with no code there sit at their alphabetical place. On the Xbox these
// sources were one translation unit: file statics are shared and the dynamic initializers run in
// this order.
#include "packages/rwxml/1.01.00/source/rwparser.cpp"
#include "packages/rwxml/1.01.00/source/rwwriter.cpp"
