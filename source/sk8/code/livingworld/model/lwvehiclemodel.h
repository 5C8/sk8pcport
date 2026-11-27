// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWVehicleModel: the model of a living world vehicle.

#ifndef LIVINGWORLD_MODEL_LWVEHICLEMODEL_H
#define LIVINGWORLD_MODEL_LWVEHICLEMODEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lwmodel.h"

namespace pegasus {
struct tInstance;
struct tRModelData;
} // namespace pegasus

namespace Sk8 {
namespace LivingWorld {

/// The model of a vehicle: an LWModel created from the vehicle's mesh, plus the wheel radius read from its render
/// model data.
class LWVehicleModel : public LWModel
{
    rw::math::vpu::VecFloat mWheelRadius;

public:
    LWVehicleModel();

    virtual ~LWVehicleModel();

    virtual bool Create(assman::cAssetID assetID, unsigned __int64 recipeKey);

    virtual void CreateWorldCollisionDefinition();

    // 0x82B565B0
    virtual rw::math::vpu::VecFloat GetWheelRadius() const
    {
        return mWheelRadius;
    }

    // 0x82B565C8
    virtual void SetWheelRadius(const rw::math::vpu::VecFloat &wheelRadius)
    {
        mWheelRadius = wheelRadius;
    }

private:
    pegasus::tInstance *GetValidtInstance(assman::cAssetID assetID);

    rw::math::vpu::VecFloat GetWheelRadiusFromModelData(const pegasus::tRModelData *pRenderModelData, const char *pBoneName) const;

    bool CreateFromMesh(assman::cAssetID assetID, unsigned __int64 recipeKey);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_MODEL_LWVEHICLEMODEL_H
