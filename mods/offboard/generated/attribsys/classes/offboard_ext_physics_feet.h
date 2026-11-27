// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::offboard_ext_physics_feet: generated accessors for the "offboard_ext_physics_feet" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's "physics_feet"
/// class lacks, as the mod class "offboard_ext_physics_feet" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same
/// collection keys and parents as Skate 1's physics_feet rows: construct it with the key you would give
/// Attrib::Gen::physics_feet. Values sit on the root rows (sk83 row of the same name, else sk83 default).
/// Class key 0x57B1582A57CEB324 = Attrib::StringHash64("offboard_ext_physics_feet"); layout 0 bytes, 2 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_FEET_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_FEET_H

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

class offboard_ext_physics_feet : private Attrib::Instance
{
    typedef float TypeOf_LandingOnDeckEffectScalar;
    typedef float TypeOf_LandingOnDeckOffset;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x57B1582A57CEB324ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::offboard_ext_physics_feet");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::offboard_ext_physics_feet");
    }

    offboard_ext_physics_feet(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    offboard_ext_physics_feet(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~offboard_ext_physics_feet()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xD5E239291AA44155
    const TypeOf_LandingOnDeckEffectScalar &LandingOnDeckEffectScalar() const
    {
        const TypeOf_LandingOnDeckEffectScalar *value = static_cast<const TypeOf_LandingOnDeckEffectScalar *>(GetAttributePointer(0xD5E239291AA44155ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LandingOnDeckEffectScalar *>(Attrib::DefaultDataArea(sizeof(TypeOf_LandingOnDeckEffectScalar)));
    }

    // key 0x62A60BAEAE01ED89
    const TypeOf_LandingOnDeckOffset &LandingOnDeckOffset() const
    {
        const TypeOf_LandingOnDeckOffset *value = static_cast<const TypeOf_LandingOnDeckOffset *>(GetAttributePointer(0x62A60BAEAE01ED89ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LandingOnDeckOffset *>(Attrib::DefaultDataArea(sizeof(TypeOf_LandingOnDeckOffset)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_FEET_H
