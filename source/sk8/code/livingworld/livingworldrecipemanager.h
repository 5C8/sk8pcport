// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LivingWorldRecipeManager: loads and unloads the living world's model recipes (pedestrians, props, vehicles) on demand.

#ifndef LIVINGWORLD_LIVINGWORLDRECIPEMANAGER_H
#define LIVINGWORLD_LIVINGWORLDRECIPEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "assman/assetloader.h"
#include "EASTL/fixed_hash_map.h"
#include "EASTL/fixed_map.h"
#include "EASTL/fixed_vector.h"
#include "eathread/eathread_atomic.h"
#include "eventsys/runtime/hermes.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "livingworld/datatypes.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xvector.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#include "util/hashname.h"

namespace Attrib {
namespace Gen {

class livingworld_entities;
class livingworld_models;

} // namespace Gen
} // namespace Attrib

class cMsgAssetSimLWSchemaLoadComplete;
class cMsgAssetSimLWSchemaUnloadComplete;

namespace Sk8 {
namespace LivingWorld {

/// Loads the living world's model recipes (schemas) through the asset manager when entities need
/// them, counts their users, unloads them when no longer needed, and caps the number of recipes per
/// model category. Base models are loaded at init.
class LivingWorldRecipeManager
{
public:
    /// Recipe limit and the load states of a recipe.
    enum
    {
        kMaxLivingWorldRecipes = 64,
    };

    enum eLivingWorldRecipeStatus
    {
        eLivingWorldRecipeStatus_NotLoading = 0,
        eLivingWorldRecipeStatus_WaitingForLoad = 1,
        eLivingWorldRecipeStatus_WaitingForLoadToUnload = 2,
        eLivingWorldRecipeStatus_Loaded = 3,
        eLivingWorldRecipeStatus_LoadedToUnload = 4,
        eLivingWorldRecipeStatus_Unloading = 5,
        eLivingWorldRecipeStatus_Count = 6,
    };

    /// Asset request callback of a recipe load: the recipe's name hash and the model key it was
    /// loaded for.
    class cLivingWorldSchemaRequest : public assman::cAssetRequestCallback
    {
        unsigned int RecipeHashName;
        unsigned __int64 LivingWorldModelKey;

    public:
        // 0x82AC68F0
        cLivingWorldSchemaRequest(unsigned int hashName, unsigned __int64 modelKey)
            : RecipeHashName(hashName)
            , LivingWorldModelKey(modelKey)
        {
        }

        cLivingWorldSchemaRequest(const char *recipeName, unsigned __int64 modelKey);

        virtual void OnComplete(assman::cAssetID assetID);
    };

    /// Asset request callback of a recipe unload: the recipe's name hash.
    class cLivingWorldSchemaUnloadRequest : public assman::cAssetRequestCallback
    {
        unsigned int RecipeHashName;

    public:
        cLivingWorldSchemaUnloadRequest(unsigned int hashName);

        /**
          \brief Unload request for the recipe named recipeName.
          \param recipeName  Recipe name; its hash is taken in lower case, as GenerateRecipeHash does.
        */
        // 0x82AD3F18
        cLivingWorldSchemaUnloadRequest(const char *recipeName)
        {
            char lowerCaseName[256];

            rw::core::stdc::StringToLowerCase(lowerCaseName, recipeName);
            RecipeHashName = GetHashValue32(lowerCaseName);
        }

        virtual void OnComplete(assman::cAssetID assetID);
    };

    /// A recipe of RecipeMapping: its asset, load state, user count, model category and model file.
    struct tLivingWorldRecipeInfo
    {
        assman::cAssetID AssetID;
        LivingWorldRecipeManager::eLivingWorldRecipeStatus Status;
        unsigned int Count;
        eLivingWorldModelCategory ModelCategory;
        const char *ModelFileName;

        // 0x82AC6910
        tLivingWorldRecipeInfo()
            : AssetID(assman::kNullAssetID)
            , Status(eLivingWorldRecipeStatus_NotLoading)
            , Count(0)
            , ModelCategory(eLivingWorldModelCategory_Count)
            , ModelFileName(NULL)
        {
        }

