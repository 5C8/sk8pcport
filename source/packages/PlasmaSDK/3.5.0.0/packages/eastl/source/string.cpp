// (c) Electronic Arts. All Rights Reserved.

/// \file
/// String source of PlasmaSDK (3.5.0.0\packages\eastl\source): definition of string template for EABaseTypes.
///
/// Recreated (files1): the PDB names it in the file list of the
/// BB_runtime.PlasmaSDK_main.cpp.aNsoF0oIXrQH91dHT9TdDg.obj bulk-build unit, but no function, line record,
/// __FILE__ string or initializer of the binary comes from it (empty in this build, or all of it inlined into
/// other files). It holds gEmptyString, which the PDB gives that unit without a source line. A newer version is in the references: Extra AE
/// Stuff\Code\fifa\gamemodes\extern\EABaseTypes\1.07.00-fifa.01\source\string.cpp.

#include "eastl/string.h"
#include "string.h"

// No PDB source line; formerly in the generator's copy of the unit file (bb_runtime.plasmasdk_main.cpp).
namespace plasma_eastl {

// gpEmptyBucketArray (0x844914B4), which the PDB also gives this unit, is defined in
// eastl/source/hashtable.cpp.

/// The shared empty string (eastl/string.h: GetEmptyString returns its address); zero, in .data
/// (0x845E080C).
unsigned int gEmptyString = 0;

} // namespace plasma_eastl
