// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::ReplayMenuCmdTranslator: Apt command translator of the replay editor and photo/video menus.

#ifndef FE_OVERLAYCMDTRANS_REPLAYMENUCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_REPLAYMENUCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

static cVarBoolRef kbDrawReplayHud("FE", "kbDrawReplayHud", "Draw Replay Hud", true, NULL);

/// Native functions of the "FEReplayMenu" object: playback state, frames, markers, cameras, effects, slots.
class ReplayMenuCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_ReturnToGame;
    static AptNativeFunction *psMethod_GetStartFrame;
    static AptNativeFunction *psMethod_GetCurrentFrame;
    static AptNativeFunction *psMethod_GetEndFrame;
    static AptNativeFunction *psMethod_GetMarkerStartFrame;
    static AptNativeFunction *psMethod_GetMarkerEndFrame;
    static AptNativeFunction *psMethod_InitManualTime;
    static AptNativeFunction *psMethod_IsReplayStatePlay;
    static AptNativeFunction *psMethod_IsReplayStatePause;
    static AptNativeFunction *psMethod_IsReplayStateFrameForward;
    static AptNativeFunction *psMethod_IsReplayStateFrameRewind;
    static AptNativeFunction *psMethod_IsReplayStateForward;
    static AptNativeFunction *psMethod_IsReplayStateRewind;
    static AptNativeFunction *psMethod_GetReplayBarType;
    static AptNativeFunction *psMethod_SetReplayOff;
    static AptNativeFunction *psMethod_SetReplayOn;
    static AptNativeFunction *psMethod_SetExtrasOpen;
    static AptNativeFunction *psMethod_SetRatingBarState;
    static AptNativeFunction *psMethod_SetStartEndFrames;
    static AptNativeFunction *psMethod_GotoSaveMenu;
    static AptNativeFunction *psMethod_RenderToWeb;
    static AptNativeFunction *psMethod_TakePhoto;
    static AptNativeFunction *psMethod_ProfileSubmit;
    static AptNativeFunction *psMethod_DeleteReplay;
    static AptNativeFunction *psMethod_DownloadReplay;
    static AptNativeFunction *psMethod_MovePlayheadToFrame;
    static AptNativeFunction *psMethod_MovePlayheadToMarker;
    static AptNativeFunction *psMethod_GetLocalizedTimeString;
    static AptNativeFunction *psMethod_IsGameDebug;
    static AptNativeFunction *psMethod_IsHackForBill;
    static AptNativeFunction *psMethod_DebugSaveAnim;
    static AptNativeFunction *psMethod_GetLastExtrasOption;
    static AptNativeFunction *psMethod_SetExtrasOption;
    static AptNativeFunction *psMethod_GetIsSlotFull;
    static AptNativeFunction *psMethod_SetupRenderToWeb;
    static AptNativeFunction *psMethod_OpenRTWConfimationPopup;
    static AptNativeFunction *psMethod_GetRTWConfimationResult;
    static AptNativeFunction *psMethod_ResetRTWConfirmation;
    static AptNativeFunction *psMethod_LocalizeEmptySlotText;
    static AptNativeFunction *psMethod_LocalizeFullSlotText;
    static AptNativeFunction *psMethod_GoToSidekickMyMedia;
    static AptNativeFunction *psMethod_OpenRatingMenu;
    static AptNativeFunction *psMethod_PopRatingBar;
    static AptNativeFunction *psMethod_SetIsAtRightMarker;
    static AptNativeFunction *psMethod_SetIsAtLeftMarker;
    static AptNativeFunction *psMethod_NextPhoto;
    static AptNativeFunction *psMethod_PrevPhoto;
    static AptNativeFunction *psMethod_DrawReplayHud;
    static AptNativeFunction *psMethod_TimelineReset;
    static AptNativeFunction *psMethod_TimelineAddKeyframe;
    static AptNativeFunction *psMethod_TimelineDeleteNearestKeyframe;
    static AptNativeFunction *psMethod_TimelineSetNearestKeyframe;
    static AptNativeFunction *psMethod_TimelineGetNearestKeyframe;
    static AptNativeFunction *psMethod_TimelineGetNearestNextKeyframe;
    static AptNativeFunction *psMethod_TimelineGetNextKeyframeFrame;
    static AptNativeFunction *psMethod_TimelineGetPrevKeyframeFrame;
    static AptNativeFunction *psMethod_TimelineGetBeginKeyframeFrame;
    static AptNativeFunction *psMethod_UpdateMTC;
    static AptNativeFunction *psMethod_GetMaxCameras;
    static AptNativeFunction *psMethod_GetMaxEffects;
    static AptNativeFunction *psMethod_GetMinSpeed;
    static AptNativeFunction *psMethod_GetMaxSpeed;
    static AptNativeFunction *psMethod_GetMaxKeyframes;
    static AptNativeFunction *psMethod_EnableReplayController;
    static AptNativeFunction *psMethod_DisableReplayController;
    static AptNativeFunction *psMethod_SetEffectSelection;
    static AptNativeFunction *psMethod_IsNewTimelineLoaded;
    static AptNativeFunction *psMethod_SetNewTimelineLoaded;
    static AptNativeFunction *psMethod_OpenExitConfirmation;
    static AptNativeFunction *psMethod_GetShouldExitReplay;
    static AptNativeFunction *psMethod_SetShouldExitReplay;
    static AptNativeFunction *psMethod_SetMTCStop;
    static AptNativeFunction *psMethod_GetFootageLengthInFrames;
    static AptNativeFunction *psMethod_GetLengthString;
    static AptNativeFunction *psMethod_GetCameraString;
    static AptNativeFunction *psMethod_GetSpeedString;
    static AptNativeFunction *psMethod_GetSpeedPercentString;
    static AptNativeFunction *psMethod_UploadSavedPhoto;
    static AptNativeFunction *psMethod_ResetDynamicPictures;
    static AptNativeFunction *psMethod_SendMainGUIStateToController;
    static AptNativeFunction *psMethod_GetManualTCState;
    static AptNativeFunction *psMethod_ShowMaxUploadLengthExceeded;
    static AptNativeFunction *psMethod_IsForcedTutorial;
    static AptNativeFunction *psMethod_ToggleSlideShow;
    static AptNativeFunction *psMethod_IsSlideshowPlaying;
    static AptNativeFunction *psMethod_SetSaveMediaSlotSelected;
    static AptNativeFunction *psMethod_GetNumPhotosInMode;

    ReplayMenuCmdTranslator()
    : AptBaseCmdTranslator("FEReplayMenu")
    {
    }

    virtual ~ReplayMenuCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_ReturnToGame(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStartFrame(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentFrame(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetEndFrame(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMarkerStartFrame(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMarkerEndFrame(AptValue *pThis, int nParams);

    static AptValue *sMethod_InitManualTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsReplayStatePlay(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsReplayStatePause(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsReplayStateFrameForward(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsReplayStateFrameRewind(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsReplayStateForward(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsReplayStateRewind(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetReplayBarType(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetReplayOff(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetReplayOn(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetExtrasOpen(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetRatingBarState(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetStartEndFrames(AptValue *pThis, int nParams);

    static AptValue *sMethod_GotoSaveMenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_RenderToWeb(AptValue *pThis, int nParams);

    static AptValue *sMethod_TakePhoto(AptValue *pThis, int nParams);

    static AptValue *sMethod_ProfileSubmit(AptValue *pThis, int nParams);

    static AptValue *sMethod_DeleteReplay(AptValue *pThis, int nParams);

    static AptValue *sMethod_DownloadReplay(AptValue *pThis, int nParams);

    static AptValue *sMethod_MovePlayheadToFrame(AptValue *pThis, int nParams);

    static AptValue *sMethod_MovePlayheadToMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalizedTimeString(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsGameDebug(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsHackForBill(AptValue *pThis, int nParams);

    static AptValue *sMethod_DebugSaveAnim(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLastExtrasOption(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetExtrasOption(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsSlotFull(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetupRenderToWeb(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenRTWConfimationPopup(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRTWConfimationResult(AptValue *pThis, int nParams);

    static AptValue *sMethod_ResetRTWConfirmation(AptValue *pThis, int nParams);

    static AptValue *sMethod_LocalizeEmptySlotText(AptValue *pThis, int nParams);

    static AptValue *sMethod_LocalizeFullSlotText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GoToSidekickMyMedia(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenRatingMenu(AptValue *pThis, int nParams);

    static AptValue *sMethod_PopRatingBar(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetIsAtRightMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetIsAtLeftMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_NextPhoto(AptValue *pThis, int nParams);

    static AptValue *sMethod_PrevPhoto(AptValue *pThis, int nParams);

    static AptValue *sMethod_DrawReplayHud(AptValue *pThis, int nParams);

    static AptValue *sMethod_TimelineReset(AptValue *pThis, int nParams);

    static AptValue *sMethod_TimelineAddKeyframe(AptValue *pThis, int nParams);

    static AptValue *sMethod_TimelineDeleteNearestKeyframe(AptValue *pThis, int nParams);

    static AptValue *sMethod_TimelineSetNearestKeyframe(AptValue *pThis, int nParams);

    static AptValue *sMethod_TimelineGetNearestKeyframe(AptValue *pThis, int nParams);

    static AptValue *sMethod_TimelineGetNearestNextKeyframe(AptValue *pThis, int nParams);

    static AptValue *sMethod_TimelineGetNextKeyframeFrame(AptValue *pThis, int nParams);

    static AptValue *sMethod_TimelineGetPrevKeyframeFrame(AptValue *pThis, int nParams);

    static AptValue *sMethod_TimelineGetBeginKeyframeFrame(AptValue *pThis, int nParams);

    static AptValue *sMethod_UpdateMTC(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMaxCameras(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMaxEffects(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMinSpeed(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMaxSpeed(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMaxKeyframes(AptValue *pThis, int nParams);

    static AptValue *sMethod_EnableReplayController(AptValue *pThis, int nParams);

    static AptValue *sMethod_DisableReplayController(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetEffectSelection(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsNewTimelineLoaded(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetNewTimelineLoaded(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenExitConfirmation(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetShouldExitReplay(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetShouldExitReplay(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetMTCStop(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFootageLengthInFrames(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLengthString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCameraString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSpeedString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSpeedPercentString(AptValue *pThis, int nParams);

    static AptValue *sMethod_UploadSavedPhoto(AptValue *pThis, int nParams);

    static AptValue *sMethod_ResetDynamicPictures(AptValue *pThis, int nParams);

    static AptValue *sMethod_SendMainGUIStateToController(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetManualTCState(AptValue *pThis, int nParams);

    static AptValue *sMethod_ShowMaxUploadLengthExceeded(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsForcedTutorial(AptValue *pThis, int nParams);

    static AptValue *sMethod_ToggleSlideShow(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsSlideshowPlaying(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetSaveMediaSlotSelected(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumPhotosInMode(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_REPLAYMENUCMDTRANSLATOR_H
