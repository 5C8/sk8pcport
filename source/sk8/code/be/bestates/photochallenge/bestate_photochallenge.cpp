// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_PhotoChallenge: back end state of the photo challenge HUD.

#include "bestate_photochallenge.h"

#include "be/be_replay.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_medicalbill.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsghudcontinue.h"
#include "generated/eventsys/messages/cmsgnisphotoselect.h"
#include "generated/eventsys/messages/cmsgsetdsstwatermarking.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "presentation/presentation.h"
#include "rw/math/random.h"

/// Screen states of the photo challenge HUD movie (FrontEndManager::SetScreenState); names reconstructed from the HUD
/// states that set them.
enum
{
    kPhotoChallengeScreen_Hide = 0,         ///< Nothing shown.
    kPhotoChallengeScreen_Active = 1,       ///< Challenge running.
    kPhotoChallengeScreen_Success = 2,      ///< Challenge won.
    kPhotoChallengeScreen_Failed = 3,       ///< Challenge lost.
    kPhotoChallengeScreen_LeftArea = 4,     ///< The skater left the challenge area.
    kPhotoChallengeScreen_TakePicture = 5,  ///< Photo prompt.
    kPhotoChallengeScreen_ViewPhotos = 6    ///< Photo browser.
};

enum
{
    kPhotoChallengeLastPhotoIndex = 7,              ///< The photo browser cycles through photos 0..7.
    kPhotoChallengePopupButton_Save = 1,            ///< eSk8FEPopup_CoveragePhotoSave button that saves the photo.
    kPhotoChallengeRandomCoverageTypes = 13         ///< GetPhotoChallengeCoverageType draws from the first 13 types.
};

// kbFEGMissionFailedTimeout is defined in bestate_manager.cpp's anonymous namespace; the be_lib unity build (one TU)
// put that definition in front of this file. This redeclaration names the same variable there and lets the file
// compile on its own.
namespace {
extern cVarIntRef kbFEGMissionFailedTimeout;
}

#line 13
namespace {

cVarIntRef kbFEGeneralPhotoChallengeTimeout("FE", "kbFEGeneralPhotoChallengeTimeout", "Spot timeout for several photo hud states", 3000, 0, 5000, NULL);

}

namespace Sk8 {

// 0x838C17D8
BackEndState_PhotoChallenge::BackEndState_PhotoChallenge() : mPhotoCoverageActivated(false)
{
    mPhotoIntroduceOverlayId = -1;
    mPhotoScreenShotsOverlayId = -1;
    mPhotoChallengeState = FE::eSk8HUDPhotoState_Unknown;
    mSelectedPhotoIndex = 0;
}
/// Makes photo the active mission type and refreshes the mini map.
// 0x838C1850
void BackEndState_PhotoChallenge::OnEnter()
{
    OnScreenReady(-1);
    BE::MissionBackEndManager::SetActiveMissionType(Challenge::eChallengeTypes_Photo);

    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().RefreshMiniMap();   // 10/10 (HUD2): SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Refresh();

}

// 0x838C18B0
void BackEndState_PhotoChallenge::OnLeaveState(FE::eSk8HUDPhotoState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    switch (mPhotoChallengeState)
    {
    case FE::eSk8HUDPhotoState_ViewPhotos:
        {
            // Stores the state it already has (kept as the binary does).
            mPhotoChallengeState = FE::eSk8HUDPhotoState_ViewPhotos;
            int photoHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_PhotoChallenge);
            fe.SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_Hide);
            fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
            fe.GetHudManager().ShowTrickDisplay(true);
        }
        break;

    case FE::eSk8HUDPhotoState_LeftArea:
        {
            int photoHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_PhotoChallenge);
            fe.SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_Hide);
        }
        break;
    }
}











