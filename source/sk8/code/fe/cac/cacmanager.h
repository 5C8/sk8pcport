// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CaCManager: the Create-a-Character front end (state flow, part selection rings, character).

#ifndef FE_CAC_CACMANAGER_H
#define FE_CAC_CACMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "caccharactermanager.h"
#include "cacselectionringmanager.h"
#include "be/be_profile.h"    // ProfileBackEnd::eSponsorType
#include "eventsys/runtime/hermes.h"
#include "fe/fe_thumbnail.h"    // eCaCState, eCaCCategory, eCaCEvent
#include "generated/eventsys/messages/cmsgsnapshotcomplete.h"
#include "scaffold/core/confman/consolevar.h"
#include "xcore/impl/xvectorallocator.h"

namespace Anim {

struct HierarchyData;
class PlaybackData;

} // namespace Anim

namespace Sk8 {
namespace BE {

class CACBackEnd;

} // namespace BE

class Entity;

namespace FE {

static cVarBoolRef kbAnimateCACCharacter("FE_CAC", "kbAnimateCACCharacter", "Animate CAC Character", true, NULL);

/// The Create-a-Character front end: the CaC state (screen) flow and its categories, the part
/// selection rings, the character being edited, its animations and the commit of the changes to
/// the CaC back end.
class CaCManager
{
public:
    /// The morph target labels of a morph screen's left stick directions.
    struct CaCMorphTargetInfo
    {
        const eCaCState cacscreen;
        const char *leftstick_x_pos;
        const char *leftstick_x_neg;
        const char *leftstick_y_pos;
        const char *leftstick_y_neg;
    };

    /// The category and title label of a CaC state.
    struct CaCProgressionMapping
    {
        const eCaCState state;
        const eCaCCategory category;
        const unsigned int labelID;
    };

    /// The CaC event an Apt input maps to.
    struct CaCEventMapping
    {
        const eCaCEvent cacevent;
        const eAptInput inputevent;
    };

private:
    static const CaCManager::CaCEventMapping mEventMap[];
    static const CaCManager::CaCProgressionMapping mProgressionMap[];
    static const unsigned int mCategoryLabels[];
    eCaCState mCurrentState;
    eCaCState mPendingState;
    int mCaCScreenID;
    CaCSelectionRingManager mSelectionRing;
    unsigned int mIdleAnimCountdown;
    bool mCommitable;
    Sk8::BE::CACBackEnd *mCaCBackend;
    bool mShuttingDown;
    Sk8::BE::PLAYERS mActivePlayer;
    Sk8::BE::eCACSkateShopTypes mSkateShop;
    const Anim::HierarchyData *mAnimHierarchy;
    Anim::PlaybackData *mPlaybackData;
    xcore::XVectorPtr<AnimCmdSys::SQTExt> mBindPoseSQTs;
    Hermes::SmartHandle mSnapshotCompleteListener;
    bool mbSnapshotProcessing;
    CaCCharacterManager *mCharacters[1];
    bool mbActive;

public:
    CaCManager();

    ~CaCManager();

    void Initialize();

    void Purge();

    void Startup(eCACFlowCommands fromFlow);

    void Shutdown();

    Sk8::BE::eCACSkateShopTypes GetSkateshop() const
    {
        return mSkateShop;
    }

    bool IsActive()
    {
        return mbActive;
    }

    bool IsLoaded() const
    {
        return mCharacters[mActivePlayer] != NULL && mCharacters[mActivePlayer]->IsLoaded();
    }

    bool IsShuttingDown()
    {
        return mShuttingDown;
    }

    void Update(unsigned int dT);

    void SetCurrentState(eCaCState state);

private:
    eCaCState IncrementState(eCaCState fromState);

public:
    eCaCState IncrementState();

private:
    eCaCState IncrementCategory(eCaCState fromState);

public:
    eCaCState IncrementCategory();

private:
    eCaCState DecrementState(eCaCState fromState);

public:
    eCaCState DecrementState();

private:
    eCaCState DecrementCategory(eCaCState fromState);

public:
    eCaCState DecrementCategory();

    eCaCState GetCurrentState() const
    {
        return mCurrentState;
    }

    eCaCCategory GetCurrentCategory() const
    {
        return CaCManager::mProgressionMap[mCurrentState].category;
    }

    Sk8::BE::PLAYERS GetActivePlayer() const
    {
        return mActivePlayer;
    }

    void SetPendingState(eCaCState state)
    {
        mPendingState = state;
    }

    eCaCState IncrementPendingState();

    eCaCState IncrementPendingCategory();

