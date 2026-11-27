// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Replay: back end state of the replay editor and photo/replay viewer.

#include "bestate_replay.h"

#include "netmemory.h"
#include "be/be_replay.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_popup.h"
#include "be/bestates/filmchallenge/bestate_filmchallenge.h"
#include "be/bestates/sidekick/mediasave/bestate_photosave.h"
#include "be/bestates/sidekick/mediasave/bestate_replaysave.h"
#include "be/missions/be_deathracemission.h"
#include "be/missions/be_missionmanager.h"
#include "entity/actor.h"
#include "fe/apt/aptintegration.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgdatasysresetsystem.h"
#include "generated/eventsys/messages/cmsgentermanualtime.h"
#include "generated/eventsys/messages/cmsgenterrealtime.h"
#include "generated/eventsys/messages/cmsgreplayinmainguimode.h"
#include "generated/eventsys/messages/cmsgreplaysetmanualtcinput.h"
#include "generated/eventsys/messages/cmsgreplaysetstate.h"
#include "generated/eventsys/messages/cmsgreplayusereplaycameras.h"
#include "juice/juicehookmanager.h"
#include "main/hdcacheman.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "net/netuploadable.h"
#include "net/NetUtil.h"
#include "presentation/presentation.h"
#include "scene/icharacteranimsaver.h"
#include "scene/scenemanager.h"

namespace Sk8 {

/// Localizer labels of the photo upload popup: finding servers, waiting to retry, upload progress.
enum { kReplayStateLocIdFindingServers = 0x0EDF0A76, kReplayStateLocIdWaitingForNextAttempt = 0x69FA1944, kReplayStateLocIdUploading = 0xD959AA9D };
/// Popup button indices the replay popup callbacks test (names reconstructed): closed without a button, confirm.
enum { kReplayPopupButton_None = -1, kReplayPopupButton_Yes = 1 };



// 0x838BC620
BackEndState_Replay::BackEndState_Replay() : mReplayState(eReplayState_NONE), mReplayBarType(eReplayType_REPLAY_BUFFER), mShowingRatingBar(false), mLastExtrasOption(eStateExtrasOptions_None), mRTWResult(eStateRTWConfirmation_None), mOpenPhotoPercentPopup(false), mOpenUploadingPhotoPercentPopup(false), mOpenReplayRenderToWebPopup(false), mPhotoSwitchLock(false), mSlideShowEnabled(false), mSlideShowTimer(0), mMediaDownloadCompleteSetup(false), mFromLeaderboard(false), mRenderBackground(false), mWaitingForRenderSlotSelect(false)
{
    ResetSlots();

    asCall_renderToWebDone[0] = '\0';
    asCall_replayPhotoUploadSelectedDone[0] = '\0';

    mPositionForReplay.SetX(0.0f);
    mPositionForReplay.SetY(0.0f);
    mPositionForReplay.SetZ(0.0f);

    mDemoUploadStartFrame = 0;
    mDemoUploadEndFrame = 0;
}

// 0x838BC7A0
void BackEndState_Replay::OnEnter()
{
    mOpenPhotoPercentPopup = false;
    mOpenUploadingPhotoPercentPopup = false;
    mPhotoSwitchLock = false;
    mSlideShowEnabled = false;
    mSlideShowTimer = 0;
    mMediaDownloadCompleteSetup = false;

    if (ThePauseMan::IsValid())
    {
        ThePauseMan::Get().Push(kPAUSE_STATE_REPLAY);
    }


    SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Instance().LogReplayEvent();

    BackEndState_FilmChallenge *filmChallenge;
    filmChallenge = (BackEndState_FilmChallenge *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_MissionFilmChallenge);
    if (!filmChallenge->GetFilmActivatedReplay() && (mReplayBarType == eReplayType_REPLAY_BUFFER || mReplayBarType == eReplayType_MYMEDIA_MYSAVEDREPLAY))
    {
        cMsgEnterManualTime msg;
        SK8App->GetPresThreadBroadcaster().SendMsg(msg);
    }
    else
    {
        // A film challenge replay and the photo/footage viewers play through the replay cameras.
        cMsgReplayUseReplayCameras msg(true);
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);

    // The bar type decides the music, the replay start position and the picture background.




    switch (mReplayBarType)
    {
    case eReplayType_MYMEDIA_MYSAVEDREPLAY:
        {
            BE::ReplayEditingTimeline *replayTimeline = replayBackEnd->GetReplayTimeline();
            replayTimeline->SendTimelineToPresentation();

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.ChangeFEMusicState(FE::eFEMusicState_Replay);

            SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
            const Actor *actor = skaterManager.GetLocal();
            XCORE_ASSERT(actor);
            if (actor)
            {
                mPositionForReplay = actor->GetPosition();
            }
            else
            {
                mPositionForReplay.SetX(0.0f);
                mPositionForReplay.SetY(0.0f);
                mPositionForReplay.SetZ(0.0f);
            }
        }
        break;

    case eReplayType_REPLAY_BUFFER:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            be.ChangeFEMusicState(FE::eFEMusicState_Replay);
            SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
            const Actor *actor = skaterManager.GetLocal();
            XCORE_ASSERT(actor);
            if (actor)
            {
                mPositionForReplay = actor->GetPosition();
            }
            else
            {
                mPositionForReplay.SetX(0.0f);
                mPositionForReplay.SetY(0.0f);
                mPositionForReplay.SetZ(0.0f);
            }
        }
        break;

    case eReplayType_TOP_PHOTO:
        {
            LockPhotoSwitching();
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.EnableRenderBackground(true);
            mRenderBackground = true;
        }
        break;

    case eReplayType_SAVED_ONLINE_PHOTO:
    case eReplayType_MYMEDIA_MYSAVEDPHOTO:
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.EnableRenderBackground(true);
            mRenderBackground = true;
        }
        break;

