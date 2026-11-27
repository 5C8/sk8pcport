// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::SkaterAssetManager: loads and frees the character recipes (skater models) of the AI skaters.

#ifndef AI_SKATER_ASSET_SKATERASSETMANAGER_H
#define AI_SKATER_ASSET_SKATERASSETMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "skaterasset.h"

namespace Sk8 {
namespace AI {

/// The AI skater asset manager: up to MAX_AI_SKATER_RECIPEES character recipe assets (SkaterAsset) for the AI
/// skaters; picks unlocked recipes the player and the living world do not use, loads, replaces and frees them, tracks
/// which peers and skaters registered each, and draws their state for debugging.
class SkaterAssetManager
{
public:
    // COMDAT .rdata 0x82034E18 (ai_lib.obj): initialized in the class.
    static const int MAX_AI_SKATER_RECIPEES = 4;
private:
    SkaterAsset mAISkaterAssets[MAX_AI_SKATER_RECIPEES];
    int mNumActiveAssets;

public:
    SkaterAssetManager();

    ~SkaterAssetManager();

    void Update();

    static bool IsRecipeUnlocked(Schema::eMarqueeRecipe characterRecipeId);

    static bool IsRecipeUsedByLivingWorld(Schema::eMarqueeRecipe characterRecipeId);

    static bool IsRecipeUsedByPlayer(Schema::eMarqueeRecipe characterRecipeId);

    static bool IsRecipeUsable(Schema::eMarqueeRecipe characterRecipeId);

    Schema::eMarqueeRecipe GetAnUnlockedUsableSkater(bool canBeAlreadyLoaded);

    void LoadSkaterRecipes(const eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> &recipeVector);

    bool LoadSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId);

    bool ReplaceSkaterRecipe(Schema::eMarqueeRecipe oldRecipeId, Schema::eMarqueeRecipe newRecipeId);

    void RegisterSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId, __int64 peerId, int skaterId);

    void UnregisterSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId, __int64 peerId);

    void ForceLoadSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId, const eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> &allRequiredRecipes);

    bool FreeSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId);

    bool ReplaceAnUnrequiredSkaterRecipe(const eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> &allRequiredRecipes, Schema::eMarqueeRecipe marqueeRecipeId);

    void FreeAllRecipees();

    bool AreAllAssetsLoaded() const;

    bool AreAllAssetsUnloaded() const;

    unsigned int GetLoadedAssetCount() const;

    unsigned int GetUnusedLoadedAssetCount() const;

    assman::cAssetID GetAssetId(Schema::eMarqueeRecipe marqueeRecipeId) const;

    bool HasRecipeBeenRequested(Schema::eMarqueeRecipe marqueeRecipeId) const;

    Schema::eMarqueeRecipe GetUnusedUnloadableRecipeId() const;

    Schema::eMarqueeRecipe GetCurrentlyUnusedRecipeId(bool canBeUnusable) const;

    void DebugDraw() const;

    int GetNumActiveAssets() const
    {
        return mNumActiveAssets;
    }

private:
    int FindSkaterAssetIndex(Schema::eMarqueeRecipe marqueeRecipeId) const;
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_ASSET_SKATERASSETMANAGER_H
