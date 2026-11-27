// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::ReplayMenuCmdTranslator: Apt command translator of the replay menu and editor: playback state, editing
/// timeline markers and keyframes, photos, saving, render-to-web upload and the rating bar.

#include "replaymenucmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_replay.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/mediasave/bestate_photosave.h"
#include "be/bestates/sidekick/mediasave/bestate_replaysave.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgreplaysetcurrentframe.h"
#include "generated/eventsys/messages/cmsgreplaysetmanualtcinput.h"
#include "generated/eventsys/messages/cmsgreplaysetstartendframe.h"
#include "generated/eventsys/messages/cmsgreplaysetstate.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;

/// Replay editor limits the front end asks for (no named constants in the binary).
enum
{
    kReplayMaxEffects = 11,     ///< Number of replay effects.
    kReplayMinSpeed = 25,       ///< Slowest playback speed, percent.
    kReplayMaxSpeed = 150,      ///< Fastest playback speed, percent.
    kReplayMaxKeyframes = 20,   ///< Most keyframes on the editing timeline.
};

AptNativeFunction *ReplayMenuCmdTranslator::psMethod_ReturnToGame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetStartFrame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetCurrentFrame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetEndFrame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetMarkerStartFrame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetMarkerEndFrame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_InitManualTime;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsReplayStatePlay;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsReplayStatePause;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsReplayStateFrameForward;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsReplayStateFrameRewind;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsReplayStateForward;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsReplayStateRewind;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetReplayBarType;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetReplayOff;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetReplayOn;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetExtrasOpen;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetRatingBarState;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetStartEndFrames;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GotoSaveMenu;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_RenderToWeb;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TakePhoto;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_ProfileSubmit;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_DeleteReplay;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_DownloadReplay;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_MovePlayheadToFrame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_MovePlayheadToMarker;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetLocalizedTimeString;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsGameDebug;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsHackForBill;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_DebugSaveAnim;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetLastExtrasOption;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetExtrasOption;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetIsSlotFull;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetupRenderToWeb;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_OpenRTWConfimationPopup;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetRTWConfimationResult;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_ResetRTWConfirmation;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_LocalizeEmptySlotText;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_LocalizeFullSlotText;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GoToSidekickMyMedia;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_OpenRatingMenu;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_PopRatingBar;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetIsAtRightMarker;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetIsAtLeftMarker;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_NextPhoto;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_PrevPhoto;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_DrawReplayHud;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TimelineReset;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TimelineAddKeyframe;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TimelineDeleteNearestKeyframe;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TimelineSetNearestKeyframe;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TimelineGetNearestKeyframe;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TimelineGetNearestNextKeyframe;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TimelineGetNextKeyframeFrame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TimelineGetPrevKeyframeFrame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_TimelineGetBeginKeyframeFrame;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_UpdateMTC;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetMaxCameras;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetMaxEffects;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetMinSpeed;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetMaxSpeed;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetMaxKeyframes;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_EnableReplayController;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_DisableReplayController;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetEffectSelection;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsNewTimelineLoaded;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetNewTimelineLoaded;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_OpenExitConfirmation;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetShouldExitReplay;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetShouldExitReplay;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetMTCStop;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetFootageLengthInFrames;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetLengthString;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetCameraString;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetSpeedString;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetSpeedPercentString;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_UploadSavedPhoto;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_ResetDynamicPictures;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SendMainGUIStateToController;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetManualTCState;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_ShowMaxUploadLengthExceeded;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsForcedTutorial;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_ToggleSlideShow;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_IsSlideshowPlaying;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_SetSaveMediaSlotSelected;
AptNativeFunction *ReplayMenuCmdTranslator::psMethod_GetNumPhotosInMode;