    case eReplayType_VIEW_ONLINE_PHOTO:
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.EnableRenderBackground(true);
            mRenderBackground = true;
        }
        break;
    }


    replayBackEnd->SetReplayExtrasOpen(false);

    OpenScreen(FE::eSk8FEScreenState_ReplayOverlay, NULL);

    mIsAtLeftMarker = false;
    mIsAtRightMarker = false;

    // Saved photos and the footage viewer have no time controller.


    if (mReplayBarType == eReplayType_SAVED_ONLINE_PHOTO || mReplayBarType == eReplayType_MYMEDIA_MYSAVEDPHOTO || mReplayBarType == eReplayType_FOOTAGE_VIEWER)
    {
        BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
        replayBackEnd->SetTimeControllerInput(false);
    }
}

// 0x838BCC20
void BackEndState_Replay::OnLeave()
{
    Flow::StateMessage *message;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    FE::FrontEndPicture *fePic = fe.GetPicture();
    fePic->Reset();
    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    replayBackEnd->SetReplayState(false);

    BackEndState_FilmChallenge *filmChallenge;
    filmChallenge = (BackEndState_FilmChallenge *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_MissionFilmChallenge);

    if (!filmChallenge->GetFilmActivatedReplay())
    {
        cMsgEnterRealTime msg;
        SK8App->GetPresThreadBroadcaster().SendMsg(msg);
    }
    else
    {
        cMsgReplayInMainGUIMode msg(false);
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
        cMsgReplayUseReplayCameras msguse(false);
        Presentation::Get()->GetBroadcaster().SendMsg(msguse);
    }

    // Back to the media list the photo or replay was opened from.
    if (GetReplayBar() == eReplayType_MYMEDIA_MYSAVEDPHOTO)
    {
        StateManagerBackEnd &be = TheBackEndStateManager::Instance();
        BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
        be_sk->SetupMyMediaScreen(BE::ProfileBackEnd::eBrowserMode_Photos);
    }
    if (GetReplayBar() == eReplayType_MYMEDIA_MYSAVEDREPLAY)
    {
        StateManagerBackEnd &be = TheBackEndStateManager::Instance();
        BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
        be_sk->SetupMyMediaScreen(BE::ProfileBackEnd::eBrowserMode_Replays);


        cMsgDataSysResetSystem resetmsg;
        Presentation::Get()->GetBroadcaster().SendMsg(resetmsg);
    }

    if (GetReplayBar() == eReplayType_SAVED_ONLINE_PHOTO)
    {
        StateManagerBackEnd &be = TheBackEndStateManager::Instance();
        BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
        be_sk->SetupMyMediaScreen(BE::ProfileBackEnd::eBrowserMode_Download_Photos);
    }

    if (GetReplayBar() == eReplayType_FOOTAGE_VIEWER)
    {
        StateManagerBackEnd &be = TheBackEndStateManager::Instance();
        BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
        be_sk->SetupMyMediaScreen(BE::ProfileBackEnd::eBrowserMode_Download_Replays);
    }


    if (mRenderBackground)
    {
        fe.EnableRenderBackground(false);
        mRenderBackground = false;
    }
    CloseScreen(false);

    if (ThePauseMan::IsValid())
    {
        ThePauseMan::Get().Pull(kPAUSE_STATE_REPLAY);
    }


    Flow::Manager &manager = SK8App->GetFlowMan();
    message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_CloseReplay();
    manager.SendMessage(message);


    if (Net::IsInOnlineGame())
    {
        Flow::StateMessage *msgClosed = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OnlineExitReplay();
        manager.SendMessage(msgClosed);
    }

    if (GetReplayBar() == eReplayType_MYMEDIA_MYSAVEDREPLAY)
    {
        manager.SendMessage(new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_ExitReplay());
    }

    // Opened from a leaderboard: show it again.
    if (mFromLeaderboard)
    {
        StateManagerBackEnd &be = TheBackEndStateManager::Instance();

        if (BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_DeathRace)
        {
            BE::MissionBackEndManager::GetDeathRaceMission()->SetLeaderboardType(BE::eLeaderboardType_Final);
            be.PushHUDState(FE::eSk8HUDState_LeaderBoard);
        }
        else
        {

            BE::BaseMissionBackEnd *baseMissionBE = BE::MissionBackEndManager::GetActiveMission();

            if (baseMissionBE->GetMaxRounds() == 1)
            {
                baseMissionBE->SetLeaderboardType(BE::eLeaderboardType_Final);
            }
            else
            {
                baseMissionBE->SetLeaderboardType(BE::eLeaderboardType_Round);
            }

            sBEStateInfo beInfo;
            beInfo.mbKeepPrevious = true;
            be.PushHUDState(FE::eSk8HUDState_LeaderBoard, beInfo);
        }
        mFromLeaderboard = false;
    }
}
// 0x838BD0D8
void BackEndState_Replay::OnUpdate(unsigned int dT)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

    if (!Net::IsConnected())
    {
        switch (GetReplayBar())
        {
        case eReplayType_VIEW_ONLINE_PHOTO:
        case eReplayType_TOP_PHOTO:
            {
                // Online photos cannot be shown any more.
                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                be.PopState();
            }
            break;
        }



        if (mWaitingForRenderSlotSelect)
        {
            CloseRTWSlotSelector();
        }
    }
    if (mMediaDownloadCompleteSetup)
    {
        mMediaDownloadCompleteSetup = false;
        FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
        fePic->Setup(1);
    }


    if (!IsPhotoLockedState())
    {
        mSlideShowTimer--;
        if (mSlideShowTimer <= 0)
        {
            mSlideShowTimer = 0;
        }
    }
    if (GetIsSlideShowEnabled())
    {
        if (IsSlideShowPhotoSwitchAllowed())
        {
            NextPhoto();
        }
    }
    if (mOpenPhotoPercentPopup)
    {
        mOpenPhotoPercentPopup = false;
        char formattedName[512];
        unsigned int length;

        unsigned int loc_id = kReplayStateLocIdFindingServers;

        EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
        length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, 0);

        XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

        int PopupId;
        BE::ReplayBackEnd *replayBackEnd;


        PopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_UploadMessage, formattedName, PhotoUploadPopupCancel, UpdatePhotoUploadPopupStatus);
        replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
        replayBackEnd->SetPopupID(PopupId);
    }























    else if (mOpenReplayRenderToWebPopup)
    {
        XCORE_ASSERT_MSG(kbEnableDownloadableDEMO, "This can only be called in the demo");
        mOpenReplayRenderToWebPopup = false;
        if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
        {
            BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
            int demoSlot = 0;
            replayBackEnd->RenderToWeb(mDemoUploadStartFrame, mDemoUploadEndFrame, demoSlot);
        }
        else
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_NoHardDisk, RenderToWebCompleteCallback);
        }
    }
}
// 0x838BD3A0
void BackEndState_Replay::PhotoUploadPopupCancel(int popupId, int index, void *pObject)
{
    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    replayBackEnd->SetPopupID(-1);
}
// 0x838BD3E0
void BackEndState_Replay::OnGainFocus()
{

    if (ThePauseMan::IsValid())
    {
        ThePauseMan::Get().Pull(kPAUSE_STATE_REPLAY);

        if (!ThePauseMan::Get().IsPaused(kPAUSE_FLAG_SIM))
        {
            ThePauseMan::Get().Push(kPAUSE_STATE_FRONTEND);
        }

        ThePauseMan::Get().Push(kPAUSE_STATE_REPLAY);
    }
}
// 0x838BD460
bool BackEndState_Replay::OnMenuGetItemEnabled(int menuId, int index)
{
    if (Net::IsInOnlineGame() && mReplayBarType == eReplayType_REPLAY_BUFFER)
    {
        if (index == eStateExtrasOptions_RenderMovie)
            return false;
    }
    if (kbEnableDownloadableDEMO && mReplayBarType == eReplayType_REPLAY_BUFFER)
    {
        if (index == eStateExtrasOptions_SaveReplay)
            return false;
    }
    return true;
}

