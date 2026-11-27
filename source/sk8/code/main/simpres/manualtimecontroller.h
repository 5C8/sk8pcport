// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ManualTimeController: time controller of the replay that the player steers by hand.

#ifndef MAIN_SIMPRES_MANUALTIMECONTROLLER_H
#define MAIN_SIMPRES_MANUALTIMECONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_replay_defines.h"
#include "eventsys/runtime/hermes.h"
#include "generated/attribsys/classes/presentationmanager.h"
#include "presentation/interfaces/itimecontroller.h"

class cMsgFETimeline;
class cMsgReplayInMainGUIMode;
class cMsgReplaySetCurrentFrame;
class cMsgReplaySetManualTCInput;
class cMsgReplaySetReplaySelection;
class cMsgReplaySetStartEndFrame;
class cMsgReplaySetState;
class cMsgReplayUseReplayCameras;
class cMsgStreamerStalledPresToPres;

namespace Sk8 {

class IDataSysClient;
namespace Input {

class InputSK8;

} // namespace Input

/// Time controller of the replay, steered by the player (8 bytes: the vtable and a pointer to its Implementation,
/// which holds the 468 bytes of state): the pad rewinds, fast-forwards, steps by frame, jumps to the start and end
/// markers and plays or stops (eManualTimeControlState); the controller tracks the current, start and end frame
/// and the camera, effect and speed of the selected keyframe, and listens to the replay Hermes messages.
/// IsInReplay is always true.
class ManualTimeController : public ITimeController
{
public:
    /// What the player is doing to the replay position: rewind, fast-forward, frame step, jump to a marker, play, stop.
    enum eManualTimeControlState
    {
        kManualTimeControlState_None = 0,
        kManualTimeControlState_Rewind = 1,
        kManualTimeControlState_Forward = 2,
        kManualTimeControlState_FrameRewind = 3,
        kManualTimeControlState_FrameForward = 4,
        kManualTimeControlState_StartMarkerForward = 5,
        kManualTimeControlState_StartMarkerRewind = 6,
        kManualTimeControlState_EndMarkerForward = 7,
        kManualTimeControlState_EndMarkerRewind = 8,
        kManualTimeControlState_Play = 9,
        kManualTimeControlState_Stop = 10,
    };

    /// State and logic of the controller (468 bytes): replay frame range and position, play state, pad input state,
    /// keyframe selection, and the handles of the Hermes messages it receives.
    class Implementation
    {
        Attrib::Gen::presentationmanager mAttribs;
        const IDataSysClient &mDataSys;
        unsigned int mCurrentReplayFrame;
        unsigned int mStartFrame;
        unsigned int mEndFrame;
        unsigned int mLastPossibleFrame;
        unsigned int mFirstPossibleFrame;
        float mCurrentReplayFrameDelta;
        float mPlayBackTime;
        bool mStateIsPlay;
        bool mInputEnabled;
        bool mReplayStateMainGUI;
        float mCurrentUpdateDTBeforeChangeFrames;
        float mUnaccountedDT;
        bool mSkipForward;
        ManualTimeController::eManualTimeControlState mState;
        ManualTimeController::eManualTimeControlState mLastStickState;
        bool mStreamerIsStalled;
        BE::tBasicKeyframes mPresentationTimelineInfo;
        BE::tBasicReplayKeyframe mNextKeyframe;
        Hermes::SmartHandle mReceiveFETimelineMsg;
        Hermes::SmartHandle mReceiveReplaySetManualTCInputMsg;
        Hermes::SmartHandle mReceiveReplayInMainGUIModeMsg;
        Hermes::SmartHandle mReceiveReplaySetCameraSelectionModeMsg;
        Hermes::SmartHandle mReceiveSetCurrentFrameMsg;
        Hermes::SmartHandle mReceiveSetStartEndFrameMsg;
        Hermes::SmartHandle mReceiveSetStateMsg;
        Hermes::SmartHandle mReceiveSetUseReplayMsg;
        Hermes::SmartHandle mReceiveStreamerStalledMsg;
        int mSelectionCamera;
        int mSelectionEffect;
        bool mCameraSelectionModeEnabled;
        bool mEffectSelectionModeEnabled;
        int mLastSpeed;
        bool mUseReplayCameras;
        static unsigned int mRibbonSetRefCount;

    public:
        Implementation(const IDataSysClient &datasys, unsigned int startframe);

        ~Implementation();

        ITimeController::TimeInfo GetTickCount() const;

        bool ReadInput(float dT, Input::InputSK8 *input);

        void ReadInput(float dT, Input::InputSK8 *input1, Input::InputSK8 *input2);

        bool ReadStickInput(float dT, Input::InputSK8 *input);

        float GetRatioPosition(unsigned int frame) const;

        void Update(float dT);

        ManualTimeController::eManualTimeControlState GetState();

        void SetState(ManualTimeController::eManualTimeControlState state);

        void SetCurrentFrame(unsigned int frame);

        void SetStartFrame(unsigned int frame);

        void SetNearestKeyframe(int frame);

        void AddManualTimeControllerTimelineListener();

        void ReceiveFETimelineMsg(const cMsgFETimeline &msg);

        void ReceiveReplaySetManualTCInputMsg(const cMsgReplaySetManualTCInput &msg);

        void ReceiveReplayInMainGUIModeMsg(const cMsgReplayInMainGUIMode &msg);

        void ReceiveReplaySetCameraSelectionModeMsg(const cMsgReplaySetReplaySelection &msg);

        void SetEndFrame(unsigned int frame);

        void SetUseReplayCameras(bool useReplayCameras);

        void ReceiveSetCurrentFrameMsg(const cMsgReplaySetCurrentFrame &msg);

        void ReceiveSetStartEndFrameMsg(const cMsgReplaySetStartEndFrame &msg);

        void ReceiveStreamerStalledMsg(const cMsgStreamerStalledPresToPres &msg);

        void ReceiveSetStateMsg(const cMsgReplaySetState &msg);

        void ReceiveSetUseReplayCamerasMsg(const cMsgReplayUseReplayCameras &msg);
    };

private:
    ManualTimeController::Implementation *mImpl;

public:
    ManualTimeController(const IDataSysClient &datasys, unsigned int startframe);

    ManualTimeController(const IDataSysClient &datasys);

    virtual ~ManualTimeController();

    virtual void ReadInput(float dT, Input::InputSK8 *input1, Input::InputSK8 *input2);

    virtual ITimeController::TimeInfo GetTickCount() const;

    virtual void Update(float dT);

    virtual bool IsInReplay() const;

protected:
    void SetState(ManualTimeController::eManualTimeControlState state);

    ManualTimeController::eManualTimeControlState GetState();

    void SetUseReplayCameras(bool useReplayCameras);
};

} // namespace Sk8

#endif // MAIN_SIMPRES_MANUALTIMECONTROLLER_H
