// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CACCharacter: the character shown and edited in Create-a-Character, built from a character recipe.

#ifndef FE_CAC_CACCHARACTER_H
#define FE_CAC_CACCHARACTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "recipes/caccharacterrecipeloader.h"

namespace Schema {

class CACPartsRecipeLoader;
class CharacterSchema;

} // namespace Schema

namespace rw {
namespace math {
namespace vpu {

class Matrix44;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
namespace FE {

/// The Create-a-Character skater: its recipe loader, the part swaps queued and in progress, and
/// where it is displayed.
class CACCharacter
{
public:
    enum eCACCharacterStatus
    {
        eCACCharacterStatus_InitialLoad = 0,
        eCACCharacterStatus_Idle = 1,
        eCACCharacterStatus_LoadingSwapRecipe = 2,
        eCACCharacterStatus_Swapping = 3,
        eCACCharacterStatus_Unloading = 4,
        eCACCharacterStatus_Unloaded = 5,
    };

private:
    static EA::Thread::Mutex sPendingOperationDoneMutex;
    static bool sPendingOperationDone;
    static unsigned int sSwapPartNum;
    EA::Thread::Mutex mFullRecipeOperationInProgressMutex;
    Schema::CharacterSchema *mReplacementPartSchema;
    Schema::CACCharacterRecipeLoader *mRecipeLoader;
    Schema::CACPartsRecipeLoader *mSwapPart;
    CACCharacter::eCACCharacterStatus mStatus;
    rw::math::vpu::Vector3 mPosition;
    float mRotation;
    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> mPartsQueue;

public:
    CACCharacter(const char *name, const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts);

    virtual ~CACCharacter();

    bool IsLoaded() const
    {
        return mRecipeLoader->IsLoaded();
    }

    bool IsLoading() const;

    bool IsUnloaded() const
    {
        return mStatus == eCACCharacterStatus_Unloaded;
    }

    void Load();

    void Unload();

    void SetMorphValue(Sk8::BE::MORPH_ZONES zone, float morphValue)
    {
        mRecipeLoader->SetMorphValue(zone, morphValue);
    }

    void UpdateMorphs()
    {
        mRecipeLoader->UpdateMorphs();
    }

    void UpdateMorphs(Sk8::BE::MORPH_ZONES zone)
    {
        mRecipeLoader->UpdateMorphs(zone);
    }

    Schema::CharacterSchema *GetRecipe() const
    {
        return mRecipeLoader->GetRecipe();
    }

    assman::cAssetID GetAssetID() const
    {
        return mRecipeLoader->GetAssetID();
    }

    bool IsPartSwapComplete() const
    {
        return mStatus == eCACCharacterStatus_Idle;
    }

    void Update(float dT);

    void SwapParts(const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts);

    void Display(rw::math::vpu::Vector3 &pos, float rot);

    void MoveAndRotate(rw::math::vpu::Vector3 &pos, float rot);

    void Rotate(float rotation);

private:
    static void PartSwapCompleted();

    void SwapPart(Schema::CharacterSchema *partRecipe);

    bool UpdateCharacterTransform(rw::math::vpu::Matrix44 &mat);

    void GetHeadMorphsForPres(Sk8::tMorphInfo &morphdata) const;

    void GetBodyMorphsForPres(Sk8::tMorphInfo &morphdata) const;
};

} // namespace FE
} // namespace Sk8

#endif // FE_CAC_CACCHARACTER_H