// 0x838BD500
bool BackEndState_Replay::ReceiveInput(int ScreenId, int keycode, int controller)
{

    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    if (!replayBackEnd->IsReplayExtrasOpen())
    {
        switch (keycode)
        {
        case FE::eAptInput_AptNext:
            {
                ManualTimeController::eManualTimeControlState currState = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetManualTimeControllerState();
                if (currState == ManualTimeController::kManualTimeControlState_Play)
                {

                    cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Stop);
                    SK8App->GetPresThreadBroadcaster().SendMsg(msg);
                }
                else
                {

                    cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Play);
                    SK8App->GetPresThreadBroadcaster().SendMsg(msg);
                }
            }
            break;

        case FE::eAptInput_AptRShift1:
            {
                cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_FrameForward);
                SK8App->GetPresThreadBroadcaster().SendMsg(msg);
            }

            break;

        case FE::eAptInput_AptRShift2:

            if (!mIsAtRightMarker)
            {
                cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Forward);
                SK8App->GetPresThreadBroadcaster().SendMsg(msg);
            }
            else
            {
                cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Stop);
                SK8App->GetPresThreadBroadcaster().SendMsg(msg);
            }

            break;

        case FE::eAptInput_AptLShift1:
            {
                cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_FrameRewind);
                SK8App->GetPresThreadBroadcaster().SendMsg(msg);
            }

            break;

        case FE::eAptInput_AptLShift2:

            if (!mIsAtLeftMarker)
            {
                cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Rewind);
                SK8App->GetPresThreadBroadcaster().SendMsg(msg);
            }
            else
            {
                cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Stop);
                SK8App->GetPresThreadBroadcaster().SendMsg(msg);
            }
            break;
        }
    }
    else
    {
        // The extras menu is open: stop the replay controls.


        cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_None);
        SK8App->GetPresThreadBroadcaster().SendMsg(msg);
    }

    return false;
}
/// \return  true while the replay is playing.
// 0x838BD7C0
bool BackEndState_Replay::IsPlaying() const
{
    ManualTimeController::eManualTimeControlState currState = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetManualTimeControllerState();
    return (currState == ManualTimeController::kManualTimeControlState_Play) ? true : false;
}
/// Saves the replay between the two frames.
// 0x838BD800
void BackEndState_Replay::SaveReplay(int startFrame, int endFrame)
{
    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    replayBackEnd->SaveReplay(startFrame, endFrame);
}

