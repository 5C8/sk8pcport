// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ModelMan: creates and keeps the living world's models (pedestrian, security guard, vehicle) by recipe asset ID.
#include "modelman.h"

#include "assets/gameassetmanager.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "generated/eventsys/messages/cmsgassetsimdreglwschema.h"
#include "generated/eventsys/messages/cmsgassetsimreglwschema.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "livingworld/model/lwsecurityguardmodel.h"
#include "livingworld/model/lwvehiclemodel.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "recipes/characterschema.h"
#include "scaffold/profiling/impl/profileimpl.h"

namespace Sk8 {
namespace LivingWorld {

/**
  \brief Registers the recipe registration handlers on the sim thread broadcaster.
*/
// 0x82B1AD88
ModelMan::ModelMan()
    : mModelsUpdated(false)
    , mInitialModelUpdate(true)
    , mPedConstructInfo(NULL)
{
    mRegLWSchemaHandle = Sk8::SK8App->GetSimThreadBroadcaster().AddHandler(this, &ModelMan::ReceiveRegLWSchemaMsg, 0);
    mDRegLWSchemaHandle = Sk8::SK8App->GetSimThreadBroadcaster().AddHandler(this, &ModelMan::ReceiveDRegLWSchemaMsg, 0);
}

/**
  \brief Releases every model (the handlers go with their smart handles).
*/
// 0x82B0BC18
ModelMan::~ModelMan()
{
    DeInit();
}

/**
  \brief A recipe was registered: creates its model when the asset is a character schema.
  \param msg  The registration (recipe asset ID and model attribute key).
*/
// 0x82B17108
void ModelMan::ReceiveRegLWSchemaMsg(const cMsgAssetSimRegLWSchema &msg)
{
    if (SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<Schema::CharacterSchema>(msg.GetRecipeID()) != NULL)
    {
        AddRecipe(msg.GetRecipeID(), msg.GetModelAttribKey());
    }
}

/**
  \brief A recipe was unregistered: drops its model.
  \param msg  The unregistration (recipe asset ID).
*/
// 0x82B0BCB0
void ModelMan::ReceiveDRegLWSchemaMsg(const cMsgAssetSimDRegLWSchema &msg)
{
    RemoveRecipe(msg.GetRecipeID());
}

/**
  \brief Sets the pedestrian animation data the pedestrian models are built with; the next Update reports the models
         as updated.
  \param pedConstructInfo  The pedestrian animation construction info.
*/
// 0x82ACB7A8
void ModelMan::Init(Sk8::tPedestrianAnimConstructInfo *pedConstructInfo)
{
    mPedConstructInfo = pedConstructInfo;
    mModelsUpdated = false;
    mInitialModelUpdate = true;
}

/**
  \brief Sets mModelsUpdated for the first update after Init only.
*/
// 0x82AFA688
void ModelMan::Update()
{
#line 55
    PROFILE_FUNCTION();

    bool modelsUpdated;
    if (mInitialModelUpdate)
    {
        modelsUpdated = true;
        mInitialModelUpdate = false;
    }
    else
    {
        modelsUpdated = false;
    }

    mModelsUpdated = modelsUpdated;
}

/**
  \brief Releases every model and empties the map.
*/
// 0x82B03988
void ModelMan::DeInit()
{
    for (tAssetModelMap::iterator modelIter = mModelMap.begin(); modelIter != mModelMap.end(); ++modelIter)
    {
        modelIter->second = NULL;
    }

    mModelMap.clear();
}

/**
  \brief The model of a recipe.
  \param assetID  The recipe asset ID.
  \return         The model, or NULL when the recipe has none.
*/
// 0x82AE4D20
LWModel *ModelMan::GetModel(assman::cAssetID assetID)
{
    tAssetModelMap::iterator modelIter = mModelMap.find(assetID);
    if (modelIter != mModelMap.end())
    {
        return modelIter->second.get();
    }
    return NULL;
}

/**
  \brief The model of a recipe.
  \param assetID  The recipe asset ID.
  \return         The model, or NULL when the recipe has none.
*/
// 0x82AEEFC0
const LWModel *ModelMan::GetModel(assman::cAssetID assetID) const
{
    tAssetModelMap::const_iterator modelIter = mModelMap.find(assetID);
    if (modelIter != mModelMap.end())
    {
        return modelIter->second.get();
    }
    return NULL;
}

/**
  \brief Creates the model of a recipe unless it has one: a vehicle model for vehicle recipes, a security guard or
         pedestrian model (by the model attributes' Use_Extended_Collisions) for living world and marquee recipes.
  \param assetID   The recipe asset ID.
  \param modelKey  The collection key of the recipe's livingworld_models attributes.
*/
// 0x82B133C8
void ModelMan::AddRecipe(assman::cAssetID assetID, unsigned __int64 modelKey)
{
    tAssetModelMap::iterator modelIter = mModelMap.find(assetID);
    if (modelIter != mModelMap.end())
    {
        return;
    }

    LWModel *model;
    const Schema::CharacterSchema::Category category = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<Schema::CharacterSchema>(assetID)->GetCategory();
    if (category == Schema::CharacterSchema::Category_LivingWorld || category == Schema::CharacterSchema::Category_Marquee)
    {
        // Security guards are the pedestrians whose models use the extended collisions.
        Attrib::Gen::livingworld_models pedestrianModelAttribs(modelKey, 0);
        if (pedestrianModelAttribs.Use_Extended_Collisions())
        {
            model = new ("LWSecurityGuardModel") LWSecurityGuardModel(mPedConstructInfo);
        }
        else
        {
            model = new ("LWPedestrianModel") LWPedestrianModel(mPedConstructInfo);
        }
    }
    else if (category == Schema::CharacterSchema::Category_Vehicle)
    {
        model = new ("LWVehicleModel") LWVehicleModel();
    }
    else
    {
        return;
    }

    if (model != NULL)
    {
        if (model->Create(assetID, modelKey))
        {
            mModelMap[assetID] = model;
        }
        else
        {
            delete model;
        }
    }
}

/**
  \brief Drops the model of a recipe.
  \param assetID  The recipe asset ID.
*/
// 0x82B03A70
void ModelMan::RemoveRecipe(assman::cAssetID assetID)
{
    tAssetModelMap::iterator modelIter = mModelMap.find(assetID);
    if (modelIter != mModelMap.end())
    {
        mModelMap.erase(modelIter);
    }
}

} // namespace LivingWorld
} // namespace Sk8
