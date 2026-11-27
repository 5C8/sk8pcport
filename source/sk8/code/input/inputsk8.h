// (c) Electronic Arts. All Rights Reserved.

/// \file
/// InputSK8, the game's input (a pad with the game's input map), and the IDs of the input map's states.

#ifndef INPUT_INPUTSK8_H
#define INPUT_INPUTSK8_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/input/input.h"

namespace Sk8 {

class SyncLog;

} // namespace Sk8

class cInputPad;

namespace Sk8 {
namespace Input {

/// The states of the game's input map in ID order (inputman.cpp compiles each one into the map under
/// its name); X(name) is expanded once per state.
#define SK8_INPUT_STATES(X) \
    X(MenuKey) \
    X(MenuLeft) \
    X(MenuRight) \
    X(MenuUp) \
    X(MenuDown) \
    X(MenuLeftShift) \
    X(MenuRightShift) \
    X(MenuLeftShiftPressed) \
    X(MenuRightShiftPressed) \
    X(MenuLeftPressed) \
    X(MenuRightPressed) \
    X(MenuUpPressed) \
    X(MenuDownPressed) \
    X(MenuSelectPressed) \
    X(MenuDisplay) \
    X(LeftAnalogStickLR) \
    X(LeftAnalogStickUD) \
    X(RightAnalogStickLR) \
    X(RightAnalogStickUD) \
    X(TopFaceButtonHeld) \
    X(RightFaceButtonHeld) \
    X(BottomFaceButtonHeld) \
    X(LeftFaceButtonHeld) \
    X(TopFaceButtonPressed) \
    X(RightFaceButtonPressed) \
    X(BottomFaceButtonPressed) \
    X(LeftFaceButtonPressed) \
    X(LeftAnalogShoulder) \
    X(RightAnalogShoulder) \
    X(TopLeftShoulderHeld) \
    X(TopRightShoulderHeld) \
    X(DPadLPressed) \
    X(DPadRPressed) \
    X(DPadUPressed) \
    X(DPadDPressed) \
    X(DPadLR) \
    X(DPadUD) \
    X(LeftAnalogStickButtonPressed) \
    X(RightAnalogStickButtonPressed) \
    X(LeftAnalogStickButtonHeld) \
    X(RightAnalogStickButtonHeld) \
    X(IsControllerActive) \
    X(ShotEditorActionButtonPressed) \
    X(ShotEditorActionButton) \
    X(ShotEditorShoulder) \
    X(ShotEditorTranslateX) \
    X(ShotEditorTranslateY) \
    X(ShotEditorTranslateZ) \
    X(ShotEditorYaw) \
    X(ShotEditorPitch) \
    X(ShotEditorFOV) \
    X(ShotEditorRoll) \
    X(SessionMarkerSet) \
    X(SessionMarkerUse) \
    X(ManualCamCommit) \
    X(ManualCamZoom) \
    X(ManualCamSpeed) \
    X(ManualCamTelport) \
    X(ManualCamPosInfo) \
    X(DebugPrev) \
    X(DebugNext) \
    X(DebugPause) \
    X(DebugReplaceSkateboard) \
    X(DebugResetWorld) \
    X(DebugScreenShot) \
    X(ProfileStepIn) \
    X(ProfileStepOut) \
    X(ProfileNextChild) \
    X(ProfilePrevChild) \
    X(ProfileToggle) \
    X(ProfileRenderToggle) \
    X(SpectatorNext) \
    X(SpectatorPrev) \
    X(SpectatorFree) \
    X(GP_LStickX) \
    X(GP_LStickY) \
    X(GP_LStickIn) \
    X(GP_RStickX) \
    X(GP_RStickY) \
    X(GP_RStickIn) \
    X(GP_LTrigger) \
    X(GP_RTrigger) \
    X(GP_LBumper) \
    X(GP_RBumper) \
    X(GP_UDPad) \
    X(GP_DDPad) \
    X(GP_LDPad) \
    X(GP_RDPad) \
    X(GP_XFace) \
    X(GP_YFace) \
    X(GP_AFace) \
    X(GP_BFace) \
    X(GP_LStickRawX) \
    X(GP_LStickRawY) \
    X(GP_SensorZ) \
    X(GP_SensorX) \
    X(ICEEditorOn) \
    X(IceActionSouth) \
    X(IceActionSouthPress) \
    X(IceActionNorth) \
    X(IceActionNorthPress) \
    X(IceActionEast) \
    X(IceActionEastPress) \
    X(IceActionWest) \
    X(IceActionWestPress) \
    X(IceActionDown) \
    X(IceActionDownPress) \
    X(IceActionUp) \
    X(IceActionUpPress) \
    X(IceActionLeft) \
    X(IceActionLeftPress) \
    X(IceActionRight) \
    X(IceActionRightPress) \
    X(IceActionL1) \
    X(IceActionL1Press) \
    X(IceActionL2) \
    X(IceActionL2Press) \
    X(IceActionL3) \
    X(IceActionL3Press) \
    X(IceActionR1) \
    X(IceActionR1Press) \
    X(IceActionR2) \
    X(IceActionR2Press) \
    X(IceActionR3) \
    X(IceActionR3Release) \
    X(IceActionLeftStickLeft) \
    X(IceActionLeftStickRight) \
    X(IceActionLeftStickUp) \
    X(IceActionLeftStickDown) \
    X(IceActionRightStickLeft) \
    X(IceActionRightStickRight) \
    X(IceActionRightStickUp) \
    X(IceActionRightStickDown) \
    X(AptStart) \
    X(AptSelect) \
    X(AptNext) \
    X(AptPrevious) \
    X(AptOption) \
    X(AptMisc) \
    X(AptRShift1) \
    X(AptRShift2) \
    X(AptRShift3) \
    X(AptLShift1) \
    X(AptLShift2) \
    X(AptLShift3) \
    X(AptUp) \
    X(AptDown) \
    X(AptLeft) \
    X(AptRight) \
    X(AptDUp) \
    X(AptDDown) \
    X(AptDLeft) \
    X(AptDRight) \
    X(AptRStickUp) \
    X(AptRStickDown) \
    X(AptRStickLeft) \
    X(AptRStickRight) \
    X(AptLStickUp) \
    X(AptLStickDown) \
    X(AptLStickLeft) \
    X(AptLStickRight) \
    X(AptUpReleased) \
    X(AptDownReleased) \
    X(AptLeftReleased) \
    X(AptRightReleased) \
    X(AptDUpReleased) \
    X(AptDDownReleased) \
    X(AptDLeftReleased) \
    X(AptDRightReleased) \
    X(AptLStickUReleased) \
    X(AptLStickDReleased) \
    X(AptLStickLReleased) \
    X(AptLStickRReleased) \
    X(AptRStickUReleased) \
    X(AptRStickDReleased) \
    X(AptRStickLReleased) \
    X(AptRStickRReleased) \
    X(AptStartReleased) \
    X(AptSelectReleased) \
    X(AptNextReleased) \
    X(AptPreviousReleased) \
    X(AptOptionReleased) \
    X(AptMiscReleased) \
    X(AptRShift1Released) \
    X(AptRShift2Released) \
    X(AptRShift3Released) \
    X(AptLShift1Released) \
    X(AptLShift2Released) \
    X(AptLShift3Released) \
    X(AptRStickX) \
    X(AptRStickY) \
    X(AptZoomL) \
    X(AptZoomR) \
    X(ManualReplayForwardFrame) \
    X(ManualReplayReverseFrame) \
    X(ManualReplayForwardSingleFrame) \
    X(ManualReplayReverseSingleFrame) \
    X(ManualReplayPlay) \
    X(ManualReplayStop) \
    X(ManualReplayNextCam) \
    X(ManualReplayPrevCam) \
    X(TriggerVolumeIncrementGroup) \
    X(TriggerVolumeDecrementGroup) \
    X(ManualRStickX) \
    X(ManualLStickX) \
    X(ManualRStickY) \
    X(ManualLStickY)

/// The IDs of the input map's states (0 to 206 in SK8_INPUT_STATES order).
enum eInputStates
{
#define SK8_INPUT_STATE_ID(name) kIS_##name,
    SK8_INPUT_STATES(SK8_INPUT_STATE_ID)
#undef SK8_INPUT_STATE_ID
    kIS_Num
};

/// The game's input: a pad evaluated through the game's input map (cInput), four global arguments
/// passed to every evaluation, and for each input state X the accessors getXValue (the state's value)
/// and getXState (whether it is on).
class InputSK8 : public cInput
{
public:
    enum
    {
        kNumGlobalArgs = 4,
    };

private:
    float mGlobalArgs[4];

public:
    // 0x82A7F558
    InputSK8(cInputPad *pad, cInputMap *map)
        : cInput(pad, map)
    {
        for (unsigned int i = 0; i < kNumGlobalArgs; ++i)
        {
            mGlobalArgs[i] = 0.0f;
        }
    }

