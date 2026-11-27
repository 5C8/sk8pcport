// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWSecurityGuardModel: the pedestrian model of the security guards.

#ifndef LIVINGWORLD_MODEL_LWSECURITYGUARDMODEL_H
#define LIVINGWORLD_MODEL_LWSECURITYGUARDMODEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lwpedestrianmodel.h"
#include "livingworld/model/lwvehiclemodel.h"

namespace Sk8 {

struct tPedestrianAnimConstructInfo;

namespace LivingWorld {

/// The model of a security guard pedestrian. Its world collision is a single capsule (radius 1.25 times the model's radius,
/// length half the model's height minus that radius and minus the variable kSGWorldCollisionLengthOffset); its skater
/// collision has four parts (eSecurityGuardsCollisionVolume): the two bodies of a pedestrian plus a capsule for each arm.
class LWSecurityGuardModel : public LWPedestrianModel
{
public:
    enum eSecurityGuardsCollisionVolume
    {
        eSecurityGuardsCollisionVolume_MainBody = 0,
        eSecurityGuardsCollisionVolume_SecondaryBody = 1,
        eSecurityGuardsCollisionVolume_LeftArm = 2,
        eSecurityGuardsCollisionVolume_RightArm = 3,
        eSecurityGuardsCollisionVolume_Count = 4,
    };

    LWSecurityGuardModel(Sk8::tPedestrianAnimConstructInfo *pedConstructInfo);

    virtual ~LWSecurityGuardModel();

    virtual void CreateWorldCollisionDefinition();

    virtual void CreateSkaterCollisionDefinition();
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_MODEL_LWSECURITYGUARDMODEL_H
