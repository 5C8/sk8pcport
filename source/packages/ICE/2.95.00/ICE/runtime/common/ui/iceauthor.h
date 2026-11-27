// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE camera editor model: the take being edited, the editor state, and the edit operations
/// (keys, intervals, element values, take length, spaces) the editor controller calls.

#ifndef ICE_RUNTIME_COMMON_UI_ICEAUTHOR_H
#define ICE_RUNTIME_COMMON_UI_ICEAUTHOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icechannelmanager.h"
#include "ICE/runtime/common/icedata.h"

namespace ICE {

struct Matrix4;
struct Vector3;
struct Vector4;

} // namespace ICE

/// States of the ICE editor (ICEAuthor::mState): browsing, confirmation prompts, animation
/// playback, screenshot and scrubbing, assembly marking/editing, and the selection and editing of
/// an interval's start or end key; the copy and channel selection modes return to the state they
/// were entered from (mPreviousState).
enum eICEAuthorState
{
    eICE_STATE_OFF = 0,
    eICE_STATE_BROWSER = 1,
    eICE_STATE_EXIT_CONFIRM = 2,
    eICE_STATE_DELETE_CONFIRM = 3,
    eICE_STATE_LENGTH_CONFIRM = 4,
    eICE_STATE_LOADING_ANIMATION = 5,
    eICE_STATE_PLAYING_ANIMATION = 6,
    eICE_STATE_SCREENSHOT = 7,
    eICE_STATE_SCRUBBER = 8,
    eICE_STATE_ASSEMBLY_MARK = 9,
    eICE_STATE_ASSEMBLY_EDIT = 10,
    eICE_STATE_ASSEMBLY_EDIT_PLAYING = 11,
    eICE_STATE_INTERVAL_SETTINGS = 12,
    eICE_STATE_SELECTED_START_KEY = 13,
    eICE_STATE_SELECTED_END_KEY = 14,
    eICE_STATE_EDIT_START_KEY = 15,
    eICE_STATE_EDIT_END_KEY = 16,
    eICE_STATE_SELECT_COPY_MODE = 17,
    eICE_STATE_SELECT_CHANNEL_MODE = 18,
    eICE_STATE_ASSEMBLY_EDIT_START = 19,
    eICE_STATE_ASSEMBLY_EDIT_END = 20,
    eICE_NUM_OF_AUTHOR_STATES = 21,
};

/// The ICE editor's model: the take being edited (an editable copy of the selected take or
/// assembly) and a copy buffer, the editor state, the selected context, scene handle, take,
/// assembly and marker, the parameter limits of the zoomed time bar, and the edit operations on
/// the keys, intervals and element values of the current channel (TheICEManager's channel
/// manager).
class ICEAuthor
{
    ICETake mTake;
    ICETake mCopyTake;
    int mState;
    int mPreviousState;
    int mAssemblyTakeNum;
    float mParamMoveBuffer;
    float mSavedParameter;
    float mParamLimits[2];
    float mAssemblyTakeParamLimits[2];
    float mSavedParamLimits[2];
    int mContextIndex;
    int mHandleIndex;
    int mTakeIndex;
    int mAssemblyIndex;
    int mMarkerIndex;
    float mRealTimeParam;
    float mRealTimeFrame;

public:
    static void *operator new(unsigned int, void *);

