// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkaterAssetManager: the character recipes (skater models) loaded for the AI skaters.

#include "skaterassetmanager.h"

#include "ai/aipaths/aipathdebug.h"
#include "be/be.h"
#include "be/be_players.h"
#include "be/be_unlockables.h"
#include "debug/debugoverlay.h"
#include "EASTL/algorithm.h"
#include "livingworld/livingworldrecipemanager.h"
#include "net/NetUtil.h"
#include "netforwards.h"
#include "recipes/marqueeskaterloader.h"
#include "rw/core/stdc/string.h"
#include "rw/math/random.h"

namespace Sk8 {
namespace AI {

static cVarBoolRef kbEnableAISkaterAssetDebug("AI_Skater_Asset", "kbEnableAISkaterAssetDebug", "kbEnableAISkaterAssetDebug", false, NULL);

// A loaded model no skater uses is swapped for another once it has been used by this many skaters.
enum { kUsesBeforeModelSwap = 2 };

/// \return The living world recipe manager.
static inline Sk8::LivingWorld::LivingWorldRecipeManager &GetLivingWorldRecipeManager()
{
    return SingletonHolder<Sk8::LivingWorld::LivingWorldRecipeManager, DynamicMemorySingletonTypeTraits<Sk8::LivingWorld::LivingWorldRecipeManager> >::Get();
}

/**
  \brief Creates the manager with no active assets.
*/
// 0x827F83C0
SkaterAssetManager::SkaterAssetManager()
: mNumActiveAssets(0)
#line 24
{
}

// 0x827F84A8
#line 28
SkaterAssetManager::~SkaterAssetManager()
{
}

/**
  \brief Updates every asset.
*/
// 0x82815C68
#line 33
void SkaterAssetManager::Update()
{
    for (int i = 0; i < MAX_AI_SKATER_RECIPEES; ++i)
    {
        mAISkaterAssets[i].Update();
    }
}

/**
  \brief The active asset of a recipe.
  \param marqueeRecipeId  The recipe.
  \return                 Its index, or -1.
*/
// 0x827F8518
#line 44
int SkaterAssetManager::FindSkaterAssetIndex(Schema::eMarqueeRecipe marqueeRecipeId) const
{
    for (int i = 0; i < mNumActiveAssets; ++i)
    {
        if (mAISkaterAssets[i].GetRecipeId() == marqueeRecipeId)
        {
            return i;
        }
    }

    return -1;
}

/**
  \brief Loads the recipes of an AI challenge, replacing recipes it does not need when no asset is free.
  \param recipeVector  The recipes.
*/
// 0x82829F70
#line 58
void SkaterAssetManager::LoadSkaterRecipes(const eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> &recipeVector)
{
    for (const Schema::eMarqueeRecipe *it = recipeVector.begin(); it != recipeVector.end(); ++it)
    {
        ForceLoadSkaterRecipe(*it, recipeVector);
    }
}

/**
  \brief Registers a loaded (or loading) recipe for a skater.
  \param marqueeRecipeId  The recipe.
  \param peerId           The skater's peer.
  \param skaterId         The skater.
*/
// 0x828210F0
#line 69
void SkaterAssetManager::RegisterSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId, __int64 peerId, int skaterId)
{
    XCORE_ASSERT(marqueeRecipeId > Schema::eMarqueeRecipe_None);
    XCORE_ASSERT(marqueeRecipeId < Schema::eMarqueeRecipe_MAX);

    const int index = FindSkaterAssetIndex(marqueeRecipeId);
    XCORE_ASSERT(index >= 0);
    if (index >= 0)
    {
        mAISkaterAssets[index].Register(peerId, skaterId);
    }
}

/**
  \brief Unregisters a recipe for a peer.
  \param marqueeRecipeId  The recipe.
  \param peerId           The peer.
*/
// 0x82821200
#line 84
void SkaterAssetManager::UnregisterSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId, __int64 peerId)
{
    XCORE_ASSERT(marqueeRecipeId > Schema::eMarqueeRecipe_None);
    XCORE_ASSERT(marqueeRecipeId < Schema::eMarqueeRecipe_MAX);

    const int index = FindSkaterAssetIndex(marqueeRecipeId);
    XCORE_ASSERT(index >= 0);
    if (index >= 0)
    {
        mAISkaterAssets[index].Unregister(peerId);
    }
}

