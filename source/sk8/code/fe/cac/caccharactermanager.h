// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CaCCharacterManager: the Create-a-Character scene entity (character, skateboard, camera, animations).

#ifndef FE_CAC_CACCHARACTERMANAGER_H
#define FE_CAC_CACCHARACTERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "caccamera.h"
#include "cacposition.h"
#include "animcmd/animcommandsystem.h"
#include "be/cac/be_cac_defines.h"
#include "entity/Entity.h"
#include "fe/fe_thumbnail.h"    // eCaCState, eCaCEvent, eCaCAnimation
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "scaffold/util/FastString.h"
#include "entity/cacanim.h"
namespace Anim {

class cCACAnim;

} // namespace Anim

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace BE {

class CACBackEnd;

} // namespace BE
} // namespace Sk8

namespace assman {

class cAssetID;

} // namespace assman

namespace Sk8 {
namespace FE {

class CACCharacter;
class CACSkateboard;

/// The Create-a-Character scene as an entity: the player's character and skateboard being edited,
/// the CaC camera, the idle and reaction animations, and the loading state.
class CaCCharacterManager : public Sk8::Entity
{
public:
    enum eCACCharMgrStatus
    {
        CACCHARACTERMANAGER_NONE = 0,
        CACCHARACTERMANAGER_READY = 1,
        CACCHARACTERMANAGER_LOADING = 2,
        CACCHARACTERMANAGER_UNLOADING = 3,
    };

    static const float kZoomOffset;
    static const float kRotateXAxisOffset;
    static const float kRotateYAxisOffset;
private:
    eCaCState mCurrentState;
    float mCharacterRot;
    CACCamera mCamera;
    Sk8::BE::CACBackEnd *mCaCBackend;
    Anim::cCACAnim *mCACAnim;
    eCaCAnimation mCurrentAnimation;
    eCaCAnimation mIdleAnimation;
    CACCharacter *mCharacter;
    CaCCharacterManager::eCACCharMgrStatus mStatus;
    unsigned int mLoadingId;
    Sk8::CACPosition mPositions;
    Sk8::BE::PLAYERS mActivePlayer;
    CACSkateboard *mSkateboard;
    Util::FastString<36> mAnimations[13];

public:
    CaCCharacterManager(AnimCmdSys::SQTExt *bindposeSQTs);

    virtual ~CaCCharacterManager();

    void Initialize();

    void Purge();

    void Startup(Sk8::BE::PLAYERS playerNum, const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &playerParts);

    void Shutdown(bool applyNewRecipeToSkater);

    bool IsShutdown();

    bool IsLoaded() const;

    bool IsReadyForSave() const;

    void Update(unsigned int dT);

    void SetCurrentState(eCaCState state);

    void OnEvent(eCaCEvent eventID);

    void SwapParts(const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts);

    void UpdateMorphValue(Sk8::BE::MORPH_ZONES zone, float morphValue);

    Schema::CharacterSchema *GetRecipe() const;

    void GetCharacterAssetID(assman::cAssetID &assetID) const;

    virtual rw::math::vpu::Vector3 GetPosition() const
    {
        return rw::math::vpu::GetVector3_Zero();
    }

    virtual rw::math::vpu::Matrix44Affine GetTransform() const
    {
        return rw::math::vpu::GetMatrix44Affine_Identity();
    }

    virtual void SetPosition(const rw::math::vpu::Vector3 &pos)
    {
    }

    virtual void SetTransform(const rw::math::vpu::Matrix44Affine &transform)
    {
    }

    virtual void Reload()
    {
    }

    int GetPlayerID();

    void RotateCharacter(float rot);

    void PlayAnimation(eCaCAnimation anim);

    void SetCurrentIdleAnimation(eCaCAnimation anim, bool enforce);

private:
    void UpdateAnimations(unsigned int dT);

    void DebugDrawAnimSkeletons();

    void RefreshCharacter();

    eCaCAnimation GetAnimation();

    bool SelectionIsCool();

    void SetCharacterPosition();

    void SetSkateboardPosition();
};

} // namespace FE
} // namespace Sk8

#endif // FE_CAC_CACCHARACTERMANAGER_H
