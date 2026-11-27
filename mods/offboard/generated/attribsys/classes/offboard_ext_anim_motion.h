// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::offboard_ext_anim_motion: generated accessors for the "offboard_ext_anim_motion" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's "anim_motion"
/// class lacks, as the mod class "offboard_ext_anim_motion" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same
/// collection keys and parents as Skate 1's anim_motion rows: construct it with the key you would give
/// Attrib::Gen::anim_motion. Values sit on the root rows (sk83 row of the same name, else sk83 default).
/// Extra rows (Skate 1's anim_motion has none of these): locomotion, hippy_flip.
/// Class key 0x571CC72DECD3323D = Attrib::StringHash64("offboard_ext_anim_motion"); layout 0 bytes, 6 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_ANIM_MOTION_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_ANIM_MOTION_H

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

class offboard_ext_anim_motion : private Attrib::Instance
{
    typedef float TypeOf_SprintCheckFallPerFrame;
    typedef float TypeOf_SprintCheckRisePerFrame;
    typedef Sk8::PointNegGraphData8 TypeOf_antic_length_to_hippy_height;
    typedef float TypeOf_landingondeck_disttocog;
    typedef Sk8::PointNegGraphData8 TypeOf_offboard_air_foot_disttocog;
    typedef float TypeOf_offboard_preland_disttocom_vel_multiplier;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x571CC72DECD3323Dull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::offboard_ext_anim_motion");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::offboard_ext_anim_motion");
    }

    offboard_ext_anim_motion(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    offboard_ext_anim_motion(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~offboard_ext_anim_motion()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xF2CDCA4243861327
    const TypeOf_SprintCheckFallPerFrame &SprintCheckFallPerFrame() const
    {
        const TypeOf_SprintCheckFallPerFrame *value = static_cast<const TypeOf_SprintCheckFallPerFrame *>(GetAttributePointer(0xF2CDCA4243861327ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SprintCheckFallPerFrame *>(Attrib::DefaultDataArea(sizeof(TypeOf_SprintCheckFallPerFrame)));
    }

    // key 0x320F3450E99AB013
    const TypeOf_SprintCheckRisePerFrame &SprintCheckRisePerFrame() const
    {
        const TypeOf_SprintCheckRisePerFrame *value = static_cast<const TypeOf_SprintCheckRisePerFrame *>(GetAttributePointer(0x320F3450E99AB013ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SprintCheckRisePerFrame *>(Attrib::DefaultDataArea(sizeof(TypeOf_SprintCheckRisePerFrame)));
    }

    // key 0x5BDF9F0A81A276B0
    const TypeOf_antic_length_to_hippy_height &antic_length_to_hippy_height() const
    {
        const TypeOf_antic_length_to_hippy_height *value = static_cast<const TypeOf_antic_length_to_hippy_height *>(GetAttributePointer(0x5BDF9F0A81A276B0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_antic_length_to_hippy_height *>(Attrib::DefaultDataArea(sizeof(TypeOf_antic_length_to_hippy_height)));
    }

    // key 0xAE54B965F21BDAC0
    const TypeOf_landingondeck_disttocog &landingondeck_disttocog() const
    {
        const TypeOf_landingondeck_disttocog *value = static_cast<const TypeOf_landingondeck_disttocog *>(GetAttributePointer(0xAE54B965F21BDAC0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_landingondeck_disttocog *>(Attrib::DefaultDataArea(sizeof(TypeOf_landingondeck_disttocog)));
    }

    // key 0x3153BF8F1D1BD2E3
    const TypeOf_offboard_air_foot_disttocog &offboard_air_foot_disttocog() const
    {
        const TypeOf_offboard_air_foot_disttocog *value = static_cast<const TypeOf_offboard_air_foot_disttocog *>(GetAttributePointer(0x3153BF8F1D1BD2E3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_offboard_air_foot_disttocog *>(Attrib::DefaultDataArea(sizeof(TypeOf_offboard_air_foot_disttocog)));
    }

    // key 0x98BE256AAAFEFCD1
    const TypeOf_offboard_preland_disttocom_vel_multiplier &offboard_preland_disttocom_vel_multiplier() const
    {
        const TypeOf_offboard_preland_disttocom_vel_multiplier *value = static_cast<const TypeOf_offboard_preland_disttocom_vel_multiplier *>(GetAttributePointer(0x98BE256AAAFEFCD1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_offboard_preland_disttocom_vel_multiplier *>(Attrib::DefaultDataArea(sizeof(TypeOf_offboard_preland_disttocom_vel_multiplier)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_ANIM_MOTION_H