/**
  \brief Loads a recipe, replacing one the required recipes do not include when no asset is free.
  \param marqueeRecipeId     The recipe.
  \param allRequiredRecipes  The recipes that must stay loaded.
*/
// 0x82821308
#line 99
void SkaterAssetManager::ForceLoadSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId, const eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> &allRequiredRecipes)
{
    // The load (or the replacement) is the assert's expression: it always runs.
#line 107
    XCORE_ASSERT_MSG(LoadSkaterRecipe(marqueeRecipeId) || ReplaceAnUnrequiredSkaterRecipe(allRequiredRecipes, marqueeRecipeId), "Failed to find and replace a skater recipe");
}

/**
  \brief Loads a recipe into a free asset.
  \param marqueeRecipeId  The recipe.
  \return                 Whether the recipe is loaded or loading (false when no asset is free).
*/
// 0x82806460
#line 113
bool SkaterAssetManager::LoadSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId)
{
    XCORE_ASSERT(marqueeRecipeId > Schema::eMarqueeRecipe_None);
    XCORE_ASSERT(marqueeRecipeId < Schema::eMarqueeRecipe_MAX);

    if (FindSkaterAssetIndex(marqueeRecipeId) >= 0)
    {
        return true;
    }

    if (mNumActiveAssets < MAX_AI_SKATER_RECIPEES)
    {
        mAISkaterAssets[mNumActiveAssets].LoadRecipe(marqueeRecipeId);
        ++mNumActiveAssets;
        return true;
    }

    return false;
}

/**
  \brief Replaces a loaded recipe by another.
  \param oldRecipeId  The loaded recipe.
  \param newRecipeId  The recipe to load in its place (must not be loaded).
  \return             Whether the old recipe was found.
*/
// 0x82815CC8
#line 144
bool SkaterAssetManager::ReplaceSkaterRecipe(Schema::eMarqueeRecipe oldRecipeId, Schema::eMarqueeRecipe newRecipeId)
{
    XCORE_ASSERT((oldRecipeId > Schema::eMarqueeRecipe_None) && (oldRecipeId < Schema::eMarqueeRecipe_MAX));
    XCORE_ASSERT((newRecipeId > Schema::eMarqueeRecipe_None) && (newRecipeId < Schema::eMarqueeRecipe_MAX));

    char oldSkaterName[Schema::MarqueeSkaterLoader::kCharacterNameMaxLength];
    char newSkaterName[Schema::MarqueeSkaterLoader::kCharacterNameMaxLength];
    SkaterAsset::GetSkaterName(oldSkaterName, sizeof(oldSkaterName), oldRecipeId);
    SkaterAsset::GetSkaterName(newSkaterName, sizeof(newSkaterName), newRecipeId);

    const int oldIndex = FindSkaterAssetIndex(oldRecipeId);
    XCORE_ASSERT_MSG(FindSkaterAssetIndex(newRecipeId) < 0, "Model already loaded!");

    if (oldIndex >= 0)
    {
#line 159
        XCORE_PRINT("AiPath", "[AI] Replacing unsused model '%s' with '%s'\n", oldSkaterName, newSkaterName);
        mAISkaterAssets[oldIndex].ReplaceRecipe(newRecipeId);
        return true;
    }

#line 166
    XCORE_PRINT("AiPath", "[AI] Warning: '%s' not loaded - can't replace it with '%s'!!", oldSkaterName, newSkaterName);
    return false;
}

