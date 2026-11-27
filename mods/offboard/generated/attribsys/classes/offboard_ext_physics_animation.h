// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::offboard_ext_physics_animation: generated accessors for the "offboard_ext_physics_animation" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's "physics_animation"
/// class lacks, as the mod class "offboard_ext_physics_animation" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same
/// collection keys and parents as Skate 1's physics_animation rows: construct it with the key you would give
/// Attrib::Gen::physics_animation. Values sit on the root rows (sk83 row of the same name, else sk83 default).
/// Class key 0xD175728AB7992A9F = Attrib::StringHash64("offboard_ext_physics_animation"); layout 0 bytes, 1 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_ANIMATION_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_ANIMATION_H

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

class offboard_ext_physics_animation : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_LandingOnDeckBLendVsTime;

public:
    static unsigned __int64 ClassKey()
    {
        return 0xD175728AB7992A9Full;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::offboard_ext_physics_animation");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::offboard_ext_physics_animation");
    }

    offboard_ext_physics_animation(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    offboard_ext_physics_animation(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~offboard_ext_physics_animation()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x6AEA4C4EFBBA747B
    const TypeOf_LandingOnDeckBLendVsTime &LandingOnDeckBLendVsTime() const
    {
        const TypeOf_LandingOnDeckBLendVsTime *value = static_cast<const TypeOf_LandingOnDeckBLendVsTime *>(GetAttributePointer(0x6AEA4C4EFBBA747Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LandingOnDeckBLendVsTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_LandingOnDeckBLendVsTime)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_ANIMATION_H
