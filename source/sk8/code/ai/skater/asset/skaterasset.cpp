// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkaterAsset: loads, replaces and frees the character recipe (skater model) of an AI skater, and registers it.

#include "skaterasset.h"

#include "assets/gameassetmanager.h"
#include "generated/eventsys/messages/cmsgassetpresdregschema.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "netforwards.h"
#include "recipes/marqueeskaterloader.h"
#include "rw/core/stdc/string.h"
#include "ai/aipaths/aipathdebug.h"

namespace Sk8 {

/// The game asset manager singleton (Sk8::TheGameAssetManager, the name the binary's strings keep).
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

namespace AI {

/**
  \brief Creates an unloaded asset with no recipe.
*/
// 0x827F8128
#line 26
SkaterAsset::SkaterAsset()
: mCharacterLoader(NULL)
, mRecipeId(Schema::eMarqueeRecipe_None)
, mAssetId()
, mStatus(eSkaterAssetLoadStatus_Unloaded)
, mCurrentAiUsageCount(0)
, mTotalAiUsageCount(0)
, mPendingRegistrationPeerId(Net::INVALID_PEERID)
, mPendingRegistrationSkaterId(-1)
, mPendingRegistration(false)
{
}

/**
  \brief Deletes the character loader.
*/
// 0x827F8170
#line 31
SkaterAsset::~SkaterAsset()
{
    delete mCharacterLoader;
    mCharacterLoader = NULL;
}

/**
  \brief Swaps two values.
  \param x  The first value.
  \param y  The second value.
*/
// 0x827FC5A0: SwapMember<Schema::CharacterRecipeLoader *>
template <typename T>
#line 38
void SwapMember(T &x, T &y)
{
    T temp = x;
    x = y;
    y = temp;
}

/**
  \brief Swaps the whole state with another asset.
  \param skaterAsset  The other asset.
*/
// 0x82805FA8
#line 46
void SkaterAsset::Swap(SkaterAsset *skaterAsset)
{
    if (this != skaterAsset)
    {
        SwapMember(mCharacterLoader, skaterAsset->mCharacterLoader);
        SwapMember(mRecipeId, skaterAsset->mRecipeId);
        SwapMember(mAssetId, skaterAsset->mAssetId);
        SwapMember(mStatus, skaterAsset->mStatus);
        SwapMember(mCurrentAiUsageCount, skaterAsset->mCurrentAiUsageCount);
        SwapMember(mTotalAiUsageCount, skaterAsset->mTotalAiUsageCount);
        SwapMember(mPendingRegistrationPeerId, skaterAsset->mPendingRegistrationPeerId);
        SwapMember(mPendingRegistrationSkaterId, skaterAsset->mPendingRegistrationSkaterId);
        SwapMember(mPendingRegistration, skaterAsset->mPendingRegistration);
    }
}

/**
  \brief Starts unloading the loaded character loader (it must be loaded and unused).
*/
// 0x827F81D8
#line 63
void SkaterAsset::UnloadCharacterLoader()
{
    XCORE_ASSERT(mCurrentAiUsageCount == 0);

    XCORE_ASSERT(mCharacterLoader != 0);

    XCORE_ASSERT_MSG(mStatus == eSkaterAssetLoadStatus_Loaded, "ERROR: Calling UnloadCharacterLoader on a skater asset loader when skater asset loader is not loaded. Current status of loader is %d.", mStatus);

    mCharacterLoader->Unload(NULL);
    mStatus = eSkaterAssetLoadStatus_Unloading;
}

/**
  \brief Starts loading a recipe; while the previous recipe is still unloading, the new one is loaded once it is
         unloaded (Update).
  \param marqueeRecipeId  The recipe.
*/
// 0x82806070
#line 76
void SkaterAsset::LoadRecipe(Schema::eMarqueeRecipe marqueeRecipeId)
{
    XCORE_ASSERT(mCurrentAiUsageCount == 0);
    mTotalAiUsageCount = 0;

    if (mCharacterLoader == NULL)
    {
        mRecipeId = marqueeRecipeId;
        mAssetId = assman::cAssetID();
        mStatus = eSkaterAssetLoadStatus_Loading;
        mCharacterLoader = new (kMemCategory_AI, "Schema::MarqueeSkaterLoader", EA::Allocator::MEM_PERM) Schema::MarqueeSkaterLoader(mRecipeId);
        mCharacterLoader->Load();

        OutputRecipeMessage("[AI] Skater Asset Requested: ", mRecipeId);
    }
    else
    {
        if (mStatus == eSkaterAssetLoadStatus_LoadingRequiresUnload)
        {
            // Still loading the recipe that was to be freed: load the new one in its place.
#line 96
            XCORE_PRINT("AiPath", "[AI] LoadingRequiresUnload skater now being replaced (via LoadRecipe)\n");
            mStatus = eSkaterAssetLoadStatus_LoadingRequiresReplace;
        }
        else
        {
            // The old recipe is unloading; Update loads mRecipeId once it is unloaded.
#line 102
            XCORE_ASSERT(mStatus == eSkaterAssetLoadStatus_Unloading);
            XCORE_ASSERT(mRecipeId == Schema::eMarqueeRecipe_None);
        }

        mRecipeId = marqueeRecipeId;
        OutputRecipeMessage("[AI] Skater Asset Requested (will replace unloading asset): ", marqueeRecipeId);
    }
}

/**
  \brief Replaces the recipe: a loading asset loads the new one when done, an unloading one loads it once unloaded,
         a loaded one is freed and then loads it.
  \param recipeId  The new recipe.
*/
// 0x82815638
#line 112
void SkaterAsset::ReplaceRecipe(Schema::eMarqueeRecipe recipeId)
{
    OutputRecipeMessage("[AI] Skater Asset REPLACE Requested, REPLACE: ", mRecipeId);
    OutputRecipeMessage("[AI]                                    WITH: ", recipeId);

    if (IsLoading())
    {
#line 119
        XCORE_PRINT("AiPath", "[AI] Asset that's currently loading now being replaced (via ReplaceRecipe)\n");
        mRecipeId = recipeId;
        mStatus = eSkaterAssetLoadStatus_LoadingRequiresReplace;
    }
    else if (mStatus == eSkaterAssetLoadStatus_Unloading)
    {
#line 124
        AIPATH_WARNING((mRecipeId == Schema::eMarqueeRecipe_None), "Replace recipe clobbering existing replace on unloading asset\n");
        XCORE_PRINT("AiPath", "[AI] Asset that's currently unloading now being replaced (via ReplaceRecipe)\n");
        mRecipeId = recipeId;
    }
    else
    {
#line 129
        XCORE_ASSERT_MSG(mStatus == eSkaterAssetLoadStatus_Loaded, "ERROR: Calling replace on a skater asset loader when skater asset loader is not loaded. Current status of loader is %d.", mStatus);
        FreeRecipe();
        mRecipeId = recipeId;
    }
}

/**
  \brief Frees the recipe: a loading asset is unloaded once loaded, a loaded one starts unloading. The asset then has
         no recipe, users or pending registration.
*/
// 0x82806228
#line 137
void SkaterAsset::FreeRecipe()
{
    if (IsLoading())
    {
        OutputRecipeMessage("[AI] Skater Asset Unloading: Deferring until loaded: ", mRecipeId);
#line 143
        XCORE_ASSERT(mCurrentAiUsageCount == 0);
        XCORE_ASSERT(mCharacterLoader != 0);
        mStatus = eSkaterAssetLoadStatus_LoadingRequiresUnload;
    }
    else if (mStatus == eSkaterAssetLoadStatus_Unloading)
    {
        OutputRecipeMessage("[AI] Skater Asset Unloading: Already unloading: ", mRecipeId);
    }
    else
    {
        OutputRecipeMessage("[AI] Skater Asset Unloading: ", mRecipeId);
        UnloadCharacterLoader();
    }

    mRecipeId = Schema::eMarqueeRecipe_None;
    mAssetId = assman::cAssetID();
    mCurrentAiUsageCount = 0;
    mTotalAiUsageCount = 0;
    mPendingRegistration = false;
    mPendingRegistrationPeerId = Net::INVALID_PEERID;
    mPendingRegistrationSkaterId = -1;
}

/**
  \brief Registers the loaded recipe for a peer and applies its attributes to a skater.
  \param peerId    The peer.
  \param skaterId  The skater.
*/
// 0x82806368
#line 173
void SkaterAsset::DoRegister(__int64 peerId, int skaterId)
{
    OutputRecipeMessage("[AI] Skater Asset Registered: ", mRecipeId);

    XCORE_ASSERT(IsLoaded());
    XCORE_ASSERT(mCharacterLoader != 0);
    XCORE_ASSERT(peerId != Net::INVALID_PEERID);
    XCORE_ASSERT(skaterId >= 0);

    mCharacterLoader->Register(peerId);
    mCharacterLoader->ApplyAttributes(skaterId);
}

/**
  \brief Registers the recipe for a skater: at once when it is loaded, else once it is (UpdateLoading).
  \param peerId    The skater's peer.
  \param skaterId  The skater.
*/
// 0x82820DF0
#line 187
void SkaterAsset::Register(__int64 peerId, int skaterId)
{
    XCORE_ASSERT(skaterId >= 0);

    if (mStatus == eSkaterAssetLoadStatus_Loading)
    {
        Update();
    }

    if (mStatus == eSkaterAssetLoadStatus_Loaded)
    {
        DoRegister(peerId, skaterId);
    }
    else
    {
        OutputRecipeMessage("[AI] Deferring Skater Asset Registration until loaded: ", mRecipeId);
#line 204
        AIPATH_WARNING((mPendingRegistration == false), "Recipe already pending reg on peerid %u skater %d - will lose that pending request!\n", mPendingRegistrationPeerId, mPendingRegistrationSkaterId);
        mPendingRegistrationPeerId = peerId;
        mPendingRegistrationSkaterId = skaterId;
        mPendingRegistration = true;
    }

#line 211
    XCORE_ASSERT_MSG(mCurrentAiUsageCount == 0, "Using same model for multiple skaters!");
    ++mCurrentAiUsageCount;

    // The total saturates instead of wrapping around.
    if (mTotalAiUsageCount < 0xFFFFFFFF)
    {
        ++mTotalAiUsageCount;
    }
}

/**
  \brief Unregisters the recipe for a peer (a loaded recipe tells the presentation thread to deregister it) and
         drops a pending registration.
  \param peerId  The peer.
*/
// 0x82820F80
#line 222
void SkaterAsset::Unregister(__int64 peerId)
{
    if (IsLoaded())
    {
        cMsgAssetPresDRegSchema msg(mAssetId, peerId, NULL);
        Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(msg);
    }
    else
    {
#line 231
        AIPATH_WARNING(mPendingRegistration, "Unpending unloaded recipe being unregistered?\n");
    }

    if (mPendingRegistration)
    {
        mPendingRegistration = false;
    }

#line 239
    XCORE_ASSERT(mCurrentAiUsageCount > 0);
    --mCurrentAiUsageCount;
}

/**
  \brief Finishes a load once the character loader has loaded: records the asset ID, does a pending registration,
         and frees or replaces a recipe that was freed or replaced while it loaded.
*/
// 0x828157F0
#line 244
void SkaterAsset::UpdateLoading()
{
    const eSkaterAssetLoadStatus status = mStatus;

    if (mCharacterLoader != NULL && mCharacterLoader->IsLoaded())
    {
        // The loader finished on another thread: make its results visible before reading them.
        __lwsync();
        mAssetId = mCharacterLoader->GetAssetID();

        char skaterName[Schema::MarqueeSkaterLoader::kCharacterNameMaxLength];
        GetSkaterName(skaterName, sizeof(skaterName), mRecipeId);

#line 259
        XCORE_PRINT("AiPath", "[AI] Skater Asset Loaded assetId %u (recipe = 0x%p): '%s'\n", static_cast<unsigned __int64>(mAssetId), mCharacterLoader->GetRecipe(), skaterName);
        XCORE_ASSERT_MSG(mAssetId != assman::kInvalidAssetID, "[AI] Skater Asset Loaded but returned invalid asset id for recipe '%s'!\n", skaterName);
        XCORE_ASSERT_MSG(TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(mAssetId) != NULL, "[AI] Recipe missing for assetId %u recipe '%s'!\n", static_cast<unsigned __int64>(mAssetId), skaterName);

        mStatus = eSkaterAssetLoadStatus_Loaded;

        if (mPendingRegistration)
        {
            if (status == eSkaterAssetLoadStatus_Loading)
            {
                OutputRecipeMessage("[AI] Deferred Skater Asset Registration: ", mRecipeId);
                DoRegister(mPendingRegistrationPeerId, mPendingRegistrationSkaterId);
                mPendingRegistrationPeerId = Net::INVALID_PEERID;
                mPendingRegistration = false;
                mPendingRegistrationSkaterId = -1;
                return;
            }

            OutputRecipeMessage("[AI] Wating for rest of load before doing Deferred Skater Asset Registration: ", mRecipeId);
        }

        if (status == eSkaterAssetLoadStatus_LoadingRequiresUnload)
        {
#line 286
            XCORE_PRINT("AiPath", "[AI] Asset just loaded required unloading - now freeing\n");
            FreeRecipe();
        }
        else if (status == eSkaterAssetLoadStatus_LoadingRequiresReplace)
        {
#line 291
            XCORE_PRINT("AiPath", "[AI] Asset just loaded required replace - now freeing (replace will occur after free)\n");
            // FreeRecipe clears the recipe; keep the replacement so that Update loads it once unloaded.
            const Schema::eMarqueeRecipe replaceRecipeId = mRecipeId;
            FreeRecipe();
            mRecipeId = replaceRecipeId;
        }
        else
        {
#line 301
            XCORE_ASSERT_MSG(status == eSkaterAssetLoadStatus_Loading, "Unexpected status %d\n", status);
        }
    }
}

/**
  \brief Advances loading and unloading; an unloaded character loader is deleted, then the next recipe (if any) is
         loaded.
*/
// 0x82815AD0
#line 308
void SkaterAsset::Update()
{
    switch (mStatus)
    {
        case eSkaterAssetLoadStatus_Unloaded:
        case eSkaterAssetLoadStatus_Loaded:
            break;

        case eSkaterAssetLoadStatus_Loading:
        case eSkaterAssetLoadStatus_LoadingRequiresUnload:
        case eSkaterAssetLoadStatus_LoadingRequiresReplace:
            UpdateLoading();
            break;

        case eSkaterAssetLoadStatus_Unloading:
#line 328
            XCORE_ASSERT(mCharacterLoader != 0);
            if (mCharacterLoader->IsUnloaded())
            {
                delete mCharacterLoader;
                mCharacterLoader = NULL;

                if (mRecipeId != Schema::eMarqueeRecipe_None)
                {
                    LoadRecipe(mRecipeId);
                }
                else
                {
                    mStatus = eSkaterAssetLoadStatus_Unloaded;
                }
            }
            break;

        default:
#line 348
            XCORE_ASSERT_MSG(false, "Unhandled status in AI::SkaterAsset - current status is %d.", mStatus);
            break;
    }
}

/**
  \brief The skater name of a recipe ("INVALID" for none).
  \param outString      The buffer.
  \param outStringSize  Its size.
  \param recipeId       The recipe.
*/
// 0x827F82A0
#line 354
void SkaterAsset::GetSkaterName(char *outString, unsigned int outStringSize, Schema::eMarqueeRecipe recipeId)
{
    if (Schema::MarqueeSkaterLoader::GetSkaterName(outString, outStringSize, recipeId) == NULL)
    {
        rw::core::stdc::Snprintf(outString, outStringSize, "INVALID");
    }
}

/**
  \brief Prints a message followed by a recipe's skater name on the AiPath channel.
  \param message   The message.
  \param recipeId  The recipe.
*/
// 0x827F8310
#line 362
void SkaterAsset::OutputRecipeMessage(const char *message, Schema::eMarqueeRecipe recipeId)
{
    char skaterName[Schema::MarqueeSkaterLoader::kCharacterNameMaxLength];
    GetSkaterName(skaterName, sizeof(skaterName), recipeId);

    XCORE_PRINT("AiPath", "%s '%s'\n", message, skaterName);
}

} // namespace AI
} // namespace Sk8