/**
  \brief Frees a recipe; its asset is moved behind the active ones.
  \param marqueeRecipeId  The recipe.
  \return                 Whether the recipe was active.
*/
// 0x82806570
#line 173
bool SkaterAssetManager::FreeSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId)
{
    XCORE_ASSERT(marqueeRecipeId > Schema::eMarqueeRecipe_None);
    XCORE_ASSERT(marqueeRecipeId < Schema::eMarqueeRecipe_MAX);

    const int index = FindSkaterAssetIndex(marqueeRecipeId);
    if (index >= 0)
    {
        mAISkaterAssets[index].FreeRecipe();

        // Keep the active assets at the front: swap the freed one with the last active one.
        const int lastAssetIndex = mNumActiveAssets - 1;
#line 187
        XCORE_ASSERT(lastAssetIndex >= 0);
        mAISkaterAssets[index].Swap(&mAISkaterAssets[lastAssetIndex]);
        --mNumActiveAssets;
        return true;
    }

    return false;
}

/**
  \brief Replaces the first active recipe the required recipes do not include.
  \param allRequiredRecipes  The recipes that must stay loaded.
  \param marqueeRecipeId     The recipe to load.
  \return                    Whether a recipe was replaced.
*/
// 0x82815F10
#line 201
bool SkaterAssetManager::ReplaceAnUnrequiredSkaterRecipe(const eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> &allRequiredRecipes, Schema::eMarqueeRecipe marqueeRecipeId)
{
    for (int i = 0; i < mNumActiveAssets; ++i)
    {
        if (eastl::find(allRequiredRecipes.begin(), allRequiredRecipes.end(), mAISkaterAssets[i].GetRecipeId()) == allRequiredRecipes.end())
        {
            mAISkaterAssets[i].ReplaceRecipe(marqueeRecipeId);
            return true;
        }
    }

    return false;
}

/**
  \brief Frees every active recipe.
*/
// 0x828066C0
#line 232
void SkaterAssetManager::FreeAllRecipees()
{
    while (mNumActiveAssets > 0)
    {
        --mNumActiveAssets;
        mAISkaterAssets[mNumActiveAssets].FreeRecipe();
    }
}

/**
  \param marqueeRecipeId  The recipe.
  \return                 Whether the recipe is active.
*/
// 0x827F8568
#line 242
bool SkaterAssetManager::HasRecipeBeenRequested(Schema::eMarqueeRecipe marqueeRecipeId) const
{
    if (FindSkaterAssetIndex(marqueeRecipeId) >= 0)
    {
        return true;
    }

    return false;
}

/**
  \brief The asset ID of a loaded recipe.
  \param marqueeRecipeId  The recipe.
  \return                 The ID, or assman::kInvalidAssetID when the recipe is not loaded.
*/
// 0x827F85C8
#line 255
assman::cAssetID SkaterAssetManager::GetAssetId(Schema::eMarqueeRecipe marqueeRecipeId) const
{
    char skaterName[Schema::MarqueeSkaterLoader::kCharacterNameMaxLength];
    SkaterAsset::GetSkaterName(skaterName, sizeof(skaterName), marqueeRecipeId);

    const int index = FindSkaterAssetIndex(marqueeRecipeId);
    if (index >= 0)
    {
        if (mAISkaterAssets[index].IsLoaded())
        {
            const assman::cAssetID assetId = mAISkaterAssets[index].GetAssetId();

#line 267
            AIPATH_WARNING((assetId != assman::kInvalidAssetID), "[AI] Warning: Asset ID is invalid for loaded recipe: '%s'\n", skaterName);
            return assetId;
        }

#line 273
        XCORE_PRINT("AiPath", "[AI] Warning: Asset ID not yet loaded for: '%s'\n", skaterName);
    }
    else
    {
#line 280
        XCORE_PRINT("AiPath", "[AI] Warning: Asset ID not found for: '%s'\n", skaterName);
    }

    return assman::cAssetID(assman::kInvalidAssetID);
}