    eCaCState DecrementPendingState();

    eCaCState DecrementPendingCategory();

    eCaCState GetPendingState() const
    {
        return mPendingState;
    }

    eCaCCategory GetPendingCategory() const
    {
        return CaCManager::mProgressionMap[mPendingState].category;
    }

    void SetCaCScreenID(const int screenID)
    {
        mCaCScreenID = screenID;
    }

    void GetCaCEventsForAptEvent(eastl::vector<int,eastl::allocator> &events, const eAptInput aptcode) const;

    int GetCaCScreenID() const;

    void SendState();

    void SendEvent(eCaCEvent eventID);

    void SendEvent(int keycode);

    void TakeSnapshot();

    unsigned int GetCount() const
    {
        return 1;
    }

    const Sk8::Entity *GetEntity(int i) const
    {
        return mCharacters[i];
    }

    bool isCommitable()
    {
        return mCommitable;
    }

    void CommitChanges(bool userSaidCommit);

    bool AnimationEnabled() const;

    unsigned int GetCategoryLabelLocalID(eCaCCategory category);

    unsigned int GetSubcategoryLabelLocalID(eCaCState subcategory);

    void GetSubcategoryRange(eCaCState &min, eCaCState &max, eCaCCategory curCat);

    Sk8::BE::_CACPartID GetCurrentRingItem() const;

    Sk8::BE::PARTSLOT GetPartSlotForState(eCaCState state) const;

    bool ChangeHairItemColour(int colourIndex, bool install);

    void ChangeSkinItemsColour(int colourIndex, bool install);

    void UpdateMorphValue(Sk8::BE::MORPH_ZONES zone, float morphValue);

    bool IsSnapshotProcessing() const
    {
        return mbSnapshotProcessing;
    }

    int GetSponsorshipStatus(Sk8::BE::ProfileBackEnd::eSponsorType sponsorType) const;

    void ShowRing(Sk8::BE::PARTSLOT slot, unsigned int manufacturer_id);

    void HideRing();

    bool AcceptCurrentRingSelection();

    void ChangeCharacterHair(Sk8::BE::eCACHeadHair hairstyle, int haircolour, bool install);

    void ChangeCharacterBeard(Sk8::BE::eCACBeard beardstyle, int beardcolour, bool install);

    void PreviewCurrentRingSelection();

    void PreviewItem(const Sk8::BE::_CACPartID &partID, const Sk8::BE::PARTSLOT slot);

    void RevertToInstalledItem(Sk8::BE::PARTSLOT slot);

    void RingNext(Sk8::BE::_CACPartID &nextID);

    void RingPrevious(Sk8::BE::_CACPartID &prevID);

    void RemoveItemFromCharacter(Sk8::BE::PARTSLOT slot);

    bool IsPartOwned(const Sk8::BE::_CACPartID &nextID) const;

    bool IsRingLoaded(unsigned int ringbrand) const;

    void GetCurrentHairAttributes(Sk8::BE::eCACHeadHair &hairStyle, int &hairColour) const;

    void GetCurrentBeardAttributes(Sk8::BE::eCACBeard &beardStyle, int &beardColour) const;

    void RotateCharacterByRadians(float rotateby);

    void SetCharacterIdleAnimation(eCaCAnimation anim, bool enforce)
    {
        if (mCharacters[mActivePlayer] != NULL)
            mCharacters[mActivePlayer]->SetCurrentIdleAnimation(anim, enforce);
    }

    void PlayCharacterAnimation(eCaCAnimation anim)
    {
        if (mCharacters[mActivePlayer] != NULL)
            mCharacters[mActivePlayer]->PlayAnimation(anim);
    }

    bool IsActiveCharacterReadyForSave() const
    {
        return mCharacters[mActivePlayer]->IsReadyForSave();
    }

    int GetAvailableItemsCount(eCaCState state, Sk8::BE::eCACSkateShopTypes skateshop) const;

    bool IsPlayerWearingPantsThatSupportBelt() const;

private:
    void SetFromFlow(eCACFlowCommands fromFlow);

    void SetupAnimation();

    void PrintOutPartDB();

    void ApplyPartsToCharacter(eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts);

    void ApplyPartsToCharacter(eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator> &affectedSlots);

    void EnsureCompatableParts(eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts);

    void ReceiveSnapshotCompleteMessage(const cMsgSnapshotComplete &msg);
};

extern const Util::FastString<36> kCACPlaybackDataName;

} // namespace FE
} // namespace Sk8

#endif // FE_CAC_CACMANAGER_H
