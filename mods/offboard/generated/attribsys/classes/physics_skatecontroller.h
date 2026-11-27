// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_skatecontroller: generated accessors for the "physics_skatecontroller" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x7DEA05DC70A1ED7D = Attrib::StringHash64("physics_skatecontroller"); layout 0 bytes, 15 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKATECONTROLLER_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKATECONTROLLER_H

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

class physics_skatecontroller : private Attrib::Instance
{
    typedef float TypeOf_DistanceForBoardReturn;
    typedef float TypeOf_DistanceForMountedReturn;
    typedef float TypeOf_DistanceToHideSkateboard;
    typedef float TypeOf_GripAngle;
    typedef float TypeOf_MaxDistance;
    typedef float TypeOf_MinTimeToRetrieveBoardWhileMounting;
    typedef Sk8::PointNegGraphData8 TypeOf_RetrievalSpeedCurve;
    typedef Sk8::PointNegGraphData8 TypeOf_RetrievalTimeVsDist;
    typedef float TypeOf_ThrownSkateboardLaunchPitch;
    typedef float TypeOf_ThrownSkateboardPitchScalar;
    typedef float TypeOf_ThrownSkateboardPitchTarget;
    typedef float TypeOf_ThrownSkateboardRollScalar;
    typedef float TypeOf_ThrownSkateboardTurnScalar;
    typedef Sk8::PointNegGraphData8 TypeOf_ThrownSkateboardVelocity;
    typedef float TypeOf_ThrownSkateboardYawScalar;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x7DEA05DC70A1ED7Dull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_skatecontroller");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_skatecontroller");
    }

    physics_skatecontroller(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    physics_skatecontroller(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~physics_skatecontroller()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xEA33D94184358327
    const TypeOf_DistanceForBoardReturn &DistanceForBoardReturn() const
    {
        const TypeOf_DistanceForBoardReturn *value = static_cast<const TypeOf_DistanceForBoardReturn *>(GetAttributePointer(0xEA33D94184358327ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DistanceForBoardReturn *>(Attrib::DefaultDataArea(sizeof(TypeOf_DistanceForBoardReturn)));
    }

    // key 0x3076CD606165BBEC
    const TypeOf_DistanceForMountedReturn &DistanceForMountedReturn() const
    {
        const TypeOf_DistanceForMountedReturn *value = static_cast<const TypeOf_DistanceForMountedReturn *>(GetAttributePointer(0x3076CD606165BBECull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DistanceForMountedReturn *>(Attrib::DefaultDataArea(sizeof(TypeOf_DistanceForMountedReturn)));
    }

    // key 0x6CFF6F2C43F0AD41
    const TypeOf_DistanceToHideSkateboard &DistanceToHideSkateboard() const
    {
        const TypeOf_DistanceToHideSkateboard *value = static_cast<const TypeOf_DistanceToHideSkateboard *>(GetAttributePointer(0x6CFF6F2C43F0AD41ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DistanceToHideSkateboard *>(Attrib::DefaultDataArea(sizeof(TypeOf_DistanceToHideSkateboard)));
    }

    // key 0x57007609F4D4F733
    const TypeOf_GripAngle &GripAngle() const
    {
        const TypeOf_GripAngle *value = static_cast<const TypeOf_GripAngle *>(GetAttributePointer(0x57007609F4D4F733ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GripAngle *>(Attrib::DefaultDataArea(sizeof(TypeOf_GripAngle)));
    }

    // key 0x893DA1B966231D76
    const TypeOf_MaxDistance &MaxDistance() const
    {
        const TypeOf_MaxDistance *value = static_cast<const TypeOf_MaxDistance *>(GetAttributePointer(0x893DA1B966231D76ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxDistance *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxDistance)));
    }

    // key 0x4BF44E392C384895
    const TypeOf_MinTimeToRetrieveBoardWhileMounting &MinTimeToRetrieveBoardWhileMounting() const
    {
        const TypeOf_MinTimeToRetrieveBoardWhileMounting *value = static_cast<const TypeOf_MinTimeToRetrieveBoardWhileMounting *>(GetAttributePointer(0x4BF44E392C384895ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinTimeToRetrieveBoardWhileMounting *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinTimeToRetrieveBoardWhileMounting)));
    }

    // key 0xBB14B9C29D2F6803
    const TypeOf_RetrievalSpeedCurve &RetrievalSpeedCurve() const
    {
        const TypeOf_RetrievalSpeedCurve *value = static_cast<const TypeOf_RetrievalSpeedCurve *>(GetAttributePointer(0xBB14B9C29D2F6803ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RetrievalSpeedCurve *>(Attrib::DefaultDataArea(sizeof(TypeOf_RetrievalSpeedCurve)));
    }

    // key 0x34E2F89331F2EB83
    const TypeOf_RetrievalTimeVsDist &RetrievalTimeVsDist() const
    {
        const TypeOf_RetrievalTimeVsDist *value = static_cast<const TypeOf_RetrievalTimeVsDist *>(GetAttributePointer(0x34E2F89331F2EB83ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RetrievalTimeVsDist *>(Attrib::DefaultDataArea(sizeof(TypeOf_RetrievalTimeVsDist)));
    }

    // key 0x9E6C8713483C4768
    const TypeOf_ThrownSkateboardLaunchPitch &ThrownSkateboardLaunchPitch() const
    {
        const TypeOf_ThrownSkateboardLaunchPitch *value = static_cast<const TypeOf_ThrownSkateboardLaunchPitch *>(GetAttributePointer(0x9E6C8713483C4768ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ThrownSkateboardLaunchPitch *>(Attrib::DefaultDataArea(sizeof(TypeOf_ThrownSkateboardLaunchPitch)));
    }

    // key 0x1E061522AB8EA5C6
    const TypeOf_ThrownSkateboardPitchScalar &ThrownSkateboardPitchScalar() const
    {
        const TypeOf_ThrownSkateboardPitchScalar *value = static_cast<const TypeOf_ThrownSkateboardPitchScalar *>(GetAttributePointer(0x1E061522AB8EA5C6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ThrownSkateboardPitchScalar *>(Attrib::DefaultDataArea(sizeof(TypeOf_ThrownSkateboardPitchScalar)));
    }

    // key 0x87F66C6A6ADDCB53
    const TypeOf_ThrownSkateboardPitchTarget &ThrownSkateboardPitchTarget() const
    {
        const TypeOf_ThrownSkateboardPitchTarget *value = static_cast<const TypeOf_ThrownSkateboardPitchTarget *>(GetAttributePointer(0x87F66C6A6ADDCB53ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ThrownSkateboardPitchTarget *>(Attrib::DefaultDataArea(sizeof(TypeOf_ThrownSkateboardPitchTarget)));
    }

    // key 0x3F8700945BAD38FE
    const TypeOf_ThrownSkateboardRollScalar &ThrownSkateboardRollScalar() const
    {
        const TypeOf_ThrownSkateboardRollScalar *value = static_cast<const TypeOf_ThrownSkateboardRollScalar *>(GetAttributePointer(0x3F8700945BAD38FEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ThrownSkateboardRollScalar *>(Attrib::DefaultDataArea(sizeof(TypeOf_ThrownSkateboardRollScalar)));
    }

    // key 0x5DD7F2ABBCFD9C78
    const TypeOf_ThrownSkateboardTurnScalar &ThrownSkateboardTurnScalar() const
    {
        const TypeOf_ThrownSkateboardTurnScalar *value = static_cast<const TypeOf_ThrownSkateboardTurnScalar *>(GetAttributePointer(0x5DD7F2ABBCFD9C78ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ThrownSkateboardTurnScalar *>(Attrib::DefaultDataArea(sizeof(TypeOf_ThrownSkateboardTurnScalar)));
    }

    // key 0xE2F10C8B6CAB532B
    const TypeOf_ThrownSkateboardVelocity &ThrownSkateboardVelocity() const
    {
        const TypeOf_ThrownSkateboardVelocity *value = static_cast<const TypeOf_ThrownSkateboardVelocity *>(GetAttributePointer(0xE2F10C8B6CAB532Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ThrownSkateboardVelocity *>(Attrib::DefaultDataArea(sizeof(TypeOf_ThrownSkateboardVelocity)));
    }

    // key 0x727C82BAA1BAD755
    const TypeOf_ThrownSkateboardYawScalar &ThrownSkateboardYawScalar() const
    {
        const TypeOf_ThrownSkateboardYawScalar *value = static_cast<const TypeOf_ThrownSkateboardYawScalar *>(GetAttributePointer(0x727C82BAA1BAD755ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ThrownSkateboardYawScalar *>(Attrib::DefaultDataArea(sizeof(TypeOf_ThrownSkateboardYawScalar)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKATECONTROLLER_H