/**
  \brief Whether the player has unlocked a recipe for the AI skaters: the ambient skater recipes always, the
         characters the AI never uses never, the others once unlocked.
  \param characterRecipeId  The recipe.
  \return                   Whether it is unlocked.
*/
// 0x827F8790
#line 286
bool SkaterAssetManager::IsRecipeUnlocked(Schema::eMarqueeRecipe characterRecipeId)
{
    if (characterRecipeId == Schema::eMarqueeRecipe_ip_joel || characterRecipeId == Schema::eMarqueeRecipe_ip_slappy
        || characterRecipeId == Schema::eMarqueeRecipe_ip_mike1 || characterRecipeId == Schema::eMarqueeRecipe_tutorial_skater
        || characterRecipeId == Schema::eMarqueeRecipe_a_hero_skater || characterRecipeId == Schema::eMarqueeRecipe_big_black
        || characterRecipeId == Schema::eMarqueeRecipe_dem_bones || characterRecipeId == Schema::eMarqueeRecipe_Ambient_Skater_08)
    {
        return false;
    }

    if (characterRecipeId >= Schema::eMarqueeRecipe_Ambient_Skater_01 && characterRecipeId <= Schema::eMarqueeRecipe_Ambient_Skater_12)
    {
        return true;
    }

    char skaterName[Schema::MarqueeSkaterLoader::kCharacterNameMaxLength];
    const char *unlockName = Schema::MarqueeSkaterLoader::GetSkaterName(skaterName, sizeof(skaterName), characterRecipeId);

    if (unlockName == NULL)
    {
#line 315
        XCORE_PRINT("AiPath", "[AI] IsRecipeUnlocked() - GetSkaterName failed on characterRecipeId %d\n", characterRecipeId);
        return false;
    }

    Sk8::BE::UnlockablesBackEnd *unlockables = static_cast<Sk8::BE::UnlockablesBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    return unlockables->IsUnlocked(Sk8::BE::UnlockablesBackEnd::eUNLOCK_CHARACTERS, Sk8::BE::UnlockablesBackEnd::GetStringHash(unlockName));
}

/**
  \param characterRecipeId  The recipe.
  \return                   Whether the living world has the recipe loaded.
*/
// 0x82816000
#line 326
bool SkaterAssetManager::IsRecipeUsedByLivingWorld(Schema::eMarqueeRecipe characterRecipeId)
{
    return GetLivingWorldRecipeManager().IsLivingWorldModelLoaded(characterRecipeId);
}

/**
  \param characterRecipeId  The recipe.
  \return                   Whether the local player's skater uses the recipe.
*/
// 0x827F88E0
#line 335
bool SkaterAssetManager::IsRecipeUsedByPlayer(Schema::eMarqueeRecipe characterRecipeId)
{
    Sk8::BE::PlayersBackEnd *players = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));

    // Offline the local player has no peer ID.
    int playerSkaterId = players->GetActivePlayerIndexByPeerID(Sk8::Net::GetLocalPeerID());
    if (playerSkaterId < 0)
    {
        playerSkaterId = players->GetActivePlayerIndexByPeerID(Sk8::Net::INVALID_PEERID);
    }

#line 342
    XCORE_ASSERT(playerSkaterId >= 0);
    return characterRecipeId == players->GetPlayerCharacter(playerSkaterId);
}

/**
  \param characterRecipeId  The recipe.
  \return                   Whether an AI skater may use the recipe: unlocked, not the player's, not the living
                            world's.
*/
// 0x82816088
#line 350
bool SkaterAssetManager::IsRecipeUsable(Schema::eMarqueeRecipe characterRecipeId)
{
    if (IsRecipeUnlocked(characterRecipeId) && !IsRecipeUsedByPlayer(characterRecipeId) && !IsRecipeUsedByLivingWorld(characterRecipeId))
    {
        return true;
    }

    return false;
}

