// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_state_offboard_pushing: generated accessors for the "physics_state_offboard_pushing" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x3EDA5B140604613D = Attrib::StringHash64("physics_state_offboard_pushing"); layout 0 bytes, 28 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_PUSHING_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_PUSHING_H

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

class physics_state_offboard_pushing : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_AngleAlignFractionVsGrabTime;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_AngularVelControlData;
    typedef float TypeOf_DelayUntilRepushable;
    typedef float TypeOf_DelayUntilRepushableEmergencyExit;
    typedef float TypeOf_ForcePosFractionComBase;
    typedef Sk8::PointNegGraphData8 TypeOf_ForceScalarVsMass;
    typedef Sk8::PointNegGraphData8 TypeOf_JitterBlendVsTimeWithoutUserForces;
    typedef float TypeOf_MOVOBJ_ApproximateSkeletonDist;
    typedef float TypeOf_MaxForceMagnitude;
    typedef float TypeOf_MaxPullSpeed;
    typedef float TypeOf_MaxPushSpeed;
    typedef float TypeOf_MaxRotSpeed;
    typedef Sk8::PointNegGraphData8 TypeOf_MaxRotSpeedVsTensorY;
    typedef float TypeOf_MaxSkeletonSpeed;
    typedef float TypeOf_MaxStrafingSpeed;
    typedef float TypeOf_MaxTorqueMagnitude;
    typedef Sk8::PointNegGraphData8 TypeOf_MaxTurnVsXDist;
    typedef Sk8::PointNegGraphData8 TypeOf_PosBlendVsTimeInState;
    typedef float TypeOf_StabilityAngleForceScalar;
    typedef float TypeOf_StabilityAngleRange;
    typedef Sk8::PointNegGraphData8 TypeOf_TorqueScalarVsTensorY;
    typedef Sk8::PointNegGraphData8 TypeOf_TurnAsAFunctionOfXDist;
    typedef Sk8::PointNegGraphData8 TypeOf_UseHandsVsTimeInState;
    typedef Sk8::PointNegGraphData8 TypeOf_UseWorldVsTimeInState;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_VelControlData;
    typedef float TypeOf_WorldGrabMinIKBlendTime;
    typedef float TypeOf_WorldGrabY;
    typedef float TypeOf_WorldGrabZ;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x3EDA5B140604613Dull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_state_offboard_pushing");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_state_offboard_pushing");
    }

    physics_state_offboard_pushing(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    physics_state_offboard_pushing(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~physics_state_offboard_pushing()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x023D73966B8669A5
    const TypeOf_AngleAlignFractionVsGrabTime &AngleAlignFractionVsGrabTime() const
    {
        const TypeOf_AngleAlignFractionVsGrabTime *value = static_cast<const TypeOf_AngleAlignFractionVsGrabTime *>(GetAttributePointer(0x023D73966B8669A5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AngleAlignFractionVsGrabTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_AngleAlignFractionVsGrabTime)));
    }

    // key 0xB46764285AD1DC5F
    const TypeOf_AngularVelControlData &AngularVelControlData() const
    {
        const TypeOf_AngularVelControlData *value = static_cast<const TypeOf_AngularVelControlData *>(GetAttributePointer(0xB46764285AD1DC5Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AngularVelControlData *>(Attrib::DefaultDataArea(sizeof(TypeOf_AngularVelControlData)));
    }

    // key 0xB6730894F9DFE0B3
    const TypeOf_DelayUntilRepushable &DelayUntilRepushable() const
    {
        const TypeOf_DelayUntilRepushable *value = static_cast<const TypeOf_DelayUntilRepushable *>(GetAttributePointer(0xB6730894F9DFE0B3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DelayUntilRepushable *>(Attrib::DefaultDataArea(sizeof(TypeOf_DelayUntilRepushable)));
    }

    // key 0xF081CA3EC9E51BFB
    const TypeOf_DelayUntilRepushableEmergencyExit &DelayUntilRepushableEmergencyExit() const
    {
        const TypeOf_DelayUntilRepushableEmergencyExit *value = static_cast<const TypeOf_DelayUntilRepushableEmergencyExit *>(GetAttributePointer(0xF081CA3EC9E51BFBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DelayUntilRepushableEmergencyExit *>(Attrib::DefaultDataArea(sizeof(TypeOf_DelayUntilRepushableEmergencyExit)));
    }

    // key 0xFDE807D9B85A6AC2
    const TypeOf_ForcePosFractionComBase &ForcePosFractionComBase() const
    {
        const TypeOf_ForcePosFractionComBase *value = static_cast<const TypeOf_ForcePosFractionComBase *>(GetAttributePointer(0xFDE807D9B85A6AC2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ForcePosFractionComBase *>(Attrib::DefaultDataArea(sizeof(TypeOf_ForcePosFractionComBase)));
    }

    // key 0x57D37D696363167E
    const TypeOf_ForceScalarVsMass &ForceScalarVsMass() const
    {
        const TypeOf_ForceScalarVsMass *value = static_cast<const TypeOf_ForceScalarVsMass *>(GetAttributePointer(0x57D37D696363167Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ForceScalarVsMass *>(Attrib::DefaultDataArea(sizeof(TypeOf_ForceScalarVsMass)));
    }

    // key 0x456327819B750B4E
    const TypeOf_JitterBlendVsTimeWithoutUserForces &JitterBlendVsTimeWithoutUserForces() const
    {
        const TypeOf_JitterBlendVsTimeWithoutUserForces *value = static_cast<const TypeOf_JitterBlendVsTimeWithoutUserForces *>(GetAttributePointer(0x456327819B750B4Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_JitterBlendVsTimeWithoutUserForces *>(Attrib::DefaultDataArea(sizeof(TypeOf_JitterBlendVsTimeWithoutUserForces)));
    }

    // key 0x96ECC98838ECCC11
    const TypeOf_MOVOBJ_ApproximateSkeletonDist &MOVOBJ_ApproximateSkeletonDist() const
    {
        const TypeOf_MOVOBJ_ApproximateSkeletonDist *value = static_cast<const TypeOf_MOVOBJ_ApproximateSkeletonDist *>(GetAttributePointer(0x96ECC98838ECCC11ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MOVOBJ_ApproximateSkeletonDist *>(Attrib::DefaultDataArea(sizeof(TypeOf_MOVOBJ_ApproximateSkeletonDist)));
    }

    // key 0x791421DDAF54C2D5
    const TypeOf_MaxForceMagnitude &MaxForceMagnitude() const
    {
        const TypeOf_MaxForceMagnitude *value = static_cast<const TypeOf_MaxForceMagnitude *>(GetAttributePointer(0x791421DDAF54C2D5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceMagnitude *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceMagnitude)));
    }

    // key 0xF1C038722EC7D0C6
    const TypeOf_MaxPullSpeed &MaxPullSpeed() const
    {
        const TypeOf_MaxPullSpeed *value = static_cast<const TypeOf_MaxPullSpeed *>(GetAttributePointer(0xF1C038722EC7D0C6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxPullSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxPullSpeed)));
    }

    // key 0x2258076B612569A9
    const TypeOf_MaxPushSpeed &MaxPushSpeed() const
    {
        const TypeOf_MaxPushSpeed *value = static_cast<const TypeOf_MaxPushSpeed *>(GetAttributePointer(0x2258076B612569A9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxPushSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxPushSpeed)));
    }

    // key 0xC0CF9043C71904F2
    const TypeOf_MaxRotSpeed &MaxRotSpeed() const
    {
        const TypeOf_MaxRotSpeed *value = static_cast<const TypeOf_MaxRotSpeed *>(GetAttributePointer(0xC0CF9043C71904F2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxRotSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxRotSpeed)));
    }

    // key 0xEABFCC79873A2859
    const TypeOf_MaxRotSpeedVsTensorY &MaxRotSpeedVsTensorY() const
    {
        const TypeOf_MaxRotSpeedVsTensorY *value = static_cast<const TypeOf_MaxRotSpeedVsTensorY *>(GetAttributePointer(0xEABFCC79873A2859ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxRotSpeedVsTensorY *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxRotSpeedVsTensorY)));
    }

    // key 0x42438D4C6B209C09
    const TypeOf_MaxSkeletonSpeed &MaxSkeletonSpeed() const
    {
        const TypeOf_MaxSkeletonSpeed *value = static_cast<const TypeOf_MaxSkeletonSpeed *>(GetAttributePointer(0x42438D4C6B209C09ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxSkeletonSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxSkeletonSpeed)));
    }

    // key 0x096A4FA6489E5541
    const TypeOf_MaxStrafingSpeed &MaxStrafingSpeed() const
    {
        const TypeOf_MaxStrafingSpeed *value = static_cast<const TypeOf_MaxStrafingSpeed *>(GetAttributePointer(0x096A4FA6489E5541ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxStrafingSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxStrafingSpeed)));
    }

    // key 0xAD327350D151B1E3
    const TypeOf_MaxTorqueMagnitude &MaxTorqueMagnitude() const
    {
        const TypeOf_MaxTorqueMagnitude *value = static_cast<const TypeOf_MaxTorqueMagnitude *>(GetAttributePointer(0xAD327350D151B1E3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxTorqueMagnitude *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxTorqueMagnitude)));
    }

    // key 0xBFB3BEF0BB2661C0
    const TypeOf_MaxTurnVsXDist &MaxTurnVsXDist() const
    {
        const TypeOf_MaxTurnVsXDist *value = static_cast<const TypeOf_MaxTurnVsXDist *>(GetAttributePointer(0xBFB3BEF0BB2661C0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxTurnVsXDist *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxTurnVsXDist)));
    }

    // key 0x4E91B4A605E54CC2
    const TypeOf_PosBlendVsTimeInState &PosBlendVsTimeInState() const
    {
        const TypeOf_PosBlendVsTimeInState *value = static_cast<const TypeOf_PosBlendVsTimeInState *>(GetAttributePointer(0x4E91B4A605E54CC2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PosBlendVsTimeInState *>(Attrib::DefaultDataArea(sizeof(TypeOf_PosBlendVsTimeInState)));
    }

    // key 0xD9821C963B1AF858
    const TypeOf_StabilityAngleForceScalar &StabilityAngleForceScalar() const
    {
        const TypeOf_StabilityAngleForceScalar *value = static_cast<const TypeOf_StabilityAngleForceScalar *>(GetAttributePointer(0xD9821C963B1AF858ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_StabilityAngleForceScalar *>(Attrib::DefaultDataArea(sizeof(TypeOf_StabilityAngleForceScalar)));
    }

    // key 0x557FA142008FD7CE
    const TypeOf_StabilityAngleRange &StabilityAngleRange() const
    {
        const TypeOf_StabilityAngleRange *value = static_cast<const TypeOf_StabilityAngleRange *>(GetAttributePointer(0x557FA142008FD7CEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_StabilityAngleRange *>(Attrib::DefaultDataArea(sizeof(TypeOf_StabilityAngleRange)));
    }

    // key 0x1CECE1CC07C5CD94
    const TypeOf_TorqueScalarVsTensorY &TorqueScalarVsTensorY() const
    {
        const TypeOf_TorqueScalarVsTensorY *value = static_cast<const TypeOf_TorqueScalarVsTensorY *>(GetAttributePointer(0x1CECE1CC07C5CD94ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TorqueScalarVsTensorY *>(Attrib::DefaultDataArea(sizeof(TypeOf_TorqueScalarVsTensorY)));
    }

    // key 0xE4FF0185DA44CDBD
    const TypeOf_TurnAsAFunctionOfXDist &TurnAsAFunctionOfXDist() const
    {
        const TypeOf_TurnAsAFunctionOfXDist *value = static_cast<const TypeOf_TurnAsAFunctionOfXDist *>(GetAttributePointer(0xE4FF0185DA44CDBDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TurnAsAFunctionOfXDist *>(Attrib::DefaultDataArea(sizeof(TypeOf_TurnAsAFunctionOfXDist)));
    }

    // key 0x702F25BA3A5AAA56
    const TypeOf_UseHandsVsTimeInState &UseHandsVsTimeInState() const
    {
        const TypeOf_UseHandsVsTimeInState *value = static_cast<const TypeOf_UseHandsVsTimeInState *>(GetAttributePointer(0x702F25BA3A5AAA56ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UseHandsVsTimeInState *>(Attrib::DefaultDataArea(sizeof(TypeOf_UseHandsVsTimeInState)));
    }

    // key 0x1348E9A1F213B42D
    const TypeOf_UseWorldVsTimeInState &UseWorldVsTimeInState() const
    {
        const TypeOf_UseWorldVsTimeInState *value = static_cast<const TypeOf_UseWorldVsTimeInState *>(GetAttributePointer(0x1348E9A1F213B42Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UseWorldVsTimeInState *>(Attrib::DefaultDataArea(sizeof(TypeOf_UseWorldVsTimeInState)));
    }

    // key 0xDF79539DBDA006EE
    const TypeOf_VelControlData &VelControlData() const
    {
        const TypeOf_VelControlData *value = static_cast<const TypeOf_VelControlData *>(GetAttributePointer(0xDF79539DBDA006EEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_VelControlData *>(Attrib::DefaultDataArea(sizeof(TypeOf_VelControlData)));
    }

    // key 0xD522C603EF3776F2
    const TypeOf_WorldGrabMinIKBlendTime &WorldGrabMinIKBlendTime() const
    {
        const TypeOf_WorldGrabMinIKBlendTime *value = static_cast<const TypeOf_WorldGrabMinIKBlendTime *>(GetAttributePointer(0xD522C603EF3776F2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WorldGrabMinIKBlendTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_WorldGrabMinIKBlendTime)));
    }

    // key 0x02F03DA51050C8B3
    const TypeOf_WorldGrabY &WorldGrabY() const
    {
        const TypeOf_WorldGrabY *value = static_cast<const TypeOf_WorldGrabY *>(GetAttributePointer(0x02F03DA51050C8B3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WorldGrabY *>(Attrib::DefaultDataArea(sizeof(TypeOf_WorldGrabY)));
    }

    // key 0x5E35DB02BE697A58
    const TypeOf_WorldGrabZ &WorldGrabZ() const
    {
        const TypeOf_WorldGrabZ *value = static_cast<const TypeOf_WorldGrabZ *>(GetAttributePointer(0x5E35DB02BE697A58ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WorldGrabZ *>(Attrib::DefaultDataArea(sizeof(TypeOf_WorldGrabZ)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_PUSHING_H
