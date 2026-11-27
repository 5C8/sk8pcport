// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::offboard_ext_physics_skeleton: generated accessors for the "offboard_ext_physics_skeleton" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's "physics_skeleton"
/// class lacks, as the mod class "offboard_ext_physics_skeleton" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same
/// collection keys and parents as Skate 1's physics_skeleton rows: construct it with the key you would give
/// Attrib::Gen::physics_skeleton. Values sit on the root rows (sk83 row of the same name, else sk83 default).
/// Class key 0x9B7D9ECDF4A675E2 = Attrib::StringHash64("offboard_ext_physics_skeleton"); layout 0 bytes, 4 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_SKELETON_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_SKELETON_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "util/pointgraph.h"
#include "physics/physdata.h"
#include "generated/attribsys/classes/offboard_vault_types.h"   // mods/offboard/generated/attribsys/classes (include root mods/offboard)

namespace Attrib {
namespace Gen {

class offboard_ext_physics_skeleton : private Attrib::Instance
{
    typedef float TypeOf_SkateRootCapsuleLength;
    typedef float TypeOf_SkateRootCapsuleRadius;
    typedef float TypeOf_SkateRootDriveStr;
    typedef float TypeOf_SkateRootYOffset;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x9B7D9ECDF4A675E2ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::offboard_ext_physics_skeleton");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::offboard_ext_physics_skeleton");
    }

    offboard_ext_physics_skeleton(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    offboard_ext_physics_skeleton(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~offboard_ext_physics_skeleton()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x5E43A9EBD2BEBBDE
    const TypeOf_SkateRootCapsuleLength &SkateRootCapsuleLength() const
    {
        const TypeOf_SkateRootCapsuleLength *value = static_cast<const TypeOf_SkateRootCapsuleLength *>(GetAttributePointer(0x5E43A9EBD2BEBBDEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SkateRootCapsuleLength *>(Attrib::DefaultDataArea(sizeof(TypeOf_SkateRootCapsuleLength)));
    }

    // key 0x7E90113B05BACDA6
    const TypeOf_SkateRootCapsuleRadius &SkateRootCapsuleRadius() const
    {
        const TypeOf_SkateRootCapsuleRadius *value = static_cast<const TypeOf_SkateRootCapsuleRadius *>(GetAttributePointer(0x7E90113B05BACDA6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SkateRootCapsuleRadius *>(Attrib::DefaultDataArea(sizeof(TypeOf_SkateRootCapsuleRadius)));
    }

    // key 0x7D9DA127EDF84236
    const TypeOf_SkateRootDriveStr &SkateRootDriveStr() const
    {
        const TypeOf_SkateRootDriveStr *value = static_cast<const TypeOf_SkateRootDriveStr *>(GetAttributePointer(0x7D9DA127EDF84236ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SkateRootDriveStr *>(Attrib::DefaultDataArea(sizeof(TypeOf_SkateRootDriveStr)));
    }

    // key 0x31BD1D8686684E85
    const TypeOf_SkateRootYOffset &SkateRootYOffset() const
    {
        const TypeOf_SkateRootYOffset *value = static_cast<const TypeOf_SkateRootYOffset *>(GetAttributePointer(0x31BD1D8686684E85ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SkateRootYOffset *>(Attrib::DefaultDataArea(sizeof(TypeOf_SkateRootYOffset)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_SKELETON_H
