// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::ModelMan: the living world's models by asset ID.

#ifndef LIVINGWORLD_MODELMAN_H
#define LIVINGWORLD_MODELMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "livingworld/model/lwmodel.h"

class cMsgAssetSimRegLWSchema;
class cMsgAssetSimDRegLWSchema;

namespace Sk8 {

struct tPedestrianAnimConstructInfo;

namespace LivingWorld {

/// Registry of the living world's models (4184 bytes): a map of up to 128 LWModel by asset ID. AddRecipe creates the model
/// of a character asset by its schema category (LWVehicleModel, LWSecurityGuardModel or LWPedestrianModel) unless the asset
/// has one, RemoveRecipe drops it and GetModel looks it up. The constructor registers two Hermes handlers on the sim thread
/// broadcaster: cMsgAssetSimRegLWSchema goes to ReceiveRegLWSchemaMsg (adds the recipe when the asset has a CharacterSchema)
/// and cMsgAssetSimDRegLWSchema to ReceiveDRegLWSchemaMsg (removes it). mModelsUpdated is true for the first Update after
/// Init only (AreModelsUpdated is not in the binary).
class ModelMan
{
    typedef eastl::intrusive_ptr<LWModel> tModelPtr;
    typedef eastl::fixed_map<assman::cAssetID,eastl::intrusive_ptr<LWModel>,128,0,eastl::less<assman::cAssetID>,eastl::allocator> tAssetModelMap;
    eastl::fixed_map<assman::cAssetID,eastl::intrusive_ptr<LWModel>,128,0,eastl::less<assman::cAssetID>,eastl::allocator> mModelMap;
    bool mModelsUpdated;
    bool mInitialModelUpdate;
    Sk8::tPedestrianAnimConstructInfo *mPedConstructInfo;
    Hermes::SmartHandle mRegLWSchemaHandle;
    Hermes::SmartHandle mDRegLWSchemaHandle;

public:
    ModelMan();

    virtual ~ModelMan();

    void Init(Sk8::tPedestrianAnimConstructInfo *pedConstructInfo);

    void Update();

    void DeInit();

    bool AreModelsUpdated() const;

    void AddRecipe(assman::cAssetID assetID, unsigned __int64 modelKey);

    void RemoveRecipe(assman::cAssetID assetID);

    const LWModel *GetModel(assman::cAssetID assetID) const;

    LWModel *GetModel(assman::cAssetID assetID);

    void ReceiveRegLWSchemaMsg(const cMsgAssetSimRegLWSchema &msg);

    void ReceiveDRegLWSchemaMsg(const cMsgAssetSimDRegLWSchema &msg);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_MODELMAN_H