// 0x838BD848
void BackEndState_Replay::RenderToWeb(int startFrame, int endFrame, int slot)
{
    if (kbEnableDownloadableDEMO)
    {
        // Remembered for the upload once the popup is confirmed (OnUpdate).
        mDemoUploadStartFrame = startFrame;
        mDemoUploadEndFrame = endFrame;
        OpenDEMORTWConfimationPopup(GetIsSlotFull(0));
    }
    else
    {
        if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
        {
            BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
            replayBackEnd->RenderToWeb(startFrame, endFrame, slot);
        }
        else
        {

            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_NoHardDisk, RenderToWebCompleteCallback);
        }
    }
}
// 0x838BD928
void BackEndState_Replay::TakePhoto(int currentFrame)
{
}
/// Saves the skater animation of the replay between the two frames.
// 0x838BD938
void BackEndState_Replay::SaveReplaySkaterAnim(int startFrame, int endFrame)
{

    Scene::ICharacterAnimSaver *cas = SingletonHolder<Scene::SceneManager, DynamicMemorySingletonTypeTraits<Scene::SceneManager> >::Get().AnimSaver();
    cas->SaveReplaySkaterAnim(startFrame, endFrame);
}

// 0x838BD990
void BackEndState_Replay::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    switch (index)
    {
    case eStateExtrasOptions_Photo:
        {

            BackEndState_PhotoSave *photoSaveScreen = (BackEndState_PhotoSave *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_PhotoSave);
            BackEndState_ReplaySave *replaySaveScreen = (BackEndState_ReplaySave *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_ReplaySave);
            BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
            if (photoSaveScreen->IsReadyToOpen() && replaySaveScreen->IsReadyToOpen() && replayBackEnd->IsReadyForPhotoSave())
            {

                int currFrame = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetManualTimeCurrentFrame();
                replayBackEnd->TakePhoto(currFrame, false, BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_NONE);
            }
        }
        break;

    case eStateExtrasOptions_SaveReplay:
    case eStateExtrasOptions_RenderMovie:
    case eStateExtrasOptions_MyMedia:
    case eStateExtrasOptions_ReplayTutorial:
    case eStateExtrasOptions_DEBUG:
    case eStateExtrasOptions_Count:
    case eStateExtrasOptions_None:
        mLastExtrasOption = (eStateExtrasOptions)index;
        break;
    default:
        mLastExtrasOption = eStateExtrasOptions_None;
        break;
    }
}
/// Sets whether playback is at the end marker; reaching it while playing forward stops the replay.
// 0x838BDAC0
void BackEndState_Replay::SetIsAtRightMarker(bool flag)
{
    mIsAtRightMarker = flag;


    if (mIsAtRightMarker)
    {
        ManualTimeController::eManualTimeControlState currState = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetManualTimeControllerState();
        if (currState == ManualTimeController::kManualTimeControlState_Play || currState == ManualTimeController::kManualTimeControlState_Forward)
        {
            cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Stop);
            SK8App->GetPresThreadBroadcaster().SendMsg(msg);
        }
    }
}
// 0x838BDB60
void BackEndState_Replay::SetIsAtLeftMarker(bool flag)
{
    mIsAtLeftMarker = flag;


    if (mIsAtLeftMarker)
    {
        ManualTimeController::eManualTimeControlState currState = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetManualTimeControllerState();
        if (currState == ManualTimeController::kManualTimeControlState_Rewind)
        {
            cMsgReplaySetState msg(ManualTimeController::kManualTimeControlState_Stop);
            SK8App->GetPresThreadBroadcaster().SendMsg(msg);
        }
    }
}
/// Tells the flow to set up rendering the replay to the web.
// 0x838BDBF0
void BackEndState_Replay::SetupRenderToWeb()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *msg = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_SetupRenderToWeb();
    manager.SendMessage(msg);
}
// 0x838BDC98
void BackEndState_Replay::SetupPhotoToWeb()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *msg = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_SetupPhotoToWeb();
    manager.SendMessage(msg);

    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_ReplayPhotoUploadSelected, true, NULL, NULL, 0);
}
// 0x838BDD68
void BackEndState_Replay::UploadSavedPhoto(int slot, bool slotFull)
{
    mLastPhotoSlotSelected = slot;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    if (kbEnableDownloadableDEMO)
    {
        fe.OpenPopup(FE::eSk8FEPopup_Demo_PhotoToWeb_Confirmation, this, UploadPhotoConfirmCallback);
    }


    else if (slotFull)
        fe.OpenPopup(FE::eSk8FEPopup_PhotoToWeb_Confirmation, this, UploadPhotoConfirmCallback);
    else
        fe.OpenPopup(FE::eSk8FEPopup_PhotoToWeb_EmptyConfirmation, this, UploadPhotoConfirmCallback);
}