// 0x837E0578
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void ReplayMenuCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(ReturnToGame);
    APT_REGISTER_METHOD(GetStartFrame);
    APT_REGISTER_METHOD(GetCurrentFrame);
    APT_REGISTER_METHOD(GetEndFrame);
    APT_REGISTER_METHOD(GetMarkerStartFrame);
    APT_REGISTER_METHOD(GetMarkerEndFrame);
    APT_REGISTER_METHOD(InitManualTime);

    APT_REGISTER_METHOD(IsReplayStatePlay);
    APT_REGISTER_METHOD(IsReplayStatePause);
    APT_REGISTER_METHOD(IsReplayStateFrameForward);
    APT_REGISTER_METHOD(IsReplayStateFrameRewind);
    APT_REGISTER_METHOD(IsReplayStateForward);
    APT_REGISTER_METHOD(IsReplayStateRewind);

    APT_REGISTER_METHOD(GetReplayBarType);

    APT_REGISTER_METHOD(SetReplayOff);
    APT_REGISTER_METHOD(SetReplayOn);
    APT_REGISTER_METHOD(SetExtrasOpen);

    APT_REGISTER_METHOD(SetRatingBarState);
    APT_REGISTER_METHOD(SetStartEndFrames);


    APT_REGISTER_METHOD(GotoSaveMenu);
    APT_REGISTER_METHOD(RenderToWeb);
    APT_REGISTER_METHOD(TakePhoto);
    APT_REGISTER_METHOD(ProfileSubmit);
    APT_REGISTER_METHOD(DeleteReplay);
    APT_REGISTER_METHOD(DownloadReplay);

    APT_REGISTER_METHOD(MovePlayheadToFrame);
    APT_REGISTER_METHOD(MovePlayheadToMarker);
    APT_REGISTER_METHOD(GetLocalizedTimeString);
    APT_REGISTER_METHOD(IsGameDebug);
    APT_REGISTER_METHOD(IsHackForBill);

    APT_REGISTER_METHOD(DebugSaveAnim);
    APT_REGISTER_METHOD(GetLastExtrasOption);
    APT_REGISTER_METHOD(SetExtrasOption);
    APT_REGISTER_METHOD(GetIsSlotFull);

    APT_REGISTER_METHOD(SetupRenderToWeb);
    APT_REGISTER_METHOD(OpenRTWConfimationPopup);
    APT_REGISTER_METHOD(GetRTWConfimationResult);
    APT_REGISTER_METHOD(ResetRTWConfirmation);

    APT_REGISTER_METHOD(LocalizeEmptySlotText);
    APT_REGISTER_METHOD(LocalizeFullSlotText);

    APT_REGISTER_METHOD(GoToSidekickMyMedia);
    APT_REGISTER_METHOD(OpenRatingMenu);
    APT_REGISTER_METHOD(PopRatingBar);

    APT_REGISTER_METHOD(SetIsAtRightMarker);
    APT_REGISTER_METHOD(SetIsAtLeftMarker);

    APT_REGISTER_METHOD(NextPhoto);
    APT_REGISTER_METHOD(PrevPhoto);

    APT_REGISTER_METHOD(DrawReplayHud);

    APT_REGISTER_METHOD(TimelineReset);
    APT_REGISTER_METHOD(TimelineAddKeyframe);
    APT_REGISTER_METHOD(TimelineDeleteNearestKeyframe);
    APT_REGISTER_METHOD(TimelineSetNearestKeyframe);
    APT_REGISTER_METHOD(TimelineGetNearestKeyframe);
    APT_REGISTER_METHOD(TimelineGetNearestNextKeyframe);
    APT_REGISTER_METHOD(TimelineGetNextKeyframeFrame);
    APT_REGISTER_METHOD(TimelineGetPrevKeyframeFrame);
    APT_REGISTER_METHOD(TimelineGetBeginKeyframeFrame);
    APT_REGISTER_METHOD(UpdateMTC);

    APT_REGISTER_METHOD(GetMaxCameras);
    APT_REGISTER_METHOD(GetMaxEffects);
    APT_REGISTER_METHOD(GetMinSpeed);
    APT_REGISTER_METHOD(GetMaxSpeed);
    APT_REGISTER_METHOD(GetMaxKeyframes);

    APT_REGISTER_METHOD(EnableReplayController);
    APT_REGISTER_METHOD(DisableReplayController);
    APT_REGISTER_METHOD(SetEffectSelection);

    APT_REGISTER_METHOD(IsNewTimelineLoaded);
    APT_REGISTER_METHOD(SetNewTimelineLoaded);

    APT_REGISTER_METHOD(OpenExitConfirmation);
    APT_REGISTER_METHOD(GetShouldExitReplay);
    APT_REGISTER_METHOD(SetShouldExitReplay);

    APT_REGISTER_METHOD(SetMTCStop);
    APT_REGISTER_METHOD(GetFootageLengthInFrames);
    APT_REGISTER_METHOD(GetLengthString);
    APT_REGISTER_METHOD(GetCameraString);
    APT_REGISTER_METHOD(GetSpeedString);
    APT_REGISTER_METHOD(GetSpeedPercentString);

    APT_REGISTER_METHOD(UploadSavedPhoto);
    APT_REGISTER_METHOD(ResetDynamicPictures);

    APT_REGISTER_METHOD(SendMainGUIStateToController);
    APT_REGISTER_METHOD(GetManualTCState);

    APT_REGISTER_METHOD(ShowMaxUploadLengthExceeded);
    APT_REGISTER_METHOD(IsForcedTutorial);

    APT_REGISTER_METHOD(ToggleSlideShow);
    APT_REGISTER_METHOD(IsSlideshowPlaying);

    APT_REGISTER_METHOD(SetSaveMediaSlotSelected);
    APT_REGISTER_METHOD(GetNumPhotosInMode);
}

// 0x837E1748
/**
  \brief Leaves the replay menu (pops the back-end state).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_ReturnToGame(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PopState();

    return AptValueFactory::CreateUndefined();
}

// 0x837E1778
/**
  \brief The oldest frame the replay buffer still holds.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The frame number as an integer.
*/
#line 173
AptValue *ReplayMenuCmdTranslator::sMethod_GetStartFrame(AptValue *pThis, int nParams)
{
    Sk8::Presentation *presentation = Sk8::Presentation::Get();
    XCORE_ASSERT(presentation);
    int iStartFrame = presentation->GetDataSys().GetOldestFrameNumberWritten();
    return AptValueFactory::CreateInteger(iStartFrame);
}

// 0x837E1800
/**
  \brief The manual time controller's current frame.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The frame number as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetCurrentFrame(AptValue *pThis, int nParams)
{
    unsigned int currFrame = TheFrontEndManager::Instance().GetManualTimeCurrentFrame();
    return AptValueFactory::CreateInteger(currFrame);
}

// 0x837E1838
/**
  \brief The newest frame written to the replay buffer.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The frame number as an integer.
*/
#line 187
AptValue *ReplayMenuCmdTranslator::sMethod_GetEndFrame(AptValue *pThis, int nParams)
{
    Sk8::Presentation *presentation = Sk8::Presentation::Get();
    XCORE_ASSERT(presentation);
    int iEndFrame = presentation->GetDataSys().GetLastFrameNumberWritten();
    return AptValueFactory::CreateInteger(iEndFrame);
}

