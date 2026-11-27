// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWPropModel: the model of a living world prop.

#ifndef LIVINGWORLD_MODEL_LWPROPMODEL_H
#define LIVINGWORLD_MODEL_LWPROPMODEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lwmodel.h"

namespace pegasus {
struct tInstance;
} // namespace pegasus

namespace Sk8 {
namespace LivingWorld {

/// LWModel of a prop: Create looks the prop up in the pegasus world data (GetValidtInstance, which logs props
/// without a collision volume) and builds its collision models from the mesh (CreateFromMesh).
class LWPropModel : public LWModel
{
public:
    LWPropModel();

    virtual ~LWPropModel();

    virtual bool Create(assman::cAssetID assetID, unsigned __int64 recipeKey);

private:
    pegasus::tInstance *GetValidtInstance(assman::cAssetID assetID);

    bool CreateFromMesh(assman::cAssetID assetID, unsigned __int64 recipeKey);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_MODEL_LWPROPMODEL_H
