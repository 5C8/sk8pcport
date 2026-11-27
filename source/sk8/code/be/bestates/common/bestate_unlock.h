// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Unlock: back-end state of the unlock overlay shown after a completed challenge.

#ifndef BE_BESTATES_COMMON_BESTATE_UNLOCK_H
#define BE_BESTATES_COMMON_BESTATE_UNLOCK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

struct cImportedChallengeWrapper;

namespace Sk8 {

/// Back-end state for the unlock overlay (eSk8FEScreenState_UnlockOverlay): pages through what the last
/// completed challenge unlocked (input keycode 2 turns the page, after the last page moves to the next
/// mState), shows the hero/anti-hero point change, then auto-saves the profile or pops the state.
class BackEndState_Unlock : public BackEndState
{
    int mNumPages;
    int mCurrentPageNum;
    int mState;
    static const int NUM_UNLOCKS_PER_PAGE = 6;
    unsigned __int64 mLastKey;
    bool mInputLocked;
    int mOldHeroPoints;
    int mOldAntiHeroPoints;
    eastl::vector<cImportedChallengeWrapper *,eastl::allocator> mUnlockedChallenges;

public:
    BackEndState_Unlock();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnIntroDone();

    virtual void OnOutroDone();

    virtual bool ReceiveInput(int screenid, int keycode, int controller);

    const eastl::vector<cImportedChallengeWrapper *,eastl::allocator> &GetUnlockedChallenges() const;

    int GetState() const
    {
        return mState;
    }

    int GetCurrentPage() const
    {
        return mCurrentPageNum;
    }

    void LockInput(bool lock);

    void SetOldHeroPoints(int heroPoints)
    {
        mOldHeroPoints = heroPoints;
    }

    void SetOldAntiHeroPoints(int heroPoints)
    {
        mOldAntiHeroPoints = heroPoints;
    }

    int GetOldHeroPoints() const;

    int GetOldAntiHeroPoints() const;

    int GetOldHeroPointsPercentage() const;

    int GetOldAntiHeroPointsPercentage() const;

private:
    void SaveAndClose();

    void SwitchState(int state);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_UNLOCK_H