/**
  \brief Picks a usable recipe at random.
  \param canBeAlreadyLoaded  Whether recipes that are already active may be picked.
  \return                    The recipe, or eMarqueeRecipe_None when there is none.
*/
// 0x82816110
#line 360
Schema::eMarqueeRecipe SkaterAssetManager::GetAnUnlockedUsableSkater(bool canBeAlreadyLoaded)
{
    Schema::eMarqueeRecipe validRecipes[Schema::eMarqueeRecipe_MAX];
    unsigned int numValidRecipes = 0;

    for (int recipeId = Schema::eMarqueeRecipe_alex_chalmers; recipeId <= Schema::eMarqueeRecipe_Ambient_Skater_12; ++recipeId)
    {
        const Schema::eMarqueeRecipe recipe = static_cast<Schema::eMarqueeRecipe>(recipeId);

        if (IsRecipeUsable(recipe) && (canBeAlreadyLoaded || FindSkaterAssetIndex(recipe) < 0))
        {
            validRecipes[numValidRecipes++] = recipe;
        }
    }

    if (numValidRecipes != 0)
    {
        const unsigned int randIdx = rw::math::Random() % numValidRecipes;
#line 381
        XCORE_ASSERT(randIdx < numValidRecipes);
        return validRecipes[randIdx];
    }

    return Schema::eMarqueeRecipe_None;
}

/**
  \brief A loaded recipe no skater uses that should be swapped: used by enough skaters already, or no longer usable.
  \return The recipe, or eMarqueeRecipe_None.
*/
// 0x828162D0
#line 390
Schema::eMarqueeRecipe SkaterAssetManager::GetUnusedUnloadableRecipeId() const
{
    for (int i = 0; i < mNumActiveAssets; ++i)
    {
        const SkaterAsset &asset = mAISkaterAssets[i];

        if (asset.IsLoaded() && asset.GetCurrentAiUsageCount() == 0)
        {
            const Schema::eMarqueeRecipe recipeId = asset.GetRecipeId();

            if (asset.GetTotalAiUsageCount() >= kUsesBeforeModelSwap || !IsRecipeUsable(recipeId))
            {
                return recipeId;
            }
        }
    }

    return Schema::eMarqueeRecipe_None;
}

/**
  \brief A loaded recipe no skater uses.
  \param canBeUnusable  Whether a recipe that is no longer usable may be returned.
  \return               The recipe, or eMarqueeRecipe_None.
*/
// 0x82816380
#line 414
Schema::eMarqueeRecipe SkaterAssetManager::GetCurrentlyUnusedRecipeId(bool canBeUnusable) const
{
    for (int i = 0; i < mNumActiveAssets; ++i)
    {
        const SkaterAsset &asset = mAISkaterAssets[i];

        if (asset.IsLoaded() && asset.GetCurrentAiUsageCount() == 0)
        {
            const Schema::eMarqueeRecipe recipeId = asset.GetRecipeId();

            if (canBeUnusable || IsRecipeUsable(recipeId))
            {
                return recipeId;
            }
        }
    }

    return Schema::eMarqueeRecipe_None;
}

/**
  \return Whether every active asset is loaded.
*/
// 0x827F89B0
#line 433
bool SkaterAssetManager::AreAllAssetsLoaded() const
{
    for (int i = 0; i < mNumActiveAssets; ++i)
    {
        if (!mAISkaterAssets[i].IsLoaded())
        {
            return false;
        }
    }

    return true;
}

/**
  \return Whether every asset is unloaded.
*/
// 0x827F8A00
#line 447
bool SkaterAssetManager::AreAllAssetsUnloaded() const
{
    for (int i = 0; i < MAX_AI_SKATER_RECIPEES; ++i)
    {
        if (!mAISkaterAssets[i].IsUnloaded())
        {
            return false;
        }
    }

    return true;
}

/**
  \return The number of loaded active assets.
*/
// 0x827F8A48
#line 463
unsigned int SkaterAssetManager::GetLoadedAssetCount() const
{
    unsigned int count = 0;

    for (int i = 0; i < mNumActiveAssets; ++i)
    {
        if (mAISkaterAssets[i].IsLoaded())
        {
            ++count;
        }
    }

    return count;
}

/**
  \return The number of loaded active assets no skater uses.
*/
// 0x827F8A98
#line 479
unsigned int SkaterAssetManager::GetUnusedLoadedAssetCount() const
{
    unsigned int count = 0;

    for (int i = 0; i < mNumActiveAssets; ++i)
    {
        if (mAISkaterAssets[i].IsLoaded() && mAISkaterAssets[i].GetCurrentAiUsageCount() == 0)
        {
            ++count;
        }
    }

    return count;
}