    // 0x82A7BC08
    virtual ~InputSK8()
    {
    }

    void SetGlobalArg(unsigned int, float);

    // 0x82A7F590
    virtual void GetSyncLog(Sk8::SyncLog &log)
    {
    }

    // The value of each state with the global arguments, and two overloads with explicit arguments.
    // 0x830A0530 getMenuKeyValue, 0x830A0560 getMenuLeftValue, 0x830A0590 getMenuRightValue,
    // 0x830A05C0 getMenuUpValue, 0x830A05F0 getMenuDownValue, 0x830A0620 getMenuLeftShiftValue,
    // 0x830A0650 getMenuRightShiftValue, 0x82966238 getLeftAnalogStickLRValue,
    // 0x82D8C550 getLeftAnalogStickUDValue, 0x82D8C580 getRightAnalogStickLRValue,
    // 0x82D8C5B0 getRightAnalogStickUDValue, 0x82BE9D30 getRightFaceButtonPressedValue,
    // 0x827F4470 getLeftAnalogShoulderValue, 0x827F44A0 getRightAnalogShoulderValue,
    // 0x827F44D0 getTopLeftShoulderHeldValue, 0x827F4500 getTopRightShoulderHeldValue,
    // 0x82E48010 getDPadUDValue, 0x82BE9D60 getRightAnalogStickButtonPressedValue,
    // 0x82966268 getShotEditorShoulderValue, 0x82966298 getShotEditorTranslateXValue,
    // 0x829662C8 getShotEditorTranslateYValue, 0x829662F8 getShotEditorTranslateZValue,
    // 0x82966328 getShotEditorYawValue, 0x82966358 getShotEditorPitchValue, 0x82966388 getShotEditorFOVValue,
    // 0x829663B8 getShotEditorRollValue, 0x82E48040 getManualCamZoomValue, 0x82E48070 getManualCamSpeedValue,
    // 0x82BE9D90 getProfileStepInValue, 0x82BE9DC0 getProfileStepOutValue,
    // 0x82BE9DF0 getProfileNextChildValue, 0x82BE9E20 getProfilePrevChildValue, 0x82A3AFB8 getGP_LStickXValue,
    // 0x82A3AFE8 getGP_LStickYValue, 0x82A3B018 getGP_RStickXValue, 0x82A3B048 getGP_RStickYValue,
    // 0x82A3B078 getGP_LTriggerValue, 0x82A3B0A8 getGP_RTriggerValue, 0x82F54640 getICEEditorOnValue,
    // 0x82A69220 getIceActionSouthValue, 0x82A69250 getIceActionSouthPressValue,
    // 0x82A69280 getIceActionNorthValue, 0x82A692B0 getIceActionNorthPressValue,
    // 0x82A692E0 getIceActionEastValue, 0x82A69310 getIceActionEastPressValue,
    // 0x82A69340 getIceActionWestValue, 0x82A69370 getIceActionWestPressValue,
    // 0x82A693A0 getIceActionDownValue, 0x82A693D0 getIceActionDownPressValue, 0x82A69400 getIceActionUpValue,
    // 0x82A69430 getIceActionUpPressValue, 0x82A69460 getIceActionLeftValue,
    // 0x82A69490 getIceActionLeftPressValue, 0x82A694C0 getIceActionRightValue,
    // 0x82A694F0 getIceActionRightPressValue, 0x82A69520 getIceActionL1Value,
    // 0x82A69550 getIceActionL1PressValue, 0x82A69580 getIceActionL2Value,
    // 0x82A695B0 getIceActionL2PressValue, 0x82A695E0 getIceActionL3Value,
    // 0x82A69610 getIceActionL3PressValue, 0x82A69640 getIceActionR1Value,
    // 0x82A69670 getIceActionR1PressValue, 0x82A696A0 getIceActionR2Value,
    // 0x82A696D0 getIceActionR2PressValue, 0x82A69700 getIceActionR3Value,
    // 0x82A69730 getIceActionR3ReleaseValue, 0x82A69760 getIceActionLeftStickLeftValue,
    // 0x82A69790 getIceActionLeftStickRightValue, 0x82A697C0 getIceActionLeftStickUpValue,
    // 0x82A697F0 getIceActionLeftStickDownValue, 0x82A69820 getIceActionRightStickLeftValue,
    // 0x82A69850 getIceActionRightStickRightValue, 0x82A69880 getIceActionRightStickUpValue,
    // 0x82A698B0 getIceActionRightStickDownValue, 0x83830318 getAptRStickXValue,
    // 0x83830368 getAptRStickYValue, 0x82CAD370 getManualReplayForwardFrameValue,
    // 0x82CAD3A0 getManualReplayReverseFrameValue, 0x82CAD3D0 getManualRStickXValue,
    // 0x82CAD400 getManualLStickXValue, 0x82CAD430 getManualRStickYValue, 0x82CAD460 getManualLStickYValue
#define SK8_INPUTSK8_VALUE_ACCESSORS(name) \
    float get##name##Value() \
    { \
        return GetValue(kIS_##name, mGlobalArgs[0], mGlobalArgs[1], mGlobalArgs[2], mGlobalArgs[3]); \
    } \
    float get##name##Value(float, float, float, float); \
    float get##name##Value(eButtonModifiers, float, float, float, float);
    SK8_INPUT_STATES(SK8_INPUTSK8_VALUE_ACCESSORS)
#undef SK8_INPUTSK8_VALUE_ACCESSORS

    // Whether each state is on with the global arguments, and two overloads with explicit arguments.
    // 0x82BE9E50 getMenuDisplayState, 0x82D8C5E0 getTopFaceButtonPressedState,
    // 0x82D8C610 getTopLeftShoulderHeldState, 0x82D8C640 getDPadLPressedState,
    // 0x82D8C670 getDPadRPressedState, 0x82D8C6A0 getLeftAnalogStickButtonHeldState,
    // 0x82D8C6D0 getRightAnalogStickButtonHeldState, 0x829663E8 getShotEditorActionButtonState,
    // 0x83098450 getSessionMarkerSetState, 0x83098480 getSessionMarkerUseState,
    // 0x82E480A0 getManualCamTelportState, 0x82A7BC50 getDebugPrevState, 0x82A7BC80 getDebugNextState,
    // 0x82A7BCB0 getDebugPauseState, 0x82A7BCE0 getDebugReplaceSkateboardState,
    // 0x82A7BD10 getDebugResetWorldState, 0x82BE9E80 getProfileToggleState,
    // 0x82BE9EB0 getProfileRenderToggleState, 0x830984B0 getSpectatorNextState,
    // 0x830984E0 getSpectatorPrevState, 0x82A3B0D8 getGP_LStickInState, 0x82A3B108 getGP_RStickInState,
    // 0x82A3B138 getGP_LBumperState, 0x82A3B168 getGP_RBumperState, 0x82A3B198 getGP_UDPadState,
    // 0x82A3B1C8 getGP_DDPadState, 0x82A3B1F8 getGP_LDPadState, 0x82A3B228 getGP_RDPadState,
    // 0x82A3B258 getGP_XFaceState, 0x82A3B288 getGP_YFaceState, 0x82A3B2B8 getGP_AFaceState,
    // 0x82A3B2E8 getGP_BFaceState, 0x829B29D0 getAptDUpState, 0x82E480D0 getManualReplayNextCamState,
    // 0x82E48100 getManualReplayPrevCamState
#define SK8_INPUTSK8_STATE_ACCESSORS(name) \
    bool get##name##State() \
    { \
        return GetState(kIS_##name, mGlobalArgs[0], mGlobalArgs[1], mGlobalArgs[2], mGlobalArgs[3]); \
    } \
    bool get##name##State(float, float, float, float); \
    bool get##name##State(eButtonModifiers, float, float, float, float);
    SK8_INPUT_STATES(SK8_INPUTSK8_STATE_ACCESSORS)
#undef SK8_INPUTSK8_STATE_ACCESSORS
};

/// The outcome of a tap test on an input: whether a tap was detected or the test timed out, and its score.
struct TapResult
{
    bool mTapDetected;
    bool mTimedOut;
    float mScore;
};

/// The input groups: simulation and presentation.
enum eINPUT_GROUP
{
    kINPUT_SIM = 0,
    kINPUT_PRES = 1,
    kINPUT_GROUP_NUM = 2,
};

/// Debug input events.
enum eInputEvent
{
    kInputEvent_DebugPrev = 0,
    kInputEvent_DebugNext = 1,
    kInputEvent_DebugPause = 2,
    kInputEvent_DebugReplaceSkateboard = 3,
    kInputEvent_DebugResetWorld = 4,
    kInputEvent_Num = 5,
};

} // namespace Input
} // namespace Sk8

#endif // INPUT_INPUTSK8_H