/// Enters a photo HUD state: opens the HUD, sets its screen state, records the result in the active mission or
/// pushes the sign up poster, end challenge options or medical bill state. Nothing happens while no mission is
/// active.
/// \param state  The state being entered.
// 0x838C19A0
void BackEndState_PhotoChallenge::OnEnterState(FE::eSk8HUDPhotoState state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    int photoHUDOverlay = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_PhotoChallenge);

    if (BE::MissionBackEndManager::IsMissionInactive())
        return;

    mPhotoChallengeState = state;

    switch (state)
    {
    case FE::eSk8HUDPhotoState_Load:
        fe.GetHudManager().OpenHUD(FE::HudManager::eChallengeHud_PhotoChallenge);
        break;

    case FE::eSk8HUDPhotoState_SignUpPoster:
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_SignUpPoster);

            // No photo HUD state until the poster's choice comes back.
            mPhotoChallengeState = FE::eSk8HUDPhotoState_Unknown;
        }
        break;

    case FE::eSk8HUDPhotoState_Hide:
        fe.SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_Hide);
        break;

    case FE::eSk8HUDPhotoState_Active:
        BE::MissionBackEndManager::GetActiveMission()->GrabDataFromDatabase();
        fe.SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_Active);
        break;

    case FE::eSk8HUDPhotoState_Success:
        BE::MissionBackEndManager::GetActiveMission()->SetWinState(true);
        fe.SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_Success);
        break;

    case FE::eSk8HUDPhotoState_Failed:
        BE::MissionBackEndManager::GetActiveMission()->SetWinState(false);
        fe.SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_Failed);
        break;

    case FE::eSk8HUDPhotoState_LeftArea:
        fe.SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_LeftArea);
        break;

    case FE::eSk8HUDPhotoState_TakePicture:
        fe.SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_TakePicture);
        break;

    case FE::eSk8HUDPhotoState_ViewPhotos:
        // The photo browser takes the screen: hide the mini map and the trick display.
        fe.SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_ViewPhotos);
        fe.GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);
        fe.GetHudManager().ShowTrickDisplay(false);
        break;

    case FE::eSk8HUDPhotoState_Options:
        {






















            XCORE_ASSERT(mPhotoScreenShotsOverlayId==-1);

            // The challenge carries on behind the end challenge options screen.
            mPhotoChallengeState = FE::eSk8HUDPhotoState_Active;

            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.SetState(FE::eSk8HUDState_EndChallengeOptions, -1);
        }
        break;

    case FE::eSk8HUDPhotoState_MedicalBill:
        {
            // Hall of meat photo: the medical bill shows the photo challenge's damage.
            BackEndState_MedicalBill *pMedicalBill = (BackEndState_MedicalBill *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_MedicalBill);
            pMedicalBill->SetIsHallOfMeatChallenge(true);
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_MedicalBill);
        }
        break;
    }
}






// 0x838C1C48
void BackEndState_PhotoChallenge::ClearIntroductionOverlay()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    if (mPhotoIntroduceOverlayId != -1)
    {
        fe.DestroyScreen(mPhotoIntroduceOverlayId);
        mPhotoIntroduceOverlayId = -1;
    }
}

// 0x838C1CA0
void BackEndState_PhotoChallenge::ClearScreenShotOverlay()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    if (mPhotoScreenShotsOverlayId != -1)
    {
        fe.DestroyScreen(mPhotoScreenShotsOverlayId);
        mPhotoScreenShotsOverlayId = -1;
    }
}

// 0x838C1CF8
void BackEndState_PhotoChallenge::SetState(int state)
{
    OnLeaveState(mPhotoChallengeState);

    mPhotoChallengeState = (FE::eSk8HUDPhotoState)state;
    mCurrentTimer = 0;

    OnEnterState(mPhotoChallengeState);
}
/// Takes the magazine photo of a coverage moment with a random coverage type.
// 0x838C1D58
void BackEndState_PhotoChallenge::CoveragePhotoSelected()
{

    Presentation *presentation = Presentation::Get();
    XCORE_ASSERT(presentation);

    if (GetPhotoChallengeCoverageType() != BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_NONE)
    {
        BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
        replayBackEnd->TakePhoto(presentation->GetDataSys().GetLastFrameNumberWritten(), true, GetPhotoChallengeCoverageType());
    }
    else
    {
        XCORE_ASSERT_MSG(false, "IF photo challenge is a coverage event, then coverage type shouldn't be NONE");
    }
}

// 0x838C1E38
void BackEndState_PhotoChallenge::OnUpdate(unsigned int dT)
{

    switch (mPhotoChallengeState)
    {
    case FE::eSk8HUDPhotoState_Success:         // UNPROVEN enumerator: an empty case group the binary keeps
        break;

    case FE::eSk8HUDPhotoState_LeftArea:        // UNPROVEN enumerator: an empty case group the binary keeps
        break;

    case FE::eSk8HUDPhotoState_TakePicture:     // UNPROVEN enumerator: an empty case group the binary keeps
        break;

    case FE::eSk8HUDPhotoState_Failed:
        mCurrentTimer += dT;

        if (mCurrentTimer >= kbFEGMissionFailedTimeout)
        {
            // The binary passes 2, eSk8HUDPhotoState_Active here; in the pro challenge state 2 is Hide (probably
            // copied from there; kept).
            SetState(FE::eSk8HUDPhotoState_Active);
        }
        break;
    }
}