        /// A recipe about to be loaded for its first user: category and file from the model's attributes.
        // 0x82AC6948
        tLivingWorldRecipeInfo(const Attrib::Gen::livingworld_models &model)
            : AssetID(assman::kNullAssetID)
            , Status(eLivingWorldRecipeStatus_WaitingForLoad)
            , Count(1)
            , ModelCategory(model.Model_Type())
            , ModelFileName(model.Model_File_Name())
        {
        }
    };

    typedef eastl::fixed_map<unsigned int,LivingWorldRecipeManager::tLivingWorldRecipeInfo,64,0,eastl::less<unsigned int>,eastl::allocator> tLivingWorldRecipeMapping;
    /// A model of a recipe category (RecipeCategoryMapping): its key and whether it must be loaded.
    struct tLivingWorldRecipeCategoryEntryInfo
    {
        unsigned __int64 mModelKey;
        bool mRequired;

        // 0x82AC6A38
        tLivingWorldRecipeCategoryEntryInfo(unsigned __int64 modelKey, bool required)
            : mModelKey(modelKey)
            , mRequired(required)
        {
        }

        tLivingWorldRecipeCategoryEntryInfo();
    };

    typedef eastl::fixed_vector<LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator> tLivingWorldRecipeCategoryEntry;
    typedef eastl::fixed_hash_map<unsigned __int64,eastl::fixed_vector<LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator>,64,65,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> tLivingWorldRecipeCategoryMapping;
    typedef eastl::fixed_vector<unsigned __int64,64,0,eastl::allocator> tLivingWorldRecipeLoadingVector;
    typedef eastl::fixed_vector<LivingWorldRecipeManager::tLivingWorldRecipeInfo const *,64,0,eastl::allocator> tLivingWorldRecipeInfoList;
private:
    bool Initialized;
    Hermes::SmartHandle LWSchemaCompleteHandler;
    Hermes::SmartHandle LWSchemaUnloadCompleteHandler;
    eastl::fixed_map<unsigned int,LivingWorldRecipeManager::tLivingWorldRecipeInfo,64,0,eastl::less<unsigned int>,eastl::allocator> RecipeMapping;
    EA::Thread::AtomicInt<unsigned int> NumActiveLoadRequests;
    EA::Thread::AtomicInt<unsigned int> NumActiveUnloadRequests;
    unsigned int AllowableCategoryRecipes[4];
    static const unsigned int kMaxModelCategoryRecipies[4];
    static const int kMaxLivingWorldRecipesPerCategory = 4;
    eastl::fixed_hash_map<unsigned __int64,eastl::fixed_vector<LivingWorldRecipeManager::tLivingWorldRecipeCategoryEntryInfo,4,0,eastl::allocator>,64,65,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> RecipeCategoryMapping;
    eastl::fixed_vector<unsigned __int64,64,0,eastl::allocator> BaseModelQueuedLoadingVector;

public:
    LivingWorldRecipeManager();

    virtual ~LivingWorldRecipeManager();

    void Init(bool hitInitialLoadCount);

    void DeInit();

    bool LoadLivingWorldModelFromEntity(const unsigned __int64 entityKey);

    bool LoadLivingWorldModelFromEntity(const Attrib::Gen::livingworld_entities &entity);

    bool LoadLivingWorldModel(const unsigned __int64 modelKey);

    bool LoadLivingWorldModel(const Attrib::Gen::livingworld_models &model);

    void UnloadLivingWorldModelFromEntity(const unsigned __int64 entityKey);

    void UnloadLivingWorldModelFromEntity(const Attrib::Gen::livingworld_entities &entity);

    void UnloadLivingWorldModel(const unsigned __int64 modelKey);

    void UnloadLivingWorldModel(const Attrib::Gen::livingworld_models &model);

    void UnloadLivingWorldModel(assman::cAssetID assetID);