// 0x838BDE28
void BackEndState_Replay::UploadPhotoConfirmCallback(int popupId, int index, void *pObject)
{
    BackEndState_Replay *me = (BackEndState_Replay *)pObject;

    switch (index)
    {
    case kReplayPopupButton_Yes:
        {
            Flow::StateMessage_UploadFile *upload = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_UploadFile();

            eastl::string MediaFileName(SK8App->GetHDCacheMan().GetCacheHardDrivePath());
            if (kbEnableDownloadableDEMO)
            {
                MediaFileName.append("DEMOPHOTO");
            }
            else
            {
                MediaFileName.append(EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto()->GetFilename());
            }
            eastl::string thumbName(MediaFileName);

            MediaFileName.append(".JPG");
            thumbName.append("THUMB.JPG");

            upload->mUploadable = new ("MovieFileUpload") Net::FileUploadable(MediaFileName.c_str(), thumbName.c_str(), Net::CT_ScreenShot, me->GetLastPhotoSlotSelected());

            Flow::Manager &manager = SK8App->GetFlowMan();
            manager.SendMessage(upload);


            me->SetOpenPhotoPercentPopup(true);
        }
        break;
    }
}

/// Upload popup update: shows the upload progress text.
// 0x838BE068
void BackEndState_Replay::UpdatePhotoUploadPopupStatus(int screenId, int buttonIndex, void *pObject)
{
    BackEndState_Replay *replay = (BackEndState_Replay *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
    replay->SetUploadPopupText(kReplayStateLocIdUploading);
}
// 0x838BE0B0
void BackEndState_Replay::SetUploadPopupText(unsigned int loc_id)
{
    char formattedName[512];
    unsigned int length;


    BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
    switch (onlineBackEnd->GetUploadStatus().state)
    {
    case Net::US_FINDING_SERVERS:
        {

            loc_id = kReplayStateLocIdFindingServers;
        }
        break;
    case Net::US_WAITING_FOR_NEXT_ATTEMPT:
        {

            loc_id = kReplayStateLocIdWaitingForNextAttempt;
        }
        break;
    case Net::US_UPLOADING:
        break;
    default:
        return;
    }


    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, onlineBackEnd->GetUploadStatus().param);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetActivePopup()->SetDescription(formattedName);
    fe.GetActivePopup()->Refresh();
}
// 0x838BE1F0
void BackEndState_Replay::CloseRTWPopup()
{
    mWaitingForRenderSlotSelect = false;

    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    replayBackEnd->ClosePopup();

    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_RenderToWebDone, true, NULL, NULL, 0);
}
// 0x838BE258
void BackEndState_Replay::CloseRTWSlotSelector()
{
    mWaitingForRenderSlotSelect = false;

    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_CloseRTWSlotSelector, true, NULL, NULL, 0);
}
// 0x838BE2B0
void BackEndState_Replay::OpenRTWPopup()
{
    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    if (mOpenPhotoPercentPopup)
    {
        mOpenPhotoPercentPopup = false;
        mOpenUploadingPhotoPercentPopup = true;
    }
    replayBackEnd->OpenRTWPopup();
}
// 0x838BE310
void BackEndState_Replay::OpenRTWConfimationPopup(bool full)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    mRTWResult = eStateRTWConfirmation_None;
    if (full)
        fe.OpenPopup(FE::eSk8FEPopup_RenderToWeb_Confirmation, ExitConfirmCallback);
    else
        fe.OpenPopup(FE::eSk8FEPopup_RenderToWeb_EmptyConfirmation, ExitConfirmCallback);
}
// 0x838BE388
void BackEndState_Replay::OpenDEMORTWConfimationPopup(bool full)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    mRTWResult = eStateRTWConfirmation_None;

    fe.OpenPopup(FE::eSk8FEPopup_Demo_RenderToWeb_Confirmation, DemoRTWCallback);
}
// 0x838BE3D8
void BackEndState_Replay::ExitConfirmCallback(int popupId, int index, void *pObject)
{
    BackEndState_Replay *replay = (BackEndState_Replay *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
    if (index == kReplayPopupButton_Yes)
    {
        replay->SetRTWResult(eStateRTWConfirmation_Yes);
    }
    else
    {
        replay->SetRTWResult(eStateRTWConfirmation_No);
    }
}
// 0x838BE438
void BackEndState_Replay::DemoRTWCallback(int popupId, int index, void *pObject)
{
    if (index == kReplayPopupButton_Yes)
    {
        BackEndState_Replay *replay = (BackEndState_Replay *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
        replay->SetOpenReplayRenderToWebPopup(true);
    }
    else
    {
        FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
        aptInt.CallFunction(FE::eASCall_RenderToWebDone, true, NULL, NULL, 0);
    }
}
// 0x838BE4B8
void BackEndState_Replay::ReplayToSidekickPopupCallback(int popupId, int index, void *pObject)
{
    if (index == kReplayPopupButton_Yes)
    {


        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage_OpenSmartPhone *phone = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_OpenSmartPhone();

        phone->mSmartPhoneState = BackEndState_Sidekick::eSidekick_Media;
        phone->mGoToMyMedia = true;
        phone->mGoToOnlineMatchSetup = false;

        manager.SendMessage(phone);
    }
}


/// The replay was too long to upload: gives the time controller back to the player.
// 0x838BE598
void BackEndState_Replay::MaxUploadLengthExceededPopupCallback(int popupId, int index, void *pObject)
{
    cMsgReplaySetManualTCInput msg(true);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}

// 0x838BE5F0
void BackEndState_Replay::ShowUploadingDonePopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_Replay_UploadComplete, RenderToWebCompleteCallback);
}
#line 889
// 0x838BE630
void BackEndState_Replay::ShowEncodingCancelledPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_Replay_EncodeCancelled, RenderToWebCompleteCallback);
}
// 0x838BE670
void BackEndState_Replay::ShowUploadingCancelledPopup()
{
    TheBackEndStateManager::Instance().UnlockInput();
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_Replay_UploadCancelled, RenderToWebCompleteCallback);
}
// 0x838BE6B8
void BackEndState_Replay::ShowUploadingErrorPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_Replay_UploadError, RenderToWebCompleteCallback);
}
// 0x838BE6F8
void BackEndState_Replay::RenderToWebCompleteCallback(int popupId, int index, void *pObject)
{
    if (index != kReplayPopupButton_None)
    {
        FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
        aptInt.CallFunction(FE::eASCall_RenderToWebDone, true, NULL, NULL, 0);
    }
}
// 0x838BE758
void BackEndState_Replay::NextPhoto()
{
    if (IsPhotoSwitchAllowed())
    {
        LockPhotoSwitching();

        switch (mReplayBarType)
        {
        case eReplayType_MYMEDIA_MYSAVEDPHOTO:
            {
                MyProfilePhotoNextPhoto();
            }
            break;
        case eReplayType_SAVED_ONLINE_PHOTO:
            {
                DownloadedMediaPhotoNextPhoto();
            }
            break;
        case eReplayType_VIEW_ONLINE_PHOTO:
            {
                OnlineMediaPhotoNextPhoto();
            }
            break;
        default:
            {
                XCORE_ASSERT(xFAIL);
            }
        }
    }
}
/// Shows the previous photo of the list the viewer was opened from, unless photo switching is locked.
// 0x838BE808
void BackEndState_Replay::PrevPhoto()
{
    if (IsPhotoSwitchAllowed())
    {
        LockPhotoSwitching();

        switch (mReplayBarType)
        {
        case eReplayType_MYMEDIA_MYSAVEDPHOTO:
            {
                MyProfilePhotoPrevPhoto();
            }
            break;
        case eReplayType_SAVED_ONLINE_PHOTO:
            {
                DownloadedMediaPhotoPrevPhoto();
            }
            break;
        case eReplayType_VIEW_ONLINE_PHOTO:
            {
                OnlineMediaPhotoPrevPhoto();
            }
            break;
        default:
            {
                XCORE_ASSERT(xFAIL);
            }
        }
    }
}
/// Next photo of my saved photos: selects it in the sidekick media list and starts the memory card flow
/// that loads it.
// 0x838BE8B8
void BackEndState_Replay::MyProfilePhotoNextPhoto()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    if (profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Photos) <= 1)
        return;

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = EA::Memcard::MEMCARD_PHOTO_LOAD;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto();



    int currentSelection = be_sk->GetMediaSelectedIndex();
    currentSelection++;
    if (currentSelection >= profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Photos))
    {
        currentSelection = 0;
    }
    be_sk->SetMediaSelectedIndex(currentSelection);
    XCORE_PRINT("FE", "NextPhotoIndex is:%d", currentSelection);

    msg->mMemcardFile->SetFilename(profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Photos, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Photos, currentSelection)));
    msg->mMemcardFile->SetDontLoad(false);

    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}