// 0x837E18C0
/**
  \brief The editing timeline's start marker.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The frame number as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetMarkerStartFrame(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    return AptValueFactory::CreateInteger(replayTimeline->GetStartFrame());
}

// 0x837E1900
/**
  \brief The editing timeline's end marker.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The frame number as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetMarkerEndFrame(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    return AptValueFactory::CreateInteger(replayTimeline->GetEndFrame());
}

// 0x837E1940
/**
  \brief Does nothing in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_InitManualTime(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837E1968
/**
  \brief Whether the replay is playing.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsReplayStatePlay(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    return AptValueFactory::CreateBoolean(replay->IsPlaying());
}

// 0x837E19A8
/**
  \brief Whether the replay is paused.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsReplayStatePause(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    return AptValueFactory::CreateBoolean(!replay->IsPlaying());
}

// 0x837E19F8
/**
  \brief Whether the replay steps forward frame by frame.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsReplayStateFrameForward(AptValue *pThis, int nParams)
{
    bool state = false;
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    if (replay->GetReplayState() == Sk8::BackEndState_Replay::eReplayState_FRAME_FORWARD)
        state = true;
    return AptValueFactory::CreateBoolean(state);
}

// 0x837E1A58
/**
  \brief Whether the replay steps backward frame by frame.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsReplayStateFrameRewind(AptValue *pThis, int nParams)
{
    bool state = false;
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    if (replay->GetReplayState() == Sk8::BackEndState_Replay::eReplayState_FRAME_REWIND)
        state = true;
    return AptValueFactory::CreateBoolean(state);
}

// 0x837E1AB8
/**
  \brief Whether the replay fast-forwards.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsReplayStateForward(AptValue *pThis, int nParams)
{
    bool state = false;
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    if (replay->GetReplayState() == Sk8::BackEndState_Replay::eReplayState_FORWARD)
        state = true;
    return AptValueFactory::CreateBoolean(state);
}

// 0x837E1B18
/**
  \brief Whether the replay rewinds.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsReplayStateRewind(AptValue *pThis, int nParams)
{
    bool state = false;
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    if (replay->GetReplayState() == Sk8::BackEndState_Replay::eReplayState_REWIND)
        state = true;
    return AptValueFactory::CreateBoolean(state);
}

// 0x837E1B78
/**
  \brief What is being viewed (selects the replay bar).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::BackEndState_Replay::eReplayType as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetReplayBarType(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    return AptValueFactory::CreateInteger(replay->GetReplayBar());
}

// 0x837E1BB8
/**
  \brief Turns the replay off.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetReplayOff(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    replayBackEnd->SetReplayState(false);
    return AptValueFactory::CreateUndefined();
}

// 0x837E1BF8
/**
  \brief Turns the replay on.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetReplayOn(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    replayBackEnd->SetReplayState(true);
    return AptValueFactory::CreateUndefined();
}

// 0x837E1C38
/**
  \brief Records whether the replay extras menu is open.
  \param pThis    Unused.
  \param nParams  One: open (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetExtrasOpen(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    replayBackEnd->SetReplayExtrasOpen(GetBoolParam(0));
    return AptValueFactory::CreateUndefined();
}

// 0x837E1C80
/**
  \brief Shows or hides the rating bar.
  \param pThis    Unused.
  \param nParams  One: on (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetRatingBarState(AptValue *pThis, int nParams)
{
    bool ratingBarOn = GetBoolParam(0);

    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    if (ratingBarOn)
        replay->SetRatingBar(true);
    else
        replay->SetRatingBar(false);

    return AptValueFactory::CreateUndefined();
}

// 0x837E1CF0
/**
  \brief Sets the editing timeline's start and end markers and tells the presentation thread, while the replay
         buffer is shown and the extras menu is closed.
  \param pThis    Unused.
  \param nParams  Two: start and end frames (parameters 0 and 1).
  \return         Undefined.
*/
#line 305
AptValue *ReplayMenuCmdTranslator::sMethod_SetStartEndFrames(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();

    XCORE_ASSERT_MSG(replay->GetReplayBar() == Sk8::BackEndState_Replay::eReplayType_REPLAY_BUFFER, "Setting start and end frames for replay shouldn't be called when NOT in ManualReplay");

    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    if (!replayBackEnd->IsReplayExtrasOpen())
    {
        if (be.GetState() == eSk8HUDState_Replay && replay->GetReplayBar() == Sk8::BackEndState_Replay::eReplayType_REPLAY_BUFFER)
        {
            Sk8::Presentation *presentation = Sk8::Presentation::Get();
            XCORE_ASSERT(presentation);
            int startFrame = GetIntParam(0);
            int endFrame = GetIntParam(1);
            replayTimeline->SetStartEndFrames(startFrame, endFrame);

            // Tell the presentation thread too.
            cMsgReplaySetStartEndFrame msg(startFrame, endFrame);
            SK8App->GetPresThreadBroadcaster().SendMsg(msg);
        }
    }

    return AptValueFactory::CreateUndefined();
}

