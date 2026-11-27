// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Instance types header of pegasus (0.0.22\include\pegasus).
///
/// Recreated (files1): the PDB names it in the file lists of 53 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef PEGASUS_INSTANCETYPES_H
#define PEGASUS_INSTANCETYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/instancedata.h"

namespace pegasus {

/// Names of the instance types and their asset types (rw::RwHash32String of the name), defined in
/// src/instancetypes.cpp.
extern const char *const kInstanceType_Marquee;
extern const char *const kInstanceType_CreateACharacter;
extern const char *const kInstanceType_LivingWorld;
extern const char *const kInstanceType_Environment;
extern const char *const kInstanceType_Trigger;
extern const char *const kInstanceType_Prop;

extern const unsigned int kAssetType_Instance_Marquee;
extern const unsigned int kAssetType_Instance_CreateACharacter;
extern const unsigned int kAssetType_Instance_LivingWorld;
extern const unsigned int kAssetType_Instance_Environment;
extern const unsigned int kAssetType_Instance_Trigger;
extern const unsigned int kAssetType_Instance_Prop;

} // namespace pegasus
#endif // PEGASUS_INSTANCETYPES_H
