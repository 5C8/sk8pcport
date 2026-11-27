// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The character asset of an AI skater.

#ifndef AI_SKATER_ASSET_SKATERASSET_H
#define AI_SKATER_ASSET_SKATERASSET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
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
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"

namespace Schema {

class CharacterRecipeLoader;

} // namespace Schema

namespace Sk8 {
namespace AI {

/// An AI skater's character asset: loads its marquee recipe through a character recipe loader and counts the AI
/// skaters using it.
class SkaterAsset
{
public:
    enum eSkaterAssetLoadStatus
    {
        eSkaterAssetLoadStatus_Unloaded = 0,
        eSkaterAssetLoadStatus_Loading = 1,
        eSkaterAssetLoadStatus_LoadingRequiresUnload = 2,
        eSkaterAssetLoadStatus_LoadingRequiresReplace = 3,
        eSkaterAssetLoadStatus_Loaded = 4,
        eSkaterAssetLoadStatus_Unloading = 5,
    };

private:
    Schema::CharacterRecipeLoader *mCharacterLoader;
    Schema::eMarqueeRecipe mRecipeId;
    assman::cAssetID mAssetId;
    SkaterAsset::eSkaterAssetLoadStatus mStatus;
    unsigned int mCurrentAiUsageCount;
    unsigned int mTotalAiUsageCount;
    __int64 mPendingRegistrationPeerId;
    int mPendingRegistrationSkaterId;
    bool mPendingRegistration;

public:
    SkaterAsset();

    ~SkaterAsset();

    void Swap(SkaterAsset *skaterAsset);

    void LoadRecipe(Schema::eMarqueeRecipe marqueeRecipeId);

    void ReplaceRecipe(Schema::eMarqueeRecipe recipeId);

    void Register(__int64 peerId, int skaterId);

    void Unregister(__int64 peerId);

    void FreeRecipe();

    void Update();

    // 0x827F5538
    Schema::eMarqueeRecipe GetRecipeId() const
    {
        return mRecipeId;
    }

    // 0x827F5548
    assman::cAssetID GetAssetId() const
    {
        return mAssetId;
    }

    // 0x827F5558
    bool IsLoading() const
    {
        return mStatus == eSkaterAssetLoadStatus_Loading || mStatus == eSkaterAssetLoadStatus_LoadingRequiresUnload
            || mStatus == eSkaterAssetLoadStatus_LoadingRequiresReplace;
    }

    // 0x827F5590
    bool IsLoaded() const
    {
        return mStatus == eSkaterAssetLoadStatus_Loaded;
    }

    // 0x827F55B0
    bool IsUnloaded() const
    {
        return mStatus == eSkaterAssetLoadStatus_Unloaded;
    }

    // 0x827F55C8
    unsigned int GetCurrentAiUsageCount() const
    {
        return mCurrentAiUsageCount;
    }

    // 0x827F55D8
    unsigned int GetTotalAiUsageCount() const
    {
        return mTotalAiUsageCount;
    }

    static void GetSkaterName(char *outString, unsigned int outStringSize, Schema::eMarqueeRecipe recipeId);

    static void OutputRecipeMessage(const char *message, Schema::eMarqueeRecipe recipeId);

private:
    void DoRegister(__int64 peerId, int skaterId);

    void UnloadCharacterLoader();

    void UpdateLoading();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_ASSET_SKATERASSET_H