// 0x837E1E58
/**
  \brief Saves the replay once the replay and photo save screens are ready to open.
  \param pThis    Unused.
  \param nParams  Two: passed on to Sk8::BackEndState_Replay::SaveReplay (parameters 0 and 1).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GotoSaveMenu(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_ReplaySave *replaySaveScreen = static_cast<Sk8::BackEndState_ReplaySave *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_ReplaySave));
    Sk8::BackEndState_PhotoSave *photoSaveScreen = static_cast<Sk8::BackEndState_PhotoSave *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PhotoSave));
    if (replaySaveScreen->IsReadyToOpen() && photoSaveScreen->IsReadyToOpen())
    {
        Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
        replay->SaveReplay(GetIntParam(0), GetIntParam(1));
    }

    return AptValueFactory::CreateUndefined();
}

// 0x837E1F08
/**
  \brief Renders a section of the replay for upload to the web.
  \param pThis    Unused.
  \param nParams  Three: start frame, end frame and a third value passed on to
                  Sk8::BackEndState_Replay::RenderToWeb (parameters 0 to 2).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_RenderToWeb(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();

    // The end frame sent on is the start plus the footage length the timeline computes (speed changes included).
    int startFrame = GetIntParam(0);
    int endFrame = GetIntParam(1);
    int calculatedEndFrame = startFrame + replayTimeline->GetFootageLengthInFrames(startFrame, endFrame);

    replay->RenderToWeb(startFrame, calculatedEndFrame, GetIntParam(2));

    return AptValueFactory::CreateUndefined();
}

// 0x837E1FA0
/**
  \brief Takes a photo.
  \param pThis    Unused.
  \param nParams  One: passed on to Sk8::BackEndState_Replay::TakePhoto (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TakePhoto(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->TakePhoto(GetIntParam(0));

    return AptValueFactory::CreateUndefined();
}

// 0x837E1FF0
/**
  \brief Does nothing in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_ProfileSubmit(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837E2018
/**
  \brief Does nothing in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_DeleteReplay(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837E2040
/**
  \brief Does nothing in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_DownloadReplay(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837E2068
/**
  \brief Moves the playhead to a frame (message to the presentation thread).
  \param pThis    Unused.
  \param nParams  One: the frame (parameter 0, an integer).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_MovePlayheadToFrame(AptValue *pThis, int nParams)
{
    int frame = GetIntParam(0);

    cMsgReplaySetCurrentFrame msg(frame);
    SK8App->GetPresThreadBroadcaster().SendMsg(msg);

    return AptValueFactory::CreateUndefined();
}

// 0x837E20E0
/**
  \brief Moves the playhead to a marker's frame (message to the presentation thread).
  \param pThis    Unused.
  \param nParams  One: the frame (parameter 0, a number).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_MovePlayheadToMarker(AptValue *pThis, int nParams)
{
    int frame = static_cast<int>(GetFloatParam(0));

    cMsgReplaySetCurrentFrame msg(frame);
    SK8App->GetPresThreadBroadcaster().SendMsg(msg);

    return AptValueFactory::CreateUndefined();
}

// 0x837E2168
/**
  \brief A frame count (60 per second) as localized time text: hours, minutes, seconds and hundredths.
  \param pThis    Unused.
  \param nParams  One: the frame count (parameter 0).
  \return         The text as a string.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetLocalizedTimeString(AptValue *pThis, int nParams)
{
    int frames = GetIntParam(0);
    float time = frames / 60.0f;

    char timeStr[128];
    char *localizedTimeStr = timeStr;

    if (time < 0.0f)
    {
        time = 0.0f;
    }

    int hours = static_cast<int>(time / 3600.0f);
    int minutes = static_cast<int>(time / 60.0f - hours * 60);
    int seconds = static_cast<int>(time - hours * 60 * 60 - minutes * 60);
    int milliseconds = static_cast<int>((time - static_cast<int>(time)) * 100.0f);

    EA::Localizer::LocalizerManager::FormatTime(localizedTimeStr, hours, minutes, seconds, milliseconds, false, 0);

    return AptValueFactory::CreateString(localizedTimeStr);
}

// 0x837E2340
/**
  \brief Whether debug replay options are shown; this build always says yes.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean (true).
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsGameDebug(AptValue *pThis, int nParams)
{
    bool isDebug = false;

    // Set unconditionally in this build (a debug-build switch in the original).
    isDebug = true;

    return AptValueFactory::CreateBoolean(isDebug);
}

// 0x837E2380
/**
  \brief Whether the "hack for Bill" replay options are shown; this build always says yes.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean (true).
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsHackForBill(AptValue *pThis, int nParams)
{
    bool isHackForBill = false;

    // Set unconditionally in this build.
    isHackForBill = true;

    return AptValueFactory::CreateBoolean(isHackForBill);
}

// 0x837E23C0
/**
  \brief Debug: saves the skater animation of a frame range.
  \param pThis    Unused.
  \param nParams  Two: start and end frames (parameters 0 and 1).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_DebugSaveAnim(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    int startFrame = GetIntParam(0);
    int endFrame = GetIntParam(1);

    replay->SaveReplaySkaterAnim(startFrame, endFrame);

    return AptValueFactory::CreateUndefined();
}

// 0x837E2420
/**
  \brief The last chosen extras option.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The option as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetLastExtrasOption(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    return AptValueFactory::CreateInteger(replay->GetLastExtrasOption());
}

// 0x837E2460
/**
  \brief Records the chosen extras option.
  \param pThis    Unused.
  \param nParams  One: the option (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetExtrasOption(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    int option = GetIntParam(0);
    replay->SetExtrasOption(option);
    return AptValueFactory::CreateUndefined();
}

// 0x837E24B0
/**
  \brief Whether a media save slot is in use.
  \param pThis    Unused.
  \param nParams  One: the slot index (parameter 0).
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetIsSlotFull(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    int slotIndex = GetIntParam(0);

    return AptValueFactory::CreateBoolean(replay->GetIsSlotFull(slotIndex));
}

// 0x837E2500
/**
  \brief Prepares the render-to-web upload.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetupRenderToWeb(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->SetupRenderToWeb();

    return AptValueFactory::CreateUndefined();
}

// 0x837E2540
/**
  \brief Opens the render-to-web confirmation popup.
  \param pThis    Unused.
  \param nParams  One: passed on to Sk8::BackEndState_Replay::OpenRTWConfimationPopup (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_OpenRTWConfimationPopup(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->OpenRTWConfimationPopup(GetBoolParam(0));

    return AptValueFactory::CreateUndefined();
}

// 0x837E2590
/**
  \brief The answer of the render-to-web confirmation popup.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::BackEndState_Replay::eStateRTWConfirmation as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetRTWConfimationResult(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->GetRTWConfimationResult(); // result unused (the binary makes this call)

    return AptValueFactory::CreateInteger(replay->GetRTWConfimationResult());
}

// 0x837E25D8
/**
  \brief Clears the render-to-web confirmation answer.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_ResetRTWConfirmation(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->SetRTWResult(Sk8::BackEndState_Replay::eStateRTWConfirmation_None);

    return AptValueFactory::CreateUndefined();
}

// 0x837E2620
/**
  \brief The localized text of an empty media save slot.
  \param pThis    Unused.
  \param nParams  One: the slot number (parameter 0).
  \return         The text as a string.
*/
#line 521
AptValue *ReplayMenuCmdTranslator::sMethod_LocalizeEmptySlotText(AptValue *pThis, int nParams)
{
    char formattedName[512];


    unsigned int loc_id = 0x7BF62E64; // string id hash
    int number = GetIntParam(0);

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, number);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837E26C0
/**
  \brief The localized text of a used media save slot.
  \param pThis    Unused.
  \param nParams  One: the slot number (parameter 0).
  \return         The text as a string.
*/
#line 538
AptValue *ReplayMenuCmdTranslator::sMethod_LocalizeFullSlotText(AptValue *pThis, int nParams)
{
    char formattedName[512];


    unsigned int loc_id = 0x4993C688; // string id hash
    int number = GetIntParam(0);

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, number);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837E2760
/**
  \brief Asks whether to leave the replay for the sidekick's media screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GoToSidekickMyMedia(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Get();
    fe.OpenPopup(eSk8FEPopup_Replay_To_Sidekick, Sk8::BackEndState_Replay::ReplayToSidekickPopupCallback, NULL);

    return AptValueFactory::CreateUndefined();
}

// 0x837E27B0
/**
  \brief Opens the rating menu over the replay (which stays loaded and visible).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_OpenRatingMenu(AptValue *pThis, int nParams)
{
    Sk8::sBEStateInfo beInfo;
    beInfo.mbKeepPrevious = true;
    beInfo.mbKeepPreviousVisible = true;

    TheStateManagerBackEnd::Instance().PushState(eSk8HUDState_RatingMenu, beInfo);

    return AptValueFactory::CreateUndefined();
}

// 0x837E2820
/**
  \brief Closes the rating menu (pops the back-end state).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_PopRatingBar(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PopState();

    return AptValueFactory::CreateUndefined();
}

// 0x837E2850
/**
  \brief Records whether the playhead is at the right (end) marker.
  \param pThis    Unused.
  \param nParams  One: the flag (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetIsAtRightMarker(AptValue *pThis, int nParams)
{
    bool flag = GetBoolParam(0);
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->SetIsAtRightMarker(flag);
    return AptValueFactory::CreateUndefined();
}

// 0x837E28A0
/**
  \brief Records whether the playhead is at the left (start) marker.
  \param pThis    Unused.
  \param nParams  One: the flag (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetIsAtLeftMarker(AptValue *pThis, int nParams)
{
    bool flag = GetBoolParam(0);
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->SetIsAtLeftMarker(flag);
    return AptValueFactory::CreateUndefined();
}

// 0x837E28F0
/**
  \brief Stops the slide show and shows the next photo.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_NextPhoto(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->StopSlideShow();
    replay->NextPhoto();
    return AptValueFactory::CreateUndefined();
}

// 0x837E2938
/**
  \brief Stops the slide show and shows the previous photo.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_PrevPhoto(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->StopSlideShow();
    replay->PrevPhoto();
    return AptValueFactory::CreateUndefined();
}

// 0x837E2980
/**
  \brief Whether the replay HUD is drawn (console variable kbDrawReplayHud).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_DrawReplayHud(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(kbDrawReplayHud);
}

// 0x837E29B8
/**
  \brief Clears the editing timeline.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TimelineReset(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    replayTimeline->Reset();
    return AptValueFactory::CreateUndefined();
}

// 0x837E2A08
/**
  \brief Adds a keyframe to the editing timeline.
  \param pThis    Unused.
  \param nParams  Two: the frame and the keyframe's Apt instance name (parameters 0 and 1).
  \return         A boolean: whether it was added.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TimelineAddKeyframe(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    int frame = GetIntParam(0);
    eastl::basic_string<char,eastl::allocator> aptName = GetStringParam(1);
    return AptValueFactory::CreateBoolean(replayTimeline->AddKeyframe(frame, aptName.c_str()));
}

// 0x837E2A98
/**
  \brief Deletes the keyframe nearest a frame.
  \param pThis    Unused.
  \param nParams  One: the frame (parameter 0).
  \return         A boolean: whether one was deleted.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TimelineDeleteNearestKeyframe(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    return AptValueFactory::CreateBoolean(replayTimeline->DeleteNearestKeyframe(GetIntParam(0)));
}

// 0x837E2AF8
/**
  \brief Sets the camera, effect and speed of the keyframe nearest a frame.
  \param pThis    Unused.
  \param nParams  Four: frame, camera, effect and speed (parameters 0 to 3).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TimelineSetNearestKeyframe(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();

    replayTimeline->SetNearestKeyframe(GetIntParam(0), GetIntParam(1), GetIntParam(2), GetIntParam(3));

    return AptValueFactory::CreateUndefined();
}

// 0x837E2B80
/**
  \brief The keyframe nearest a frame.
  \param pThis    Unused.
  \param nParams  One: the frame (parameter 0).
  \return         An array: frame, camera, effect, speed and the Apt instance name.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TimelineGetNearestKeyframe(AptValue *pThis, int nParams)
{
    AptValue *retval = NULL;
    const int numArrayItems = 5;
    AptValue **detailsArray = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[numArrayItems];
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    int frame = GetIntParam(0);
    Sk8::BE::tReplayKeyframe *keyframe = replayTimeline->GetNearestKeyframe(frame);

    detailsArray[0] = AptValueFactory::CreateInteger(keyframe->keyframe.mFrame);
    detailsArray[1] = AptValueFactory::CreateInteger(keyframe->keyframe.mCamera);
    detailsArray[2] = AptValueFactory::CreateInteger(keyframe->keyframe.mEffect);
    detailsArray[3] = AptValueFactory::CreateInteger(keyframe->keyframe.mSpeed);
    detailsArray[4] = AptValueFactory::CreateString(keyframe->AptInstanceName);

    retval = AptValueFactory::CreateArray(numArrayItems, detailsArray);
    delete[] detailsArray;

    return retval;
}

// 0x837E2CA8
/**
  \brief The keyframe after a frame.
  \param pThis    Unused.
  \param nParams  One: the frame (parameter 0).
  \return         An array: frame, camera, effect, speed and the Apt instance name; -1s and "ENDITR" past the last
                  keyframe.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TimelineGetNearestNextKeyframe(AptValue *pThis, int nParams)
{
    AptValue *retval = NULL;
    const int numArrayItems = 5;
    AptValue **detailsArray = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[numArrayItems];
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    int frame = GetIntParam(0);
    bool endItr = false;
    Sk8::BE::tReplayKeyframe *keyframe = replayTimeline->GetNextKeyframe(frame, endItr);

    if (endItr)
    {
        detailsArray[0] = AptValueFactory::CreateInteger(-1);
        detailsArray[1] = AptValueFactory::CreateInteger(-1);
        detailsArray[2] = AptValueFactory::CreateInteger(-1);
        detailsArray[3] = AptValueFactory::CreateInteger(-1);
        detailsArray[4] = AptValueFactory::CreateString("ENDITR");
    }
    else
    {
        detailsArray[0] = AptValueFactory::CreateInteger(keyframe->keyframe.mFrame);
        detailsArray[1] = AptValueFactory::CreateInteger(keyframe->keyframe.mCamera);
        detailsArray[2] = AptValueFactory::CreateInteger(keyframe->keyframe.mEffect);
        detailsArray[3] = AptValueFactory::CreateInteger(keyframe->keyframe.mSpeed);
        detailsArray[4] = AptValueFactory::CreateString(keyframe->AptInstanceName);
    }

    retval = AptValueFactory::CreateArray(numArrayItems, detailsArray);
    delete[] detailsArray;

    return retval;
}

// 0x837E2E40
/**
  \brief The frame of the keyframe after a frame.
  \param pThis    Unused.
  \param nParams  One: the frame (parameter 0).
  \return         The frame number as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TimelineGetNextKeyframeFrame(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    int frame = GetIntParam(0);
    return AptValueFactory::CreateInteger(replayTimeline->GetNextKeyframeFrame(frame));
}

// 0x837E2EA0
/**
  \brief The frame of the keyframe before a frame.
  \param pThis    Unused.
  \param nParams  One: the frame (parameter 0).
  \return         The frame number as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TimelineGetPrevKeyframeFrame(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    int frame = GetIntParam(0);
    return AptValueFactory::CreateInteger(replayTimeline->GetPrevKeyframeFrame(frame));
}

// 0x837E2F00
/**
  \brief The frame of the first keyframe.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The frame number as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_TimelineGetBeginKeyframeFrame(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    return AptValueFactory::CreateInteger(replayTimeline->GetBeginKeyframeFrame());
}

// 0x837E2F50
/**
  \brief Sends the editing timeline to the presentation (manual time controller).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_UpdateMTC(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    replayTimeline->SendTimelineToPresentation();
    return AptValueFactory::CreateUndefined();
}

// 0x837E2FA0
/**
  \brief The number of replay cameras.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetMaxCameras(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::eSk8_REPLAYMODIFIER_CAMERA_MAX);
}

// 0x837E2FD0
/**
  \brief The number of replay effects.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetMaxEffects(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kReplayMaxEffects);
}

// 0x837E3000
/**
  \brief The slowest replay speed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The speed in percent as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetMinSpeed(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kReplayMinSpeed);
}

// 0x837E3030
/**
  \brief The fastest replay speed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The speed in percent as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetMaxSpeed(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kReplayMaxSpeed);
}

// 0x837E3060
/**
  \brief The most keyframes the editing timeline holds.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetMaxKeyframes(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kReplayMaxKeyframes);
}

// 0x837E3090
/**
  \brief Lets the controller drive the replay time.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_EnableReplayController(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    replayBackEnd->SetTimeControllerInput(true);
    return AptValueFactory::CreateUndefined();
}

// 0x837E30D0
/**
  \brief Stops the controller driving the replay time.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_DisableReplayController(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    replayBackEnd->SetTimeControllerInput(false);
    return AptValueFactory::CreateUndefined();
}

// 0x837E3110
/**
  \brief Sets the camera selection mode.
  \param pThis    Unused.
  \param nParams  Three: passed on to Sk8::BE::ReplayBackEnd::SetCamSelectionMode (parameters 0 to 2; the last is a
                  Sk8::BE::eSk8_REPLAYEFFECT_TYPES).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetEffectSelection(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    replayBackEnd->SetCamSelectionMode(GetBoolParam(0), GetIntParam(1), static_cast<Sk8::BE::eSk8_REPLAYEFFECT_TYPES>(GetIntParam(2)));
    return AptValueFactory::CreateUndefined();
}

// 0x837E3188
/**
  \brief Whether a new editing timeline was loaded.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsNewTimelineLoaded(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    return AptValueFactory::CreateBoolean(replayTimeline->GetTimelineLoaded());
}

// 0x837E31C8
/**
  \brief Sets or clears the "new editing timeline loaded" flag.
  \param pThis    Unused.
  \param nParams  One: the flag (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetNewTimelineLoaded(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    replayTimeline->SetTimeLineLoaded(GetBoolParam(0));
    return AptValueFactory::CreateUndefined();
}

// 0x837E3218
/**
  \brief Opens the "exit replay?" confirmation.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_OpenExitConfirmation(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    replayBackEnd->OpenExitReplayConfirmation();

    return AptValueFactory::CreateUndefined();
}

// 0x837E3258
/**
  \brief The answer of the "exit replay?" confirmation.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean: whether to exit.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetShouldExitReplay(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    return AptValueFactory::CreateBoolean(replayBackEnd->GetCloseReplayPopupResult());
}

// 0x837E3298
/**
  \brief Sets the answer of the "exit replay?" confirmation.
  \param pThis    Unused.
  \param nParams  One: whether to exit (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetShouldExitReplay(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    replayBackEnd->SetCloseReplayPopupResult(GetBoolParam(0));
    return AptValueFactory::CreateUndefined();
}

// 0x837E32E0
/**
  \brief Stops the manual time controller (message to the presentation thread).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetMTCStop(AptValue *pThis, int nParams)
{
    cMsgReplaySetState msg(Sk8::ManualTimeController::kManualTimeControlState_Stop);
    SK8App->GetPresThreadBroadcaster().SendMsg(msg);
    return AptValueFactory::CreateUndefined();
}

// 0x837E3348
/**
  \brief The played length of a frame range (speed changes included).
  \param pThis    Unused.
  \param nParams  Two: start and end frames (parameters 0 and 1).
  \return         The length in frames as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetFootageLengthInFrames(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayEditingTimeline *replayTimeline = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY))->GetReplayTimeline();
    int totalTime = replayTimeline->GetFootageLengthInFrames(GetIntParam(0), GetIntParam(1));
    return AptValueFactory::CreateInteger(totalTime);
}

// 0x837E33B8
/**
  \brief The localized length text.
  \param pThis    Unused.
  \param nParams  One: the length (parameter 0, a number).
  \return         The text as a string.
*/
#line 831
AptValue *ReplayMenuCmdTranslator::sMethod_GetLengthString(AptValue *pThis, int nParams)
{
    char formattedName[512];


    unsigned int loc_id = 0xD4CD4D7D; // string id hash
    int number = static_cast<int>(GetFloatParam(0));

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, number);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837E3468
/**
  \brief The localized camera name text.
  \param pThis    Unused.
  \param nParams  One: the camera number (parameter 0).
  \return         The text as a string.
*/
#line 848
AptValue *ReplayMenuCmdTranslator::sMethod_GetCameraString(AptValue *pThis, int nParams)
{
    char formattedName[512];


    unsigned int loc_id = 0xAAA6E940; // string id hash
    int number = GetIntParam(0);

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, number);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837E3508
/**
  \brief The localized speed text.
  \param pThis    Unused.
  \param nParams  One: the speed (parameter 0).
  \return         The text as a string.
*/
#line 865
AptValue *ReplayMenuCmdTranslator::sMethod_GetSpeedString(AptValue *pThis, int nParams)
{
    char formattedName[512];


    unsigned int loc_id = 0xD007E4C8; // string id hash
    int number = GetIntParam(0);

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, number);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837E35A8
/**
  \brief The localized speed-in-percent text.
  \param pThis    Unused.
  \param nParams  One: the speed in percent (parameter 0).
  \return         The text as a string.
*/
#line 882
AptValue *ReplayMenuCmdTranslator::sMethod_GetSpeedPercentString(AptValue *pThis, int nParams)
{
    char formattedName[512];


    unsigned int loc_id = 0x8C466A19; // string id hash
    int number = GetIntParam(0);

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, number);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837E3648
/**
  \brief Uploads a saved photo.
  \param pThis    Unused.
  \param nParams  One: the slot index (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_UploadSavedPhoto(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    int slotIndex = GetIntParam(0);

    replay->UploadSavedPhoto(slotIndex, replay->GetIsSlotFull(slotIndex));

    return AptValueFactory::CreateUndefined();
}

// 0x837E36A8
/**
  \brief Resets the front end's dynamic pictures.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_ResetDynamicPictures(AptValue *pThis, int nParams)
{
    Sk8::FE::FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
    fePic->Reset();
    return AptValueFactory::CreateUndefined();
}

// 0x837E36E8
/**
  \brief Tells the replay controller whether the main GUI is enabled.
  \param pThis    Unused.
  \param nParams  One: enabled (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SendMainGUIStateToController(AptValue *pThis, int nParams)
{
    Sk8::BE::ReplayBackEnd *replayBackEnd = static_cast<Sk8::BE::ReplayBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_REPLAY));
    replayBackEnd->SendMainGUIEnabled(GetBoolParam(0));
    return AptValueFactory::CreateUndefined();
}

// 0x837E3730
/**
  \brief The manual time controller's state.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::ManualTimeController::eManualTimeControlState as an integer.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_GetManualTCState(AptValue *pThis, int nParams)
{
    Sk8::ManualTimeController::eManualTimeControlState currState = TheFrontEndManager::Instance().GetManualTimeControllerState();
    return AptValueFactory::CreateInteger(currState);
}

// 0x837E3768
/**
  \brief Takes the controller's time input back and shows the "upload length exceeded" popup.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_ShowMaxUploadLengthExceeded(AptValue *pThis, int nParams)
{
    cMsgReplaySetManualTCInput msg(true);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(msg);

    FrontEndManager &fe = TheFrontEndManager::Get();
    fe.OpenPopup(eSk8FEPopup_Replay_MaxUploadLengthExceeded, Sk8::BackEndState_Replay::MaxUploadLengthExceededPopupCallback, NULL);

    return AptValueFactory::CreateUndefined();
}

// 0x837E37F0
/**
  \brief Whether the replay tutorial must be shown: true the first time (the replay unlock is then set).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsForcedTutorial(AptValue *pThis, int nParams)
{
    bool forceTutorial = false;
    Sk8::BE::UnlockablesBackEnd *unlockBackEnd = static_cast<Sk8::BE::UnlockablesBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    if (!unlockBackEnd->IsUnlocked(Sk8::BE::UnlockablesBackEnd::eUNLOCK_REPLAY, 0))
    {
        forceTutorial = true;
        unlockBackEnd->Unlock(Sk8::BE::UnlockablesBackEnd::eUNLOCK_REPLAY, 0);
    }

    return AptValueFactory::CreateBoolean(forceTutorial);
}

// 0x837E3868
/**
  \brief Starts or stops the photo slide show.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_ToggleSlideShow(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->ToggleSlideShow();
    return AptValueFactory::CreateUndefined();
}

// 0x837E38A8
/**
  \brief Whether the photo slide show runs.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_IsSlideshowPlaying(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));

    return AptValueFactory::CreateBoolean(replay->GetIsSlideShowEnabled());
}

// 0x837E38E8
/**
  \brief Records the selected media save slot.
  \param pThis    Unused.
  \param nParams  One: the slot (parameter 0).
  \return         Undefined.
*/
AptValue *ReplayMenuCmdTranslator::sMethod_SetSaveMediaSlotSelected(AptValue *pThis, int nParams)
{
    int slot = GetIntParam(0);
    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->SetSaveMediaSlotSelected(slot);

    return AptValueFactory::CreateUndefined();
}

// 0x837E3938
/**
  \brief The number of photos of the photo mode being viewed (saved or online).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 976
AptValue *ReplayMenuCmdTranslator::sMethod_GetNumPhotosInMode(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));

    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));

    Sk8::BackEndState_Replay::eReplayType replayBarType = replay->GetReplayBar();

    int filecount = 0;

    switch (replayBarType)
    {
        case Sk8::BackEndState_Replay::eReplayType_MYMEDIA_MYSAVEDPHOTO:
        {
            filecount = profileBackEnd->GetBrowserFileCount(Sk8::BE::ProfileBackEnd::eBrowserMode_Photos);

            break;
        }
        case Sk8::BackEndState_Replay::eReplayType_SAVED_ONLINE_PHOTO:
            filecount = profileBackEnd->GetBrowserFileCount(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos);

            break;
        default:
        {
            XCORE_ASSERT(xFAIL);
            break;
        }
    }

    return AptValueFactory::CreateInteger(filecount);
}

} // namespace FE
} // namespace Sk8
