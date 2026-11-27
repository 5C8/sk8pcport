// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The pegasus instance types: their names and asset types (the 32-bit hash of the name).

#include "pegasus/instancetypes.h"
#include "rw/core/hash/hash.h"

namespace pegasus {

/// Defines the asset type of an instance type: the hash of its name, computed when the program starts.
#define PEGASUS_DEFINE_INSTANCE_ASSET_TYPE(type) \
    const unsigned int kAssetType_Instance_##type = rw::RwHash32String(kInstanceType_##type, rw::RWHASH32_INIT);

// (One line: the PDB puts every dynamic initializer on line 13. The names are defined below, so the
// initializers read them from memory, as in the binary.)
#line 13
PEGASUS_DEFINE_INSTANCE_ASSET_TYPE(Marquee) PEGASUS_DEFINE_INSTANCE_ASSET_TYPE(CreateACharacter) PEGASUS_DEFINE_INSTANCE_ASSET_TYPE(LivingWorld) PEGASUS_DEFINE_INSTANCE_ASSET_TYPE(Environment) PEGASUS_DEFINE_INSTANCE_ASSET_TYPE(Trigger) PEGASUS_DEFINE_INSTANCE_ASSET_TYPE(Prop)

const char *const kInstanceType_Marquee = "Instance_Marquee";
const char *const kInstanceType_CreateACharacter = "Instance_CreateACharacter";
const char *const kInstanceType_LivingWorld = "Instance_LivingWorld";
const char *const kInstanceType_Environment = "Instance_Environment";
const char *const kInstanceType_Trigger = "Instance_Trigger";
const char *const kInstanceType_Prop = "Instance_Prop";

} // namespace pegasus
