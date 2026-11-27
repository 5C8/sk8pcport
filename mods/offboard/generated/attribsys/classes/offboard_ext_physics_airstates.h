// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::offboard_ext_physics_airstates: generated accessors for the "offboard_ext_physics_airstates" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's "physics_airstates"
/// class lacks, as the mod class "offboard_ext_physics_airstates" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same
/// collection keys and parents as Skate 1's physics_airstates rows: construct it with the key you would give
/// Attrib::Gen::physics_airstates. Values sit on the root rows (sk83 row of the same name, else sk83 default).
/// Class key 0xD9D48DFA6706FBEE = Attrib::StringHash64("offboard_ext_physics_airstates"); layout 0 bytes, 4 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_AIRSTATES_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_AIRSTATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "util/PointGraph.h"
#include "physics/physdata.h"
#include "generated/attribsys/classes/offboard_vault_types.h"   // mods/offboard/generated/attribsys/classes (include root mods/offboard)

namespace Attrib {
namespace Gen {

class offboard_ext_physics_airstates : private Attrib::Instance
{
    typedef float TypeOf_MountRunLaunchY;
    typedef float TypeOf_MountRunLaunchZ;
    typedef float TypeOf_MountSprintLaunchY;
    typedef float TypeOf_MountSprintLaunchZ;

public:
    static unsigned __int64 ClassKey()
    {
        return 0xD9D48DFA6706FBEEull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::offboard_ext_physics_airstates");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::offboard_ext_physics_airstates");
    }

    offboard_ext_physics_airstates(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    offboard_ext_physics_airstates(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~offboard_ext_physics_airstates()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xF92BFCF1F71C9361
    const TypeOf_MountRunLaunchY &MountRunLaunchY() const
    {
        const TypeOf_MountRunLaunchY *value = static_cast<const TypeOf_MountRunLaunchY *>(GetAttributePointer(0xF92BFCF1F71C9361ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MountRunLaunchY *>(Attrib::DefaultDataArea(sizeof(TypeOf_MountRunLaunchY)));
    }

    // key 0xBAC43A7A1C428AAF
    const TypeOf_MountRunLaunchZ &MountRunLaunchZ() const
    {
        const TypeOf_MountRunLaunchZ *value = static_cast<const TypeOf_MountRunLaunchZ *>(GetAttributePointer(0xBAC43A7A1C428AAFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MountRunLaunchZ *>(Attrib::DefaultDataArea(sizeof(TypeOf_MountRunLaunchZ)));
    }

    // key 0x0E3C6CBCE1494428
    const TypeOf_MountSprintLaunchY &MountSprintLaunchY() const
    {
        const TypeOf_MountSprintLaunchY *value = static_cast<const TypeOf_MountSprintLaunchY *>(GetAttributePointer(0x0E3C6CBCE1494428ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MountSprintLaunchY *>(Attrib::DefaultDataArea(sizeof(TypeOf_MountSprintLaunchY)));
    }

    // key 0x136FA41A2878E71E
    const TypeOf_MountSprintLaunchZ &MountSprintLaunchZ() const
    {
        const TypeOf_MountSprintLaunchZ *value = static_cast<const TypeOf_MountSprintLaunchZ *>(GetAttributePointer(0x136FA41A2878E71Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MountSprintLaunchZ *>(Attrib::DefaultDataArea(sizeof(TypeOf_MountSprintLaunchZ)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_AIRSTATES_H