    void UnloadLivingWorldModel(const char *modelName);

private:
    eastl::rbtree_iterator<eastl::pair<unsigned int const ,LivingWorldRecipeManager::tLivingWorldRecipeInfo>,eastl::pair<unsigned int const ,LivingWorldRecipeManager::tLivingWorldRecipeInfo> *,eastl::pair<unsigned int const ,LivingWorldRecipeManager::tLivingWorldRecipeInfo> &> UnloadLivingWorldModel(eastl::rbtree_iterator<eastl::pair<unsigned int const ,LivingWorldRecipeManager::tLivingWorldRecipeInfo>,eastl::pair<unsigned int const ,LivingWorldRecipeManager::tLivingWorldRecipeInfo> *,eastl::pair<unsigned int const ,LivingWorldRecipeManager::tLivingWorldRecipeInfo> &> recipeIt);

public:
    bool IsLivingWorldModelLoadedFromEntity(const unsigned __int64 entityKey);

    bool IsLivingWorldModelLoadedFromEntity(const Attrib::Gen::livingworld_entities &entity);

    bool IsLivingWorldModelLoaded(const unsigned __int64 modelKey);

    bool IsLivingWorldModelLoaded(const Attrib::Gen::livingworld_models &model);

    bool IsLivingWorldModelLoaded(const char *modelName);

    bool IsLivingWorldModelLoaded(Schema::eMarqueeRecipe recipeID);

    assman::cAssetID GenerateModelAssetIDFromEntity(const unsigned __int64 entityKey) const;

    assman::cAssetID GenerateModelAssetIDFromEntity(const Attrib::Gen::livingworld_entities &entity) const;

    assman::cAssetID GenerateModelAssetID(const unsigned __int64 modelKey) const;

    assman::cAssetID GenerateModelAssetID(const Attrib::Gen::livingworld_models &model) const;

    void Update(float dT);

    // 0x82BF3198
    // The request counts are atomic (the asset manager's callbacks change them): an interlocked read.
    bool IsLoadingModels() const
    {
        return NumActiveLoadRequests.GetValue() > 0;
    }

    // 0x82BF31E0
    bool IsUnloadingModels() const
    {
        return NumActiveUnloadRequests.GetValue() > 0;
    }

    void ReceiveLWSchemaCompleteMsg(const cMsgAssetSimLWSchemaLoadComplete &msg);

    void ReceiveLWSchemaUnloadCompleteMsg(const cMsgAssetSimLWSchemaUnloadComplete &msg);

private:
    void LoadBaseModels(bool hitInitialLoadCount);

    void UnloadBaseModels();

    void UnloadEverything();

public:
    unsigned __int64 GetRandomSubModelKey(const unsigned __int64 &parentKey);

private:
    void InitRecipeMappings();

    void DeInitRecipeMappings();

public:
    unsigned int GetActiveRecipeCount(eLivingWorldModelCategory category) const;

    // The assert reports line 120 of the original header (#line).
    // 0x82AC6870
#line 118
    unsigned int GetAllowableRecipeCount(eLivingWorldModelCategory category) const
    {
        XCORE_ASSERT(category < eLivingWorldModelCategory_Count);
        return AllowableCategoryRecipes[category];
    }

    void LimitModelCategoryRecipes(eLivingWorldModelCategory category, unsigned int limit);

    void ResetModelCategoryRecipeLimits(eLivingWorldModelCategory category);

    void ResetModelCategoryRecipeLimits();

    static unsigned int GenerateRecipeHash(const char *name);

private:
    unsigned int DumpRecipeStats(unsigned int x, unsigned int y, unsigned int yOffset, float scale, eastl::fixed_vector<LivingWorldRecipeManager::tLivingWorldRecipeInfo const *,64,0,eastl::allocator> recipeInfoList[eLivingWorldRecipeStatus_Count]) const;
};

void RemoveAllLivingWorldMarqueeRecipes(void *formal);

void ResetLivingWorldMarqueeRecipeLimit(void *formal);

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_LIVINGWORLDRECIPEMANAGER_H
