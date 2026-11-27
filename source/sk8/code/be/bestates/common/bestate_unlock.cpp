// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Unlock: the unlock overlay that pages through what the last challenge unlocked.

#include "bestate_unlock.h"

#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "challenge/progressiondata.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "sim/sim.h"

enum
{
    // Pages of the unlock overlay (mState), shown in this order.
    kUnlockState_PathChallenges = 0,           ///< New challenges of the last challenge's path (and the generic paths).
    kUnlockState_OppositePathChallenges = 1,   ///< New challenges of the opposite (hero / anti-hero) path.
    kUnlockState_Unlockables = 2,              ///< New unlockable items.
    kUnlockState_SaveAndClose = 3              ///< Done: auto-save or close.
};

enum
{
    // Apt screen states of the unlock overlay screen.
    kUnlockScreenState_Intro = 0,    ///< Intro played: show the first page.
    kUnlockScreenState_Refresh = 1   ///< Show the current page (mState, mCurrentPageNum).
};

namespace Sk8 {

#line 6
// 0x838A6AF8
BackEndState_Unlock::BackEndState_Unlock()
: BackEndState(), mNumPages(0), mCurrentPageNum(0), mState(0), mInputLocked(false)
{
}
// 0x838A6B88
void BackEndState_Unlock::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_UnlockOverlay, NULL);
    mState = kUnlockState_PathChallenges;
    mLastKey = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Instance().GetLastCompletedChallenge();











    SwitchState(kUnlockState_PathChallenges);
    mInputLocked = true;
}
// 0x838A6C00
void BackEndState_Unlock::OnLeave()
{
    CloseScreen(false);
}
// 0x838A6C40
void BackEndState_Unlock::OnIntroDone()
{

    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, kUnlockScreenState_Intro);
}
// 0x838A6C80
void BackEndState_Unlock::LockInput(bool lock)
{
    mInputLocked = lock;
}
// 0x838A6C98
int BackEndState_Unlock::GetOldHeroPointsPercentage() const
{
    float oldPercent = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetProgressionTowardsNextCoverage(BE::eMapProgCategory_Hero, mOldHeroPoints);
    if (oldPercent == 1.0f) // a full bar means the next coverage starts at 0
        oldPercent = 0.0f;

    return (int)(100.0f * oldPercent);
}
// 0x838A6D30
int BackEndState_Unlock::GetOldAntiHeroPointsPercentage() const
{
    float oldPercent = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetProgressionTowardsNextCoverage(BE::eMapProgCategory_AntiHero, mOldAntiHeroPoints);
    if (oldPercent == 1.0f) // a full bar means the next coverage starts at 0
        oldPercent = 0.0f;

    return (int)(100.0f * oldPercent);
}

// 0x838A6DC8
void BackEndState_Unlock::OnOutroDone()
{
    cMsgProgressActionDone msgActionDone(cProgressionManager::eActionType_Unlock);
    SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetBroadcaster().SendMsg(msgActionDone);
}
// 0x838A6E20
void BackEndState_Unlock::SaveAndClose()
{
    // The new unlocks have been seen.
    BE::UnlockablesBackEnd *unlockablesBE = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));
    unlockablesBE->ResetAllNewUnlocks();

    const BE::ProfileBackEnd *profileBackEnd = static_cast<const BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
    if (profileBackEnd->GetAutoSave()) // the memcard flow's auto-save closes the overlay when it is done
    {
        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_Memcard_Start_Flow();
        msg->mEntryState = EA::Memcard::MEMCARD_AUTO_SAVE;
        msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
        manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
    }
    else
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
    }
}
// 0x838A6F40
const eastl::vector<cImportedChallengeWrapper *,eastl::allocator> &BackEndState_Unlock::GetUnlockedChallenges() const
{
    return mUnlockedChallenges;
}
// 0x838A6F50
bool BackEndState_Unlock::ReceiveInput(int screenid, int keycode, int controller)
{
    if (mInputLocked)
        return false;

    // Accept turns the page; after the last page of a state the next state starts.
    if (keycode == FE::eAptInput_AptNext)
    {
        if (mCurrentPageNum + 1 == mNumPages)
        {
            SwitchState(mState + 1);
        }
        else
        {
            mCurrentPageNum++;

            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, kUnlockScreenState_Refresh);
        }
    }

    return false;
}
// 0x838A7010
void BackEndState_Unlock::SwitchState(int state)
{
    mState = state;
    // Work out the new state's page count; a state with nothing to show moves on to the next one.
    switch (mState)
    {
    case kUnlockState_SaveAndClose:
        {
            SaveAndClose();
        }
        break;

    case kUnlockState_Unlockables:
        {
            BE::UnlockablesBackEnd *unlockablesBE = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));
            eastl::vector<BE::UnlockablesBackEnd::UnlockableItem *, eastl::allocator> allUnlocks;
            unlockablesBE->GetAllNewUnlocksFiltered(allUnlocks);
            if (allUnlocks.size() == 0)
            {
                SwitchState(mState + 1);
                break;
            }
            else
            {
                mNumPages = (int)rw::math::vpu::Ceil(allUnlocks.size() / (float)NUM_UNLOCKS_PER_PAGE);

                mCurrentPageNum = 0;
            }

            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, kUnlockScreenState_Refresh);
        }
        break;

    case kUnlockState_OppositePathChallenges:
        {
            BE::eMapProgCategory path = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetChallengePath(mLastKey);
            BE::eMapProgCategory oppositePath = BE::eMapProgCategory_MAX;
            if (path == BE::eMapProgCategory_Hero)
            {
                oppositePath = BE::eMapProgCategory_AntiHero;
            }
            else if (path == BE::eMapProgCategory_AntiHero)
            {
                oppositePath = BE::eMapProgCategory_Hero;
            }
            else
            {
                // Not a hero / anti-hero challenge: there is no opposite path.
                SwitchState(mState + 1);
                break;
            }
            SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetAllNewUnlockedChallenges(oppositePath, &mUnlockedChallenges, false);
            if (mUnlockedChallenges.size() == 0)
            {
                SwitchState(mState + 1);
                break;
            }
            else
            {
                mNumPages = (int)rw::math::vpu::Ceil(mUnlockedChallenges.size() / (float)NUM_UNLOCKS_PER_PAGE);

                mCurrentPageNum = 0;
            }

            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, kUnlockScreenState_Refresh);
        }
        break;

    case kUnlockState_PathChallenges:
        SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetAllNewUnlockedChallenges(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetChallengePath(mLastKey), &mUnlockedChallenges, true);

        if (mUnlockedChallenges.size() == 0)
        {
            mNumPages = 1;
        }
        else
        {
            mNumPages = (int)rw::math::vpu::Ceil(mUnlockedChallenges.size() / (float)NUM_UNLOCKS_PER_PAGE);
        }
        mCurrentPageNum = 0;
        break;
    }
}

} // namespace Sk8