/**
  \brief With AI_Skater_Asset kbEnableAISkaterAssetDebug, prints the assets, the recipes the living world or the
         player use, and the unlocked recipes.
*/
// 0x82816438
#line 495
void SkaterAssetManager::DebugDraw() const
{
    if (kbEnableAISkaterAssetDebug)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
        int textY = 10;
        char skaterName[Schema::MarqueeSkaterLoader::kCharacterNameMaxLength];
        char indexString[32];

        debugOverlay.PrintTextLine(450, textY, "SkaterAssetManager: %u active assets", mNumActiveAssets);

        for (int i = 0; i < MAX_AI_SKATER_RECIPEES; ++i)
        {
            const SkaterAsset &asset = mAISkaterAssets[i];

            if (!asset.IsUnloaded())
            {
                const Schema::eMarqueeRecipe recipeId = asset.GetRecipeId();
                const bool isLoaded = asset.IsLoaded();
                const bool isLoading = asset.IsLoading();

                skaterName[0] = 0;
                Schema::MarqueeSkaterLoader::GetSkaterName(skaterName, sizeof(skaterName), recipeId);
                debugOverlay.PrintTextLine(470, textY, "Asset %d '%s'%s%s", i, skaterName, isLoaded ? " LOADED" : "", isLoading ? " LOADING" : "");
            }
        }

        debugOverlay.PrintTextLine(450, textY, "SkaterAssetManager: In use by LivingWorld:");

        for (int recipeId = Schema::eMarqueeRecipe_alex_chalmers; recipeId <= Schema::eMarqueeRecipe_Ambient_Skater_12; ++recipeId)
        {
            const Schema::eMarqueeRecipe recipe = static_cast<Schema::eMarqueeRecipe>(recipeId);
            const bool usedByLivingWorld = IsRecipeUsedByLivingWorld(recipe);
            const bool usedByPlayer = IsRecipeUsedByPlayer(recipe);

            if (usedByLivingWorld || usedByPlayer)
            {
                skaterName[0] = 0;
                Schema::MarqueeSkaterLoader::GetSkaterName(skaterName, sizeof(skaterName), recipe);

                const int index = FindSkaterAssetIndex(recipe);
                const char *unlockedString = IsRecipeUnlocked(recipe) ? " UNLOCKED" : "";
                const char *usableString = IsRecipeUsable(recipe) ? " USABLE" : "";
                const char *playerString = usedByPlayer ? " PLAYER" : "";
                const char *livingWorldString = usedByLivingWorld ? "" : " NOT LW";

                indexString[0] = 0;
                if (index >= 0)
                {
                    rw::core::stdc::Snprintf(indexString, sizeof(indexString), "idx=%d", index);
                }

                debugOverlay.PrintTextLine(470, textY, "'%s' %s%s%s%s%s", skaterName, indexString, unlockedString, usableString, playerString, livingWorldString);
            }
        }

        debugOverlay.PrintTextLine(450, textY, "SkaterAssetManager: Unlocked:");

        for (int recipeId = Schema::eMarqueeRecipe_alex_chalmers; recipeId <= Schema::eMarqueeRecipe_Ambient_Skater_12; ++recipeId)
        {
            const Schema::eMarqueeRecipe recipe = static_cast<Schema::eMarqueeRecipe>(recipeId);

            if (IsRecipeUnlocked(recipe))
            {
                skaterName[0] = 0;
                Schema::MarqueeSkaterLoader::GetSkaterName(skaterName, sizeof(skaterName), recipe);

                const int index = FindSkaterAssetIndex(recipe);
                const char *usableString = IsRecipeUsable(recipe) ? " USABLE" : "";

                indexString[0] = 0;
                if (index >= 0)
                {
                    rw::core::stdc::Snprintf(indexString, sizeof(indexString), "idx=%d", index);
                }

                debugOverlay.PrintTextLine(470, textY, "'%s' %s%s", skaterName, indexString, usableString);
            }
        }
    }
}

} // namespace AI
} // namespace Sk8