    // 0x83942948
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEAuthor");
    }

    static void operator delete(void *, void *);

    // 0x83942958
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEAuthor();

    ~ICEAuthor();

    void Init();

    void EditorOn();

    void EditorOff();

    bool IsEditorOn();

    bool IsEditorOff();

    // 0x83942960
    int GetState()
    {
        return mState;
    }

    void SetState(int state);

    // 0x83942968
    ICETake *GetEditTake()
    {
        return &mTake;
    }

    ICEGroup *GetCameraGroup(int context, unsigned int scene_hash);

    ICEGroup *GetCurrentGroup();

    int GetNumTakesInCurrentGroup();

    int GetNumAssemblyTakesInCurrentGroup();

    ICETakeData *GetCurrentTake();

    void LoadCurrentTake();

    void CommitCurrentTake();

    void DeleteCurrentTake();

    ICETakeData *GetCurrentAssembly();

    void LoadCurrentAssembly();

    void CommitCurrentAssembly();

    void DeleteCurrentAssembly();

    void ClearEditTake();

    bool SaveData();

    // 0x83942970
    void SetContextIndex(int index)
    {
        mContextIndex = index;
    }

    // 0x83942978
    int GetContextIndex()
    {
        return mContextIndex;
    }

    // 0x83942980
    void SetHandleIndex(int index)
    {
        mHandleIndex = index;
    }

    // 0x83942988
    int GetHandleIndex()
    {
        return mHandleIndex;
    }

    // 0x83942990
    void SetTakeIndex(int index)
    {
        mTakeIndex = index;
    }

    // 0x83942998
    int GetTakeIndex()
    {
        return mTakeIndex;
    }

    // 0x839429A0
    void SetAssemblyIndex(int index)
    {
        mAssemblyIndex = index;
    }

    // 0x839429A8
    int GetAssemblyIndex()
    {
        return mAssemblyIndex;
    }

    // 0x839429B0
    void SetMarkerIndex(int index)
    {
        mMarkerIndex = index;
    }

    // 0x839429B8
    int GetMarkerIndex()
    {
        return mMarkerIndex;
    }

    void CheckMarker();

    int GetFrameNum(float parameter);

    int GetSubTakeFrameNum(float parameter);

    void AdjustZoomRange();

    bool IsEndKeyState(int state);

    void FlipTakeUp();

    void FlipTakeDown();

    // 0x839429C0
    int GetSelectedAssemblyTakeNum()
    {
        return mAssemblyTakeNum;
    }

    int GetCurrentSubtakeNum();

    // 0x839429C8
    void SetParameter(float param, bool force_refresh)
    {
        mTake.SetParameter(param, force_refresh, false);
    }

    void SetParameterChange(float paramDelta, bool isSnap);

    // 0x839429D0
    float GetParameter() const
    {
        return mTake.GetParameter();
    }

    // 0x839429D8
    float GetSubParameter() const
    {
        return mTake.GetSubParameter();
    }

    // 0x839429E0
    float GetRealTimeFrame() const
    {
        return mRealTimeFrame;
    }

    void JumpToPreviousKey();

    void JumpToNextKey();

    // 0x83942C20
    int GetNumKeys(int channel_number) const
    {
        return mTake.GetNumKeys(channel_number);
    }

    // 0x839429E8
    int GetNumKeys() const
    {
        return mTake.GetNumKeys(TheICEManager.GetChannelManager()->GetCurrentChannelID());
    }

    // 0x83942C30
    int GetNumIntervals(int channel_number) const
    {
        return mTake.GetNumIntervals(channel_number);
    }

    int GetNumIntervals() const;

    // 0x83942C40
    int GetCurrentInterval(int channel_number) const
    {
        return mTake.GetCurrentInterval(channel_number);
    }

    // 0x83942A30
    int GetCurrentInterval() const
    {
        return mTake.GetCurrentInterval(TheICEManager.GetChannelManager()->GetCurrentChannelID());
    }

    // 0x83942C50
    unsigned short GetIntervalKey(int channel_number, unsigned short interval_number) const
    {
        return mTake.GetIntervalKey(channel_number, interval_number);
    }

    // 0x83942A78
    unsigned short GetIntervalKey(unsigned short interval_number) const
    {
        return mTake.GetIntervalKey(TheICEManager.GetChannelManager()->GetCurrentChannelID(), interval_number);
    }

    float GetIntervalSize(int channel_number, unsigned short interval_number) const;

    float GetIntervalSize(unsigned short interval_number) const;

    // 0x83942C68
    float GetIntervalStart(int channel_number, unsigned short interval_number) const
    {
        return mTake.GetIntervalStart(channel_number, interval_number);
    }

    // 0x83942AD0
    float GetIntervalStart(unsigned short interval_number) const
    {
        return mTake.GetIntervalStart(TheICEManager.GetChannelManager()->GetCurrentChannelID(), interval_number);
    }

    // 0x83942C80
    float GetIntervalEnd(int channel_number, unsigned short interval_number) const
    {
        return mTake.GetIntervalEnd(channel_number, interval_number);
    }

    // 0x83942B28
    float GetIntervalEnd(unsigned short interval_number) const
    {
        return mTake.GetIntervalEnd(TheICEManager.GetChannelManager()->GetCurrentChannelID(), interval_number);
    }

    // 0x83942CA0
    void GetIntervalBracket(int channel_number, unsigned short interval_number, float *f0, float *f1) const
    {
        mTake.GetIntervalBracket(channel_number, interval_number, f0, f1);
    }

    // 0x83942B88
    void GetIntervalBracket(unsigned short interval_number, float *f0, float *f1) const
    {
        mTake.GetIntervalBracket(TheICEManager.GetChannelManager()->GetCurrentChannelID(), interval_number, f0, f1);
    }

    // 0x83942CC0
    bool IsHardCut(int channel_number, unsigned short interval, int which_end) const
    {
        return mTake.IsHardCut(channel_number, interval, which_end);
    }

    bool IsHardCut(int which_end) const;

    bool IsHardCut(unsigned short interval, int which_end) const;

    bool Soften(unsigned short at_interval, int which_end);

    // 0x83942BD8
    bool Harden(unsigned short at_interval, int which_end)
    {
        return mTake.Harden(TheICEManager.GetChannelManager()->GetCurrentChannelID(), at_interval, which_end);
    }

    // 0x83942CE8
    float GetValueFloat(int element_number) const
    {
        return mTake.GetValueFloat(element_number);
    }

    // 0x83942CE0
    float GetValueFloat(int element_number, unsigned short index) const
    {
        return mTake.GetValueFloat(element_number, index);
    }

    // 0x83942CF8
    int GetValueInt(int element_number) const
    {
        return mTake.GetValueInt(element_number);
    }

    // 0x83942CF0
    int GetValueInt(int element_number, unsigned short index) const
    {
        return mTake.GetValueInt(element_number, index);
    }

    ICEValue GetValue(int element_number, unsigned short index) const;

    // 0x83947618
    void SetValueFloat(int element_number, unsigned short index, float value)
    {
        mTake.SetValue(element_number, index, ICEValue(value));
    }

    // 0x83947640
    void SetValueInt(int element_number, unsigned short index, int value)
    {
        mTake.SetValue(element_number, index, ICEValue(value));
    }

    // 0x83947670
    void SetValue(int element_number, unsigned short index, ICEValue value)
    {
        mTake.SetValue(element_number, index, value);
    }

    float GetKeyFloatValue(int elementID);

    void SetKeyElementValueChange(int elementID, float delta);

    void SetKeyElementValue(int elementID, float value);

    // 0x83942D00
    // elementNumber is one of the interval elements eICE_INTERVAL_CUBIC_* (positive: cubic).
    bool IsCubic(int elementNumber, unsigned short intervalNumber) const
    {
        return (mTake.GetValueInt(elementNumber, intervalNumber) > 0) ? true : false;
    }

    // 0x83942D30
    unsigned char GetEyeSpace(unsigned short intervalNumber) const
    {
        return mTake.GetValueInt(eICE_INTERVAL_SPACE_EYE, intervalNumber);
    }

    // 0x83942D60
    unsigned char GetCurrentEyeSpace() const
    {
        return mTake.GetValueInt(eICE_INTERVAL_SPACE_EYE);
    }

    // 0x83942D88
    unsigned char GetLookSpace(unsigned short intervalNumber) const
    {
        return mTake.GetValueInt(eICE_INTERVAL_SPACE_LOOK, intervalNumber);
    }

    // 0x83942DB8
    unsigned char GetCurrentLookSpace() const
    {
        return mTake.GetValueInt(eICE_INTERVAL_SPACE_LOOK);
    }

    // 0x83942DE0
    unsigned char GetCurrentEyeAvatar() const
    {
        return mTake.GetValueInt(eICE_INTERVAL_AVATAR_EYE);
    }

    // 0x83942E08
    unsigned char GetCurrentLookAvatar() const
    {
        return mTake.GetValueInt(eICE_INTERVAL_AVATAR_LOOK);
    }

    // 0x83942E30
    bool Insert(bool isHardCut)
    {
        return mTake.Insert(TheICEManager.GetChannelManager()->GetCurrentChannelID(), isHardCut);
    }

    // 0x83942E88
    bool Delete()
    {
        return mTake.Delete(TheICEManager.GetChannelManager()->GetCurrentChannelID());
    }

    // 0x83942ED0
    bool DeleteLeftSideKey()
    {
        return mTake.DeleteLeftSideKey(TheICEManager.GetChannelManager()->GetCurrentChannelID());
    }

    bool ToggleKey();

    bool MoveParameter(float delta, bool isSnap);

    void SlipParameter(float delta);

    // 0x83942F18
    bool Undo()
    {
        return mTake.PopUndo();
    }

    // 0x839476A0
    // Copies one element of the selected key of the current channel into the copy buffer.
    // IsEndKeyState(-1) asks about the current state (the binary has that call inlined).
    bool CopyKeyElement(int elementIndex)
    {
        return mTake.CopyElement(mCopyTake, TheICEManager.GetChannelManager()->GetCurrentChannelID(), IsEndKeyState(-1), elementIndex);
    }

    bool CopyKeyElements();

    // 0x83947730
    // Pastes one element from the copy buffer into the selected key of the current channel.
    bool PasteKeyElement(int elementIndex)
    {
        return mTake.PasteElement(mCopyTake, TheICEManager.GetChannelManager()->GetCurrentChannelID(), IsEndKeyState(-1), elementIndex);
    }

    bool PasteKeyElements();

    // 0x83942F20
    void SetParamLimits(float leftLimit, float rightLimit)
    {
        mParamLimits[0] = leftLimit;
        mParamLimits[1] = rightLimit;
    }

    // 0x83942F30
    void GetParamLimits(float &leftLimit, float &rightLimit)
    {
        leftLimit = mParamLimits[0];
        rightLimit = mParamLimits[1];
    }

    // 0x83942F48
    void SetAssemblyTakeParamLimits(float leftLimit, float rightLimit)
    {
        mAssemblyTakeParamLimits[0] = leftLimit;
        mAssemblyTakeParamLimits[1] = rightLimit;
    }

    // 0x83942F58
    void GetAssemblyTakeParamLimits(float &leftLimit, float &rightLimit)
    {
        leftLimit = mAssemblyTakeParamLimits[0];
        rightLimit = mAssemblyTakeParamLimits[1];
    }

    float GetShuttleSpeed();

    // 0x83942F70
    void SetParameterLength(float paramLength)
    {
        mTake.SetLength(paramLength);
    }

    // 0x83942F88
    float GetParameterLength()
    {
        return mTake.GetLength();
    }

    // 0x83942FA8
    float GetSubTakeParamLength()
    {
        return mTake.GetSubTakeLength();
    }

    // 0x83942FC8
    // Length of the current sub-take relative to the assembly's length (0 when the assembly has
    // no length).
    float GetSubAssemRatio()
    {
        if (GetParameterLength() == 0.0f)
            return 0.0f;
        return GetSubTakeParamLength() / GetParameterLength();
    }

    void SetSceneTime(float time);

    void GetSpaceTransformationMatrix(ICE::Matrix4 *transMat, unsigned char space, unsigned char avatar);

    void GetWorldTransformationMatrix(ICE::Matrix4 *transMat, unsigned char space, unsigned char avatar);

    void GetWorldOrientationMatrix(ICE::Matrix4 *orientMat, unsigned char space, unsigned char avatar);

    void TransformSpace(ICE::Vector3 *toTransformed, unsigned char fromSpace, unsigned char fromAvatar, unsigned char toSpace, unsigned char toAvatar);

    void SwitchEyeSpace(unsigned short intervalIndex, unsigned char toSpace, unsigned char toAvatar);

    void SwitchLookSpace(unsigned short intervalIndex, unsigned char toSpace, unsigned char toAvatar);

    bool AdvanceAnimation(float realTimeElapsed);

    bool AdvanceAssemblyAnimation(float realTimeFramesElapsed);

    bool InsertTakeSegment(float markInParam, float markedLength);

    bool DeleteTakeSegment();

    bool ChangeTakeLength(float change);

    bool ChangeAssemTakeLength(float change);

    void ScaleTakeLength(ICETake *take, float newLength);

    void ScaleTakeLengthInAssembly(ICETake *take, float newLength);

    void ScaleCameraGroupLength(float newLength);
};

namespace ICE {

extern const char *SaveFileNamePrefix;
extern const char *SaveFileNameSuffix;
extern const Vector4 *OverrideBarColors[2][2];

} // namespace ICE

#endif // ICE_RUNTIME_COMMON_UI_ICEAUTHOR_H
