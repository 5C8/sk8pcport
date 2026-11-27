// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_state_offboard_air: generated accessors for the "physics_state_offboard_air" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0xCDD926B35EF0F6C4 = Attrib::StringHash64("physics_state_offboard_air"); layout 0 bytes, 12 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_AIR_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_AIR_H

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

class physics_state_offboard_air : private Attrib::Instance
{
    typedef float TypeOf_JumpHeight;
    typedef float TypeOf_Key_AB0D9EAEBFC584E9;
    typedef float TypeOf_LandingMaxYSpeed;
    typedef float TypeOf_LandingSpring;
    typedef float TypeOf_LandingZXFade;
    typedef float TypeOf_LandingZXSpeed;
    typedef float TypeOf_MaxBodySpinSpeed;
    typedef float TypeOf_MaxBodySpinSpeedDelta;
    typedef Sk8::PointNegGraphData8 TypeOf_TrajBlendAmountVsTime;
    typedef rw::math::vpu::Vector3 TypeOf_TrajectoryOffset;
    typedef float TypeOf_TrajectorySphereRadius;
    typedef unsigned int TypeOf_TrajectoryStartIndex;

public:
    static unsigned __int64 ClassKey()
    {
        return 0xCDD926B35EF0F6C4ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_state_offboard_air");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_state_offboard_air");
    }

    physics_state_offboard_air(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    physics_state_offboard_air(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~physics_state_offboard_air()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x45C5A49D09A5A3E3
    const TypeOf_JumpHeight &JumpHeight() const
    {
        const TypeOf_JumpHeight *value = static_cast<const TypeOf_JumpHeight *>(GetAttributePointer(0x45C5A49D09A5A3E3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_JumpHeight *>(Attrib::DefaultDataArea(sizeof(TypeOf_JumpHeight)));
    }

    // key 0xAB0D9EAEBFC584E9
    const TypeOf_Key_AB0D9EAEBFC584E9 &Key_AB0D9EAEBFC584E9() const
    {
        const TypeOf_Key_AB0D9EAEBFC584E9 *value = static_cast<const TypeOf_Key_AB0D9EAEBFC584E9 *>(GetAttributePointer(0xAB0D9EAEBFC584E9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_AB0D9EAEBFC584E9 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_AB0D9EAEBFC584E9)));
    }

    // key 0x7A9267377AD5A725
    const TypeOf_LandingMaxYSpeed &LandingMaxYSpeed() const
    {
        const TypeOf_LandingMaxYSpeed *value = static_cast<const TypeOf_LandingMaxYSpeed *>(GetAttributePointer(0x7A9267377AD5A725ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LandingMaxYSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_LandingMaxYSpeed)));
    }

    // key 0x1E1F10FFAF84217E
    const TypeOf_LandingSpring &LandingSpring() const
    {
        const TypeOf_LandingSpring *value = static_cast<const TypeOf_LandingSpring *>(GetAttributePointer(0x1E1F10FFAF84217Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LandingSpring *>(Attrib::DefaultDataArea(sizeof(TypeOf_LandingSpring)));
    }

    // key 0xE69C9413ADFAD13B
    const TypeOf_LandingZXFade &LandingZXFade() const
    {
        const TypeOf_LandingZXFade *value = static_cast<const TypeOf_LandingZXFade *>(GetAttributePointer(0xE69C9413ADFAD13Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LandingZXFade *>(Attrib::DefaultDataArea(sizeof(TypeOf_LandingZXFade)));
    }

    // key 0x59330B3113F66B4D
    const TypeOf_LandingZXSpeed &LandingZXSpeed() const
    {
        const TypeOf_LandingZXSpeed *value = static_cast<const TypeOf_LandingZXSpeed *>(GetAttributePointer(0x59330B3113F66B4Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LandingZXSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_LandingZXSpeed)));
    }

    // key 0x591B1DAA44246A1F
    const TypeOf_MaxBodySpinSpeed &MaxBodySpinSpeed() const
    {
        const TypeOf_MaxBodySpinSpeed *value = static_cast<const TypeOf_MaxBodySpinSpeed *>(GetAttributePointer(0x591B1DAA44246A1Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxBodySpinSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxBodySpinSpeed)));
    }

    // key 0x8E633AB5E20094A4
    const TypeOf_MaxBodySpinSpeedDelta &MaxBodySpinSpeedDelta() const
    {
        const TypeOf_MaxBodySpinSpeedDelta *value = static_cast<const TypeOf_MaxBodySpinSpeedDelta *>(GetAttributePointer(0x8E633AB5E20094A4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxBodySpinSpeedDelta *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxBodySpinSpeedDelta)));
    }

    // key 0x8215BF19D6A74CD1
    const TypeOf_TrajBlendAmountVsTime &TrajBlendAmountVsTime() const
    {
        const TypeOf_TrajBlendAmountVsTime *value = static_cast<const TypeOf_TrajBlendAmountVsTime *>(GetAttributePointer(0x8215BF19D6A74CD1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TrajBlendAmountVsTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_TrajBlendAmountVsTime)));
    }

    // key 0x56235C4FA1E0FC78
    const TypeOf_TrajectoryOffset &TrajectoryOffset() const
    {
        const TypeOf_TrajectoryOffset *value = static_cast<const TypeOf_TrajectoryOffset *>(GetAttributePointer(0x56235C4FA1E0FC78ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TrajectoryOffset *>(Attrib::DefaultDataArea(sizeof(TypeOf_TrajectoryOffset)));
    }

    // key 0x620EEA2E27A371A2
    const TypeOf_TrajectorySphereRadius &TrajectorySphereRadius() const
    {
        const TypeOf_TrajectorySphereRadius *value = static_cast<const TypeOf_TrajectorySphereRadius *>(GetAttributePointer(0x620EEA2E27A371A2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TrajectorySphereRadius *>(Attrib::DefaultDataArea(sizeof(TypeOf_TrajectorySphereRadius)));
    }

    // key 0x1B6E3FF7EC72CDE1
    const TypeOf_TrajectoryStartIndex &TrajectoryStartIndex() const
    {
        const TypeOf_TrajectoryStartIndex *value = static_cast<const TypeOf_TrajectoryStartIndex *>(GetAttributePointer(0x1B6E3FF7EC72CDE1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TrajectoryStartIndex *>(Attrib::DefaultDataArea(sizeof(TypeOf_TrajectoryStartIndex)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_AIR_H