// 0x838BEA98
void BackEndState_Replay::MyProfilePhotoPrevPhoto()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    if (profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Photos) <= 1)
        return;

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = EA::Memcard::MEMCARD_PHOTO_LOAD;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto();



    int currentSelection = be_sk->GetMediaSelectedIndex();
    currentSelection--;
    if (currentSelection < 0)
    {
        currentSelection = profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Photos) - 1;
    }
    be_sk->SetMediaSelectedIndex(currentSelection);
    XCORE_PRINT("FE", "PrevPhotoIndex is:%d", currentSelection);

    msg->mMemcardFile->SetFilename(profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Photos, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Photos, currentSelection)));
    msg->mMemcardFile->SetDontLoad(false);

    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}
// 0x838BEC78
void BackEndState_Replay::OnlineMediaPhotoNextPhoto()
{
    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);

    int currentSelection = be_sk->GetMediaSelectedIndex();
    currentSelection++;
    int blobArraySize = be_sk->GetServerMediaBlobIDSlotsFilled();
    if (currentSelection > blobArraySize - 1) currentSelection = 0;
    // Set twice in the binary.
    be_sk->SetMediaSelectedIndex(currentSelection);
    be_sk->SetMediaSelectedIndex(currentSelection);
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *photo = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerPhotoDownload();
    manager.SendMessage(photo);
}
// 0x838BEDA8
void BackEndState_Replay::OnlineMediaPhotoPrevPhoto()
{
    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);

    int currentSelection = be_sk->GetMediaSelectedIndex();
    currentSelection--;
    int blobArraySize = be_sk->GetServerMediaBlobIDSlotsFilled();
    if (currentSelection < 0) currentSelection = blobArraySize - 1;
    // Set twice in the binary.
    be_sk->SetMediaSelectedIndex(currentSelection);
    be_sk->SetMediaSelectedIndex(currentSelection);
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *photo = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerPhotoDownload();
    manager.SendMessage(photo);
}
// 0x838BEED0
void BackEndState_Replay::DownloadedMediaPhotoNextPhoto()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    if (profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Photos) <= 1)
        return;

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = EA::Memcard::MEMCARD_ONLINEPHOTO_LOAD;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlinePhoto();



    if (profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Photos) > 1) // checked again (shipped code)
    {
        int currentSelection = be_sk->GetMediaSelectedIndex();
        currentSelection++;
        if (currentSelection >= profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Photos))
        {
            currentSelection = 0;
        }
        be_sk->SetMediaSelectedIndex(currentSelection);
        XCORE_PRINT("FE", "NextPhotoIndex is:%d", currentSelection);

        msg->mMemcardFile->SetFilename(profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Download_Photos, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Download_Photos, currentSelection)));
        msg->mMemcardFile->SetDontLoad(false);

        manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
    }
}
// 0x838BF0C8
void BackEndState_Replay::DownloadedMediaPhotoPrevPhoto()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    if (profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Photos) <= 1)
        return;

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = EA::Memcard::MEMCARD_ONLINEPHOTO_LOAD;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlinePhoto();


    if (profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Photos) > 1)
    {
        int currentSelection = be_sk->GetMediaSelectedIndex();
        currentSelection--;
        if (currentSelection < 0)
        {
            currentSelection = profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Photos) - 1;
        }
        be_sk->SetMediaSelectedIndex(currentSelection);
        XCORE_PRINT("FE", "PrevPhotoIndex is:%d", currentSelection);

        msg->mMemcardFile->SetFilename(profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Download_Photos, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Download_Photos, currentSelection)));
        msg->mMemcardFile->SetDontLoad(false);

        manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
    }
}
// 0x838BF2C0
void BackEndState_Replay::ToggleSlideShow()
{
    const BE::ProfileBackEnd *profileBackEnd = (const BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    switch (mReplayBarType)
    {
    case eReplayType_MYMEDIA_MYSAVEDPHOTO:
        {
            if (profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Photos) > 1)
                mSlideShowEnabled = !mSlideShowEnabled;
        }
        break;
    case eReplayType_SAVED_ONLINE_PHOTO:
        {
            if (profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Photos) > 1)
                mSlideShowEnabled = !mSlideShowEnabled;
        }
        break;
    default:
        {
            mSlideShowEnabled = !mSlideShowEnabled;
        }
        break;
    }
}
// 0x838BF398
void BackEndState_Replay::ResetSlots()
{
    for (int i = 0; i < MAX_RTW_SLOTS; ++i)
    {
        mSlotsFull[i] = false;
        mThumbnailBlobIds[i] = 0;
    }
}

} // namespace Sk8