/// Leaves the current HUD state, hides the HUD and destroys both overlays.
// 0x838C1EE0
void BackEndState_PhotoChallenge::OnLeave()
{
    OnLeaveState(mPhotoChallengeState);

    int photoHUDOverlay = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().GetHUD(FE::HudManager::eChallengeHud_PhotoChallenge);
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(photoHUDOverlay, kPhotoChallengeScreen_Hide);

    ClearIntroductionOverlay();
    ClearScreenShotOverlay();

    if (mPhotoCoverageActivated)
    {
        mPhotoCoverageActivated = false;
    }
}



// 0x838C1F70
bool BackEndState_PhotoChallenge::ReceiveInput(int ScreenId, int keycode, int controller)
{

    switch (mPhotoChallengeState)
    {
    case FE::eSk8HUDPhotoState_ViewPhotos:

        if (keycode == FE::eAptInput_AptPrevious)
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_BACK);
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PushState(FE::eSk8HUDState_EndChallengeOptions);
        }
        else if (!kbEnableDownloadableDEMO && keycode == FE::eAptInput_AptOption)
        {
            // An uncompleted coverage moment asks whether to save a magazine photo; anything else takes a plain one.
            if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengeCoverageMoment(BE::MissionBackEndManager::GetActiveMissionKey()) && !SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengeCompleted(BE::MissionBackEndManager::GetActiveMissionKey()))
            {
                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                fe.OpenPopup(FE::eSk8FEPopup_CoveragePhotoSave, SaveCoveragePhotoCallback);

                // No DSST watermark on the photo.
                cMsgSetDSSTWaterMarking msg(false);
                Presentation *presentation = Presentation::Get();
                if (presentation)
                {
                    presentation->GetBroadcaster().SendMsg(msg);
                }
            }
            else
            {
                Presentation *presentation = Presentation::Get();


                XCORE_ASSERT(presentation);

                BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
                replayBackEnd->TakePhoto(presentation->GetDataSys().GetLastFrameNumberWritten(), false, BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_NONE);
            }
        }
        else if (keycode == FE::eAptInput_AptRShift2)
        {
            mSelectedPhotoIndex++;

            // Wrap around to the first photo.
            if (mSelectedPhotoIndex > kPhotoChallengeLastPhotoIndex)
            {
                mSelectedPhotoIndex = 0;
            }

            cMsgNISPhotoSelect msg(mSelectedPhotoIndex);
            Presentation::Get()->GetBroadcaster().SendMsg(msg);

            FE::GlobalFEPlaySound(FE::FE_SOUND_PHOTOS_SCROLL);
        }
        else if (keycode == FE::eAptInput_AptLShift2)
        {
            mSelectedPhotoIndex--;

            // Wrap around to the last photo.
            if (mSelectedPhotoIndex < 0)
            {
                mSelectedPhotoIndex = kPhotoChallengeLastPhotoIndex;
            }

            cMsgNISPhotoSelect msg(mSelectedPhotoIndex);
            Presentation::Get()->GetBroadcaster().SendMsg(msg);

            FE::GlobalFEPlaySound(FE::FE_SOUND_PHOTOS_SCROLL);
        }
        break;
    }

    return false;
}



















/// Picks the coverage type of a coverage photo at random.
/// \return  One of the first kPhotoChallengeRandomCoverageTypes coverage types.
// 0x838C2218
BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES BackEndState_PhotoChallenge::GetPhotoChallengeCoverageType()
{

    BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES randme = (BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES)(rw::math::Random() % kPhotoChallengeRandomCoverageTypes);
    return randme;
}
// 0x838C2258
void BackEndState_PhotoChallenge::SaveCoveragePhotoCallback(int popupId, int index, void *pObject)
{
    if (index == kPhotoChallengePopupButton_Save)
    {
        Presentation *presentation = Presentation::Get();
        XCORE_ASSERT(presentation);

        BE::eMapProgCategory path = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Instance().GetChallengePath(BE::MissionBackEndManager::GetActiveMissionKey());

        BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
        int momentIndex = (path == BE::eMapProgCategory_Hero) ? profileBackEnd->GetHeroCoverageIndex() : profileBackEnd->GetAntiHeroCoverageIndex();
        int coverageIndex = (path == BE::eMapProgCategory_Hero) ? momentIndex + BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_PHOTOGRAFFITI : momentIndex;

        BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
        replayBackEnd->TakePhoto(presentation->GetDataSys().GetLastFrameNumberWritten(), true, (BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES)coverageIndex);

        if (path == BE::eMapProgCategory_Hero)
            profileBackEnd->IncrementHeroCoverageIndex();
        else
            profileBackEnd->IncrementAntiHeroCoverageIndex();
    }
}


/// Tells the challenge system the photo is done (cMsgHUDContinue).
// 0x838C23B0
void BackEndState_PhotoChallenge::PhotoDone()
{

    cMsgHUDContinue msg;
    SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
}

} // namespace Sk8
