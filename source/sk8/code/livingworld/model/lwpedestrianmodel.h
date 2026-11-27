// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWPedestrianModel: the model of a living world pedestrian.

#ifndef LIVINGWORLD_MODEL_LWPEDESTRIANMODEL_H
#define LIVINGWORLD_MODEL_LWPEDESTRIANMODEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lwmodel.h"
#include "singletons/thegameassetmanager.h"
namespace Sk8 {

struct tPedestrianAnimConstructInfo;

namespace LivingWorld {

/// The model of a pedestrian: its animation construction info, whether it carries a cell phone, and a skater
/// collision of two bodies (ePedestrianCollisionVolume).
class LWPedestrianModel : public LWModel
{
public:
    enum ePedestrianCollisionVolume
    {
        ePedestrianCollisionVolume_MainBody = 0,
        ePedestrianCollisionVolume_SecondaryBody = 1,
        ePedestrianCollisionVolume_Count = 2,
    };

private:
    Sk8::tPedestrianAnimConstructInfo *PedAnimInfo;
    bool mbHasCellPhone;

public:
    LWPedestrianModel(Sk8::tPedestrianAnimConstructInfo *pedConstructInfo);

    virtual ~LWPedestrianModel();

    virtual bool Create(assman::cAssetID assetID, unsigned __int64 recipeKey);

    virtual bool Destroy();

    virtual void CreateWorldCollisionDefinition();

    virtual void CreateSkaterCollisionDefinition();

    virtual void AddPedestrianPartsToSkaterCollisionModel(rw::physics::AssemblyDefinition *assemblyDef);

    // 0x82B56530
    virtual bool HasCellPhone() const
    {
        return mbHasCellPhone;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_MODEL_LWPEDESTRIANMODEL_H
