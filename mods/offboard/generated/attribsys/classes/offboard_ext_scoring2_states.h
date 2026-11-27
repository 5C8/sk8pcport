// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::offboard_ext_scoring2_states: generated accessors for the "offboard_ext_scoring2_states" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's "scoring2_states"
/// class lacks, as the mod class "offboard_ext_scoring2_states" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same
/// collection keys and parents as Skate 1's scoring2_states rows: construct it with the key you would give
/// Attrib::Gen::scoring2_states. Values sit on the root rows (sk83 row of the same name, else sk83 default).
/// Class key 0x8F0CFACE10825258 = Attrib::StringHash64("offboard_ext_scoring2_states"); layout 0 bytes, 3 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_SCORING2_STATES_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_SCORING2_STATES_H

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

class offboard_ext_scoring2_states : private Attrib::Instance
{
    typedef float TypeOf_HippyFlipBonusScale;
    typedef float TypeOf_OffboardLineCountdown;
    typedef float TypeOf_OffboardMomentumCountdown;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x8F0CFACE10825258ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::offboard_ext_scoring2_states");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::offboard_ext_scoring2_states");
    }

    offboard_ext_scoring2_states(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    offboard_ext_scoring2_states(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~offboard_ext_scoring2_states()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x1CA631042D292121
    const TypeOf_HippyFlipBonusScale &HippyFlipBonusScale() const
    {
        const TypeOf_HippyFlipBonusScale *value = static_cast<const TypeOf_HippyFlipBonusScale *>(GetAttributePointer(0x1CA631042D292121ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HippyFlipBonusScale *>(Attrib::DefaultDataArea(sizeof(TypeOf_HippyFlipBonusScale)));
    }

    // key 0xB26A66F7634E760E
    const TypeOf_OffboardLineCountdown &OffboardLineCountdown() const
    {
        const TypeOf_OffboardLineCountdown *value = static_cast<const TypeOf_OffboardLineCountdown *>(GetAttributePointer(0xB26A66F7634E760Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OffboardLineCountdown *>(Attrib::DefaultDataArea(sizeof(TypeOf_OffboardLineCountdown)));
    }

    // key 0x3A444577C4D4661E
    const TypeOf_OffboardMomentumCountdown &OffboardMomentumCountdown() const
    {
        const TypeOf_OffboardMomentumCountdown *value = static_cast<const TypeOf_OffboardMomentumCountdown *>(GetAttributePointer(0x3A444577C4D4661Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OffboardMomentumCountdown *>(Attrib::DefaultDataArea(sizeof(TypeOf_OffboardMomentumCountdown)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_SCORING2_STATES_H
