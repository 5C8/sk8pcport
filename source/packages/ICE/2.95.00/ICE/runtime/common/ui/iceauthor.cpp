// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE camera editor model: loads, commits and deletes takes and assemblies, saves the camera data,
/// and implements the edit operations (keys, element values, spaces, take lengths, playback) the
/// editor controller drives.

#include "iceauthor.h"

#include "icecontroller.h"
#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icecolor.h"
#include "ICE/runtime/common/icecontextmanager.h"
#include "ICE/runtime/common/iceelementmanager.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/interfaces/iiceanchor.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/interfaces/iiceworldmanager.h"
#include "ice/sk8/iceuserfile.h"

#include <stdio.h>

static const float MAX_BUTTON_AUTO_REPEAT_TIME = 0.5f;

namespace ICE {

const Vector4 *OverrideBarColors[2][2] = { { &GreenDark, &GreenBright }, { &OrangeDark, &OrangeBright } };
const char *SaveFileNamePrefix = "Ice";
const char *SaveFileNameSuffix = "Cameras_ToMerge.moo";

} // namespace ICE

/// Part of the zoomed time bar's width within which moving the parameter snaps to a key.
#define ICE_KEY_SNAP_FRACTION 0.015f

// 0x83943698
ICEAuthor::ICEAuthor()
: mState(eICE_STATE_OFF),
  mPreviousState(eICE_STATE_OFF),
  mParamMoveBuffer(0.0f),
  mSavedParameter(0.0f)
{
    mAssemblyTakeNum = 0;
    mParamLimits[0] = 0.0f;
    mSavedParamLimits[0] = 0.0f;
    mParamLimits[1] = 1.0f;
    mSavedParamLimits[1] = 1.0f;
    mAssemblyTakeParamLimits[0] = 0.0f;
    mAssemblyTakeParamLimits[1] = 1.0f;
    mContextIndex = 0;
    mHandleIndex = 0;
    mTakeIndex = 0;
    mAssemblyIndex = 0;
    mMarkerIndex = -1;
    mRealTimeParam = 0.0f;
    mRealTimeFrame = 0.0f;
}

// 0x8394FDF0
ICEAuthor::~ICEAuthor()
{
    SetState(eICE_STATE_OFF);
}

// 0x83943730
void ICEAuthor::Init()
{
    InitICEDescriptions();
}

// 0x83943738
bool ICEAuthor::IsEditorOn()
{
    return mState > eICE_STATE_OFF;
}

// 0x83943758
bool ICEAuthor::IsEditorOff()
{
    return mState <= eICE_STATE_OFF;
}

// 0x8394FE30
void ICEAuthor::EditorOn()
{
    if (IsEditorOff())
        SetState(eICE_STATE_BROWSER);
}

// 0x8394FE60
void ICEAuthor::EditorOff()
{
    if (IsEditorOn())
        SetState(eICE_STATE_OFF);
}

/**
  \brief Switches the editor state: leaves the old state (stops playback, reports or discards key
         edits, restores the parameter and zoom saved when a key was selected), then enters the
         new one (selecting a key saves the parameter and zoom and moves to the key; editing pushes
         an undo copy).
  \param state  The new state (eICEAuthorState).
*/
// 0x8394E760
void ICEAuthor::SetState(int state)
{
    if (mState == state)
        return;

    mPreviousState = mState;

    // Leaving a key selection or edit state: back to where the parameter and zoom were before.
    if (mState == eICE_STATE_SELECTED_START_KEY || mState == eICE_STATE_SELECTED_END_KEY
        || mState == eICE_STATE_EDIT_START_KEY || mState == eICE_STATE_EDIT_END_KEY
        || mState == eICE_STATE_SELECT_COPY_MODE || mState == eICE_STATE_ASSEMBLY_EDIT_START
        || mState == eICE_STATE_ASSEMBLY_EDIT_END)
    {
        mTake.SetParameter(mSavedParameter, false, false);
        mParamLimits[0] = mSavedParamLimits[0];
        mParamLimits[1] = mSavedParamLimits[1];
    }

    switch (mState)
    {
        case eICE_STATE_OFF:
            TheICEManager.GetChannelManager()->OnRelease();
            TheICESceneManager->ReleaseScene();
            mTake.NewEditBuffer();
            mCopyTake.NewEditBuffer();
            LoadCurrentTake();
            break;

        // Leaving an edit: report a change, or drop the undo copy pushed on entering.
        case eICE_STATE_INTERVAL_SETTINGS:
            if (!mTake.DataChanged())
                mTake.DiscardUndo();
            else
                printf("ICE INFO: Interval data changed.\n");
            break;

        case eICE_STATE_SELECTED_START_KEY:
            if (!mTake.DataChanged())
                mTake.DiscardUndo();
            else
                printf("ICE INFO: Changed key parameter or tangent handle.\n");
            break;

        case eICE_STATE_SELECTED_END_KEY:
            if (!mTake.DataChanged())
                mTake.DiscardUndo();
            else
                printf("ICE INFO: Changed key parameter or tangent handle.\n");
            break;

        case eICE_STATE_EDIT_START_KEY:
        case eICE_STATE_EDIT_END_KEY:
            if (!mTake.DataChanged())
                mTake.DiscardUndo();
            else
                printf("ICE INFO: Changed key data.\n");
            break;

        case eICE_STATE_ASSEMBLY_MARK:
            mAssemblyTakeParamLimits[0] = 0.0f;
            mAssemblyTakeParamLimits[1] = 1.0f;
            break;

        case eICE_STATE_ASSEMBLY_EDIT:
            mTake.SetSubParameter(0.0f);
            break;

        case eICE_STATE_PLAYING_ANIMATION:
        case eICE_STATE_ASSEMBLY_EDIT_PLAYING:
            if (mTake.GetParameter() > 0.0f)
                TheICERenderer->PlaybackStop(mTake.GetLength() * mTake.GetParameter());
            break;

        default:
            break;
    }

    mState = state;

    // Entering a key selection or edit state: remember the parameter and zoom, then move to the key.
    if (mState == eICE_STATE_SELECTED_START_KEY || mState == eICE_STATE_SELECTED_END_KEY
        || mState == eICE_STATE_EDIT_START_KEY || mState == eICE_STATE_EDIT_END_KEY
        || mState == eICE_STATE_SELECT_COPY_MODE || mState == eICE_STATE_ASSEMBLY_EDIT_START
        || mState == eICE_STATE_ASSEMBLY_EDIT_END)
    {
        mSavedParameter = mTake.GetParameter();
        mSavedParamLimits[0] = mParamLimits[0];
        mSavedParamLimits[1] = mParamLimits[1];

        float startKey;
        float endKey;
        int interval = GetCurrentInterval();
        bool isEndKey = IsEndKeyState(-1);
        GetIntervalBracket(interval, &startKey, &endKey);
        mTake.SetParameter(isEndKey ? endKey : startKey, true, false);
        AdjustZoomRange();
    }

    switch (mState)
    {
        case eICE_STATE_OFF:
            TheICEManager.GetChannelManager()->OnRelease();
            TheICESceneManager->ReleaseScene();
            mTake.FreeEditBuffer();
            mCopyTake.FreeEditBuffer();
            break;

        case eICE_STATE_BROWSER:
            mParamLimits[0] = 0.0f;
            mParamLimits[1] = 1.0f;
            mAssemblyTakeParamLimits[0] = 0.0f;
            mAssemblyTakeParamLimits[1] = 1.0f;
            TheICEManager.GetChannelManager()->SetCurrentChannel(eICE_CHANNEL_MAIN);
            mAssemblyTakeNum = 0;
            break;

        // Entering an edit: load the selected key's values into the editor's element value table and
        // push an undo copy.
        case eICE_STATE_SELECTED_START_KEY:
        case eICE_STATE_SELECTED_END_KEY:
        {
            unsigned short interval = GetCurrentInterval();
            bool isEndKey = IsEndKeyState(-1);
            TheICEElementManager.UpdateValues(0, TheICEManager.GetChannelManager()->GetCurrentChannelID(), GetIntervalKey(interval) + isEndKey, &mTake);
        }
            // fall through
        case eICE_STATE_INTERVAL_SETTINGS:
            mTake.PushUndo();
            break;

        case eICE_STATE_EDIT_START_KEY:
        case eICE_STATE_EDIT_END_KEY:
        {
            unsigned short interval = GetCurrentInterval();
            bool isEndKey = IsEndKeyState(-1);
            TheICEElementManager.UpdateValues(0, TheICEManager.GetChannelManager()->GetCurrentChannelID(), GetIntervalKey(interval) + isEndKey, &mTake);
            mTake.PushUndo();
            break;
        }

        case eICE_STATE_PLAYING_ANIMATION:
            if (mTake.GetParameter() == 0.0f)
                TheICEManager.GetChannelManager()->OnTakeStart();
            TheICERenderer->PlaybackStart(mTake.GetLength() * mTake.GetParameter());
            mRealTimeParam = mTake.GetParameter();
            mRealTimeFrame = mTake.GetParameter() * mTake.GetLength();
            TheICEWorldManager->Reset();
            break;

        case eICE_STATE_ASSEMBLY_MARK:
            TheICEManager.GetChannelManager()->SetCurrentChannel(eICE_CHANNEL_MAIN);
            mTake.SetSubTake(mAssemblyTakeNum, true);
            break;

        case eICE_STATE_ASSEMBLY_EDIT:
            if (mPreviousState == eICE_STATE_ASSEMBLY_MARK)
                TheICEManager.GetChannelManager()->SetCurrentChannel(eICE_CHANNEL_ASSEMBLY);
            mTake.SetParameter(mTake.GetParameter(), true, false);
            break;

        case eICE_STATE_ASSEMBLY_EDIT_PLAYING:
            if (mTake.GetParameter() == 0.0f)
                TheICEManager.GetChannelManager()->OnTakeStart();
            mTake.SetParameter(mTake.GetParameter(), true, false);
            if (mTake.GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE) != 0)
                SetSceneTime(mTake.GetSubTakeLength() * mTake.GetSubParameter());
            TheICERenderer->PlaybackStart(mTake.GetLength() * mTake.GetParameter());
            mRealTimeParam = mTake.GetParameter();
            mRealTimeFrame = mTake.GetParameter() * mTake.GetLength();
            TheICEWorldManager->Reset();
            break;

        default:
            break;
    }
}

// 0x83943778
ICEGroup *ICEAuthor::GetCameraGroup(int context, unsigned int scene_hash)
{
    return TheICEContextManager.GetCameraGroup(context, scene_hash);
}

// 0x83943788
ICEGroup *ICEAuthor::GetCurrentGroup()
{
    return TheICEContextManager.GetCameraGroupByIndex(mContextIndex, mHandleIndex);
}

// 0x839437A0
ICETakeData *ICEAuthor::GetCurrentTake()
{
    ICEGroup *group = GetCurrentGroup();
    if (group != NULL)
        return group->GetTake(mTakeIndex);
    return NULL;
}

/**
  \brief Copies the selected take into the edit take, or starts an empty one in the current group
         when there is no such take.
*/
// 0x83948440
void ICEAuthor::LoadCurrentTake()
{
    ICETakeData *takeData = GetCurrentTake();
    if (takeData != NULL)
    {
        TheICEManager.GetChannelManager()->InitVisibility(takeData);
        *mTake.GetData() = *takeData;
        mTake.SetDataPointers(mTake.GetData(), false);
        mTake.SetParameter(0.0f, true, false);
    }
    else
    {
        ClearEditTake();
    }
}

/**
  \brief Writes the edit take back to the selected take, or adds it to the current group as a new
         take (and starts a fresh edit copy of it).
*/
// 0x83948510
void ICEAuthor::CommitCurrentTake()
{
    ICETakeData *takeData = GetCurrentTake();
    if (takeData != NULL)
    {
        GetCurrentGroup()->SetTakeData(takeData, mTake.GetData());
    }
    else
    {
        GetCurrentGroup()->AddTake(mTake.GetData());
        mTake.NewEditBuffer();
        LoadCurrentTake();
    }
}

/**
  \brief Deletes the selected take from the current group. Assembly intervals that played the
         deleted take lose their sub-take; those that played a later take are renumbered.
*/
// 0x839485B0
void ICEAuthor::DeleteCurrentTake()
{
    ICEGroup *group = GetCurrentGroup();
    if (group == NULL)
        return;

    int numAssemblies = group->GetNumAssemblyTakes();
    for (int assemblyIndex = 0; assemblyIndex < numAssemblies; ++assemblyIndex)
    {
        ICETakeData *assemblyData = group->GetAssembly(assemblyIndex);
        if (assemblyData == NULL)
            continue;

        ICETake take;
        take.SetDataPointers(assemblyData, false);

        int numIntervals = assemblyData->GetNumIntervals(eICE_CHANNEL_ASSEMBLY);
        for (int interval = 0; interval < numIntervals; ++interval)
        {
            if (take.GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE, interval) == 0)
                continue;

            int takeNumber = take.GetValueInt(eICE_INTERVAL_TAKE_NUMBER, interval);
            if (takeNumber > mTakeIndex)
            {
                if (takeNumber - 1 < 0)
                {
                    take.SetValue(eICE_INTERVAL_CONTAINS_SUBTAKE, interval, ICEValue(0));
                    take.SetValue(eICE_INTERVAL_TAKE_NUMBER, interval, ICEValue(0));
                }
                else
                {
                    take.SetValue(eICE_INTERVAL_TAKE_NUMBER, interval, ICEValue(takeNumber - 1));
                }
            }
            else if (takeNumber == mTakeIndex)
            {
                take.SetValue(eICE_INTERVAL_CONTAINS_SUBTAKE, interval, ICEValue(0));
                take.SetValue(eICE_INTERVAL_TAKE_NUMBER, interval, ICEValue(0));
            }
        }

        take.SetDataPointers(NULL, false);
    }

    group->FlushTake(group->GetTake(mTakeIndex));
    mTakeIndex = ICE::Min(mTakeIndex, group->GetNumTakes());
}

// 0x83943808
ICETakeData *ICEAuthor::GetCurrentAssembly()
{
    ICEGroup *group = GetCurrentGroup();
    if (group != NULL)
        return group->GetAssembly(mAssemblyIndex);
    return NULL;
}

/**
  \brief Copies the selected assembly into the edit take, or starts an empty assembly (one
         assembly key at the start) when there is none; then selects the current sub-take.
*/
// 0x83948720
void ICEAuthor::LoadCurrentAssembly()
{
    ICETakeData *assemblyData = GetCurrentAssembly();
    if (assemblyData != NULL)
    {
        *mTake.GetData() = *assemblyData;
        mTake.SetDataPointers(mTake.GetData(), false);
    }
    else
    {
        ClearEditTake();
        mTake.SetParameter(0.0f, true, false);
        mTake.Insert(eICE_CHANNEL_ASSEMBLY, false);
    }

    mTake.SetSubTake(mAssemblyTakeNum, true);
}

/**
  \brief Writes the edit take back to the selected assembly, or adds it to the current group as a
         new assembly.
*/
// 0x83948808
void ICEAuthor::CommitCurrentAssembly()
{
    ICETakeData *assemblyData = GetCurrentAssembly();
    if (assemblyData != NULL)
    {
        GetCurrentGroup()->SetAssemblyData(assemblyData, mTake.GetData());
    }
    else
    {
        GetCurrentGroup()->AddAssembly(mTake.GetData());
        mTake.NewEditBuffer();
        LoadCurrentAssembly();
    }
}

// 0x83943870
void ICEAuthor::DeleteCurrentAssembly()
{
    ICEGroup *group = GetCurrentGroup();
    if (group != NULL)
    {
        group->FlushAssembly(group->GetAssembly(mAssemblyIndex));
        mAssemblyIndex = ICE::Min(mAssemblyIndex, group->GetNumAssemblyTakes());
    }
}

/**
  \brief Replaces the edit take with an empty one belonging to the current group.
*/
// 0x839438E8
void ICEAuthor::ClearEditTake()
{
    mTake.FreeEditBuffer();
    mTake.NewEditBuffer();

    ICEGroup *group = GetCurrentGroup();
    if (group != NULL)
        mTake.GetData()->SetGroup(group);
}

/**
  \brief Writes the takes of every non-internal context to "Ice<context>Cameras_ToMerge.moo", one
         SET block per context with a GROUP block per group that has takes.
  \return  false when a file could not be opened.
*/
// 0x83943940
bool ICEAuthor::SaveData()
{
    bool result = true;

    for (int contextIndex = 0; contextIndex < TheICEContextManager.GetNumContexts(); ++contextIndex)
    {
        ICEContext *context = TheICEContextManager.GetContextByIndex(contextIndex);
        if (context->GetInternal())
            continue;

        char file_name[128];
        sprintf(file_name, "%s%s%s", ICE::SaveFileNamePrefix, context->GetName(), ICE::SaveFileNameSuffix);

        _iobuf *file = ICE::User::FileOpen(file_name, "w");
        if (file != NULL)
        {
            ICE::User::FilePrintf(file, "SET: %s\n", context->GetName());
            for (int groupIndex = 0; groupIndex < context->GetNumGroups(); ++groupIndex)
            {
                ICEGroup *group = context->GetCameraGroupByIndex(groupIndex);
                if (group->GetNumTakes() != 0)
                {
                    char group_name[128];
                    group->GetName(group_name, false);
                    ICE::User::FilePrintf(file, "\tGROUP: %#08x //%s\n", group->GetHandle(), group_name);
                    group->SaveData(file);
                    ICE::User::FilePrintf(file, "\tENDGROUP:\n");
                }
            }

            ICE::User::FilePrintf(file, "ENDSET:\n");
            ICE::User::FileClose(file);
        }
        else
        {
            result = false;
        }
    }

    return result;
}

/**
  \brief Selects the first marker when the current group of a scene-based context has a scene
         marker slot.
*/
// 0x83943A80
void ICEAuthor::CheckMarker()
{
    if (TheICEContextManager.GetContextByIndex(mContextIndex)->GetSceneBased())
    {
        ICEGroup *group = GetCurrentGroup();
        if (group != NULL && TheICESceneManager->GetSceneMarkerSlot(group->GetHandle()) > -1)
            mMarkerIndex = 0;
    }
}

// 0x83943B18
int ICEAuthor::GetFrameNum(float parameter)
{
    return ICE::TimeToFrame(mTake.GetLength() * parameter);
}

// 0x83943B60
int ICEAuthor::GetSubTakeFrameNum(float parameter)
{
    return ICE::TimeToFrame(mTake.GetSubTakeLength() * parameter);
}

// 0x83943BA8
int ICEAuthor::GetNumTakesInCurrentGroup()
{
    ICEGroup *group = GetCurrentGroup();
    if (group != NULL)
        return group->GetNumTakes();
    return 0;
}

// 0x83943C00
int ICEAuthor::GetNumAssemblyTakesInCurrentGroup()
{
    ICEGroup *group = GetCurrentGroup();
    if (group != NULL)
        return group->GetNumAssemblyTakes();
    return 0;
}

/**
  \brief Scrolls the zoomed parameter range (the assembly take's range while marking an assembly)
         so that it contains the current parameter, keeping its width.
*/
// 0x83943C58
void ICEAuthor::AdjustZoomRange()
{
    float param = mTake.GetParameter();
    float *limits = (mState == eICE_STATE_ASSEMBLY_MARK) ? mAssemblyTakeParamLimits : mParamLimits;

    if (param < limits[0])
    {
        limits[1] -= limits[0] - param;
        limits[0] = param;
    }
    else if (param > limits[1])
    {
        limits[0] += param - limits[1];
        limits[1] = param;
    }
}

/**
  \brief Tells whether a state works on the end key of the current interval.
  \param state  The state to test; -1 for the current state (the copy and channel selection modes
                answer for the state they were entered from).
*/
// 0x83943CB8
bool ICEAuthor::IsEndKeyState(int state)
{
    if (state == -1)
    {
        state = mState;
        if (state == eICE_STATE_SELECT_COPY_MODE || state == eICE_STATE_SELECT_CHANNEL_MODE)
            return IsEndKeyState(mPreviousState);
    }

    if (state == eICE_STATE_SELECTED_END_KEY || state == eICE_STATE_EDIT_END_KEY || state == eICE_STATE_ASSEMBLY_EDIT_END)
        return true;
    return false;
}

/**
  \brief Selects the previous take of the group as the assembly's sub-take (wrapping to the last).
*/
// 0x83943D08
void ICEAuthor::FlipTakeUp()
{
    if (mAssemblyTakeNum > 0)
        --mAssemblyTakeNum;
    else
        mAssemblyTakeNum = GetNumTakesInCurrentGroup() - 1;
    mTake.SetSubTake(mAssemblyTakeNum, true);
}

/**
  \brief Selects the next take of the group as the assembly's sub-take (wrapping to the first).
*/
// 0x83943D80
void ICEAuthor::FlipTakeDown()
{
    if (mAssemblyTakeNum < GetNumTakesInCurrentGroup() - 1)
        ++mAssemblyTakeNum;
    else
        mAssemblyTakeNum = 0;
    mTake.SetSubTake(mAssemblyTakeNum, true);
}

/**
  \brief The take number the current assembly interval plays, or -1 when it plays none.
*/
// 0x83943E00
int ICEAuthor::GetCurrentSubtakeNum()
{
    if (mTake.GetNumIntervals(eICE_CHANNEL_ASSEMBLY) != 0 && mTake.GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE) != 0)
        return mTake.GetValueInt(eICE_INTERVAL_TAKE_NUMBER);
    return -1;
}

/**
  \brief Moves the parameter by paramDelta. With snapping, a parameter near a key of the current
         interval (limited to the main channel's interval) jumps onto it, and once on a key the
         movement is buffered until half the buffer leaves the snap range.
  \param paramDelta  Parameter change.
  \param isSnap      Snap to keys.
*/
// 0x83943E68
void ICEAuthor::SetParameterChange(float paramDelta, bool isSnap)
{
    float delta = paramDelta;
    if (paramDelta == 0.0f)
        return;

    if (isSnap)
    {
        float param = mTake.GetParameter();
        float snapRange = (mParamLimits[1] - mParamLimits[0]) * ICE_KEY_SNAP_FRACTION;

        float intervalStart;
        float intervalEnd;
        GetIntervalBracket(GetCurrentInterval(), &intervalStart, &intervalEnd);

        int channel = TheICEManager.GetChannelManager()->GetCurrentChannelID();
        if (channel != eICE_CHANNEL_MAIN && channel != eICE_CHANNEL_ASSEMBLY)
        {
            float mainIntervalStart;
            float mainIntervalEnd;
            mTake.GetIntervalBracket(eICE_CHANNEL_MAIN, mTake.GetCurrentInterval(eICE_CHANNEL_MAIN), &mainIntervalStart, &mainIntervalEnd);
            if (intervalStart < mainIntervalStart)
                intervalStart = mainIntervalStart;
            if (intervalEnd > mainIntervalEnd)
                intervalEnd = mainIntervalEnd;
        }

        if (param == ICE::Clamp(param, intervalStart - snapRange, intervalStart + snapRange))
            delta = intervalStart - param;
        else if (param == ICE::Clamp(param, intervalEnd - snapRange, intervalEnd + snapRange))
            delta = intervalEnd - param;

        if (delta == 0.0f)
            mParamMoveBuffer = paramDelta + mParamMoveBuffer;

        float bufferedDelta = mParamMoveBuffer * 0.5f;
        if ((mParamMoveBuffer > 0.0f) ? (bufferedDelta > snapRange) : (bufferedDelta < -snapRange))
        {
            mParamMoveBuffer = 0.0f;
            delta = bufferedDelta;
        }
    }

    float newParam = ICE::Clamp(mTake.GetParameter() + delta, 0.0f, 1.0f);
    mTake.SetParameter(newParam, false, mState == eICE_STATE_ASSEMBLY_MARK);
}

/**
  \brief Moves the parameter to the previous key of the current channel (not before the main
         channel's previous key).
*/
// 0x83944038
void ICEAuthor::JumpToPreviousKey()
{
    int channel = TheICEManager.GetChannelManager()->GetCurrentChannelID();
    float param = mTake.GetParameter() - ICE::ICE_SMALL_FLOAT;

    int interval = GetCurrentInterval();
    float keyParam = GetIntervalStart(interval);
    if (param < keyParam && interval > 0)
        keyParam = GetIntervalStart(interval - 1);

    if (channel != eICE_CHANNEL_MAIN && channel != eICE_CHANNEL_ASSEMBLY)
    {
        int mainInterval = mTake.GetCurrentInterval(eICE_CHANNEL_MAIN);
        float mainKeyParam = mTake.GetIntervalStart(eICE_CHANNEL_MAIN, mainInterval);
        if (param < mainKeyParam && mainInterval > 0)
            mainKeyParam = mTake.GetIntervalStart(eICE_CHANNEL_MAIN, mainInterval - 1);
        if (keyParam <= mainKeyParam)
            keyParam = mainKeyParam;
    }

    mTake.SetParameter(keyParam, false, TheICEManager.GetChannelManager()->GetCurrentChannelID() != eICE_CHANNEL_ASSEMBLY);
}

/**
  \brief Moves the parameter to the next key of the current channel (not past the main channel's
         next key).
*/
// 0x83944160
void ICEAuthor::JumpToNextKey()
{
    int channel = TheICEManager.GetChannelManager()->GetCurrentChannelID();
    float param = mTake.GetParameter() + ICE::ICE_SMALL_FLOAT;

    int interval = GetCurrentInterval();
    float keyParam = GetIntervalEnd(interval);
    if (param > keyParam && interval < GetNumKeys() - 1)
        keyParam = GetIntervalEnd(interval + 1);

    float nextParam = keyParam;
    if (channel != eICE_CHANNEL_MAIN && channel != eICE_CHANNEL_ASSEMBLY)
    {
        int mainInterval = mTake.GetCurrentInterval(eICE_CHANNEL_MAIN);
        nextParam = mTake.GetIntervalEnd(eICE_CHANNEL_MAIN, mainInterval);
        if (param > nextParam && mainInterval < mTake.GetNumKeys(eICE_CHANNEL_MAIN) - 1)
            nextParam = mTake.GetIntervalEnd(eICE_CHANNEL_MAIN, mainInterval + 1);
        if (keyParam < nextParam)
            nextParam = keyParam;
    }

    mTake.SetParameter(nextParam, false, channel != eICE_CHANNEL_ASSEMBLY);
}

/**
  \brief Changes an element of the selected key by delta: float elements wrap or clamp to the
         element's range in the editor's value table, integer elements are read from the take,
         changed by the truncated delta and wrapped or clamped; the result goes to both the value
         table and the key.
  \param elementID  Key element (ICEElement ID).
  \param delta      Change.
*/
// 0x839488A8
void ICEAuthor::SetKeyElementValueChange(int elementID, float delta)
{
    if (delta == 0.0f)
        return;

    ICEElementDesc *desc = TheICEElementManager.GetElementDescByID(elementID);
    ICEElementValue *elementValue = TheICEElementManager.GetElementValueByID(elementID);
    int key = GetIntervalKey(GetCurrentInterval()) + IsEndKeyState(-1);

    if (desc->IsInt())
    {
        int value = mTake.GetValueInt(elementID, key) + (int)delta;
        if (desc->GetRoll())
            value = ICE::Roll(value, desc->GetMinSignedInt(), desc->GetMaxSignedInt());
        else
            value = ICE::Clamp(value, desc->GetMinSignedInt(), desc->GetMaxSignedInt());
        elementValue->SetValue((float)value);
        mTake.SetValue(elementID, key, ICEValue(value));
    }
    else
    {
        float value = elementValue->GetValue() + delta;
        if (desc->GetRoll())
            value = ICE::Roll(value, desc->GetMinFloat(), desc->GetMaxFloat());
        else
            value = ICE::Clamp(value, desc->GetMinFloat(), desc->GetMaxFloat());
        elementValue->SetValue(value);
        mTake.SetValue(elementID, key, ICEValue(value));
    }
}

/**
  \brief Sets an element of the selected key (and the editor's value table entry) to a value.
  \param elementID  Key element (ICEElement ID).
  \param value      New value.
*/
// 0x83948AF8
void ICEAuthor::SetKeyElementValue(int elementID, float value)
{
    unsigned short key = GetIntervalKey(GetCurrentInterval()) + IsEndKeyState(-1);
    TheICEElementManager.GetElementValueByID(elementID)->SetValue(value);
    mTake.SetValue(elementID, key, ICEValue(value));
}

// 0x839442A0
float ICEAuthor::GetKeyFloatValue(int elementID)
{
    return TheICEElementManager.GetElementValueByID(elementID)->GetValue();
}

/**
  \brief Toggles the selected end of the current interval between a hard cut and a soft key.
*/
// 0x839442D0
bool ICEAuthor::ToggleKey()
{
    int channel = TheICEManager.GetChannelManager()->GetCurrentChannelID();
    bool isEndKey = IsEndKeyState(-1);
    int interval = GetCurrentInterval();

    if (mTake.IsHardCut(channel, isEndKey))
        return mTake.Soften(channel, interval, isEndKey);
    return mTake.Harden(channel, interval, isEndKey);
}

/**
  \brief Moves the selected key of the current interval by delta. With snapping (not on the main
         channel), a key near a main channel key jumps onto it, as in SetParameterChange.
  \param delta   Parameter change.
  \param isSnap  Snap to the main channel's keys.
  \return        The take's MoveParameter result.
*/
// 0x839443A8
bool ICEAuthor::MoveParameter(float delta, bool isSnap)
{
    int channel = TheICEManager.GetChannelManager()->GetCurrentChannelID();

    float moveDelta = delta;
    if (isSnap && delta != 0.0f && channel != eICE_CHANNEL_MAIN)
    {
        float param = mTake.GetParameter();
        float snapRange = (mParamLimits[1] - mParamLimits[0]) * ICE_KEY_SNAP_FRACTION;

        float mainIntervalStart;
        float mainIntervalEnd;
        mTake.GetIntervalBracket(eICE_CHANNEL_MAIN, mTake.GetCurrentInterval(eICE_CHANNEL_MAIN), &mainIntervalStart, &mainIntervalEnd);

        if (param == ICE::Clamp(param, mainIntervalStart - snapRange, mainIntervalStart + snapRange))
            moveDelta = mainIntervalStart - param;
        else if (param == ICE::Clamp(param, mainIntervalEnd - snapRange, mainIntervalEnd + snapRange))
            moveDelta = mainIntervalEnd - param;

        if (moveDelta == 0.0f)
            mParamMoveBuffer += delta;

        float bufferedDelta = mParamMoveBuffer * 0.5f;
        if ((mParamMoveBuffer > 0.0f) ? (bufferedDelta > snapRange) : (bufferedDelta < -snapRange))
        {
            mParamMoveBuffer = 0.0f;
            moveDelta = bufferedDelta;
        }
    }

    return mTake.MoveParameter(channel, GetCurrentInterval(), IsEndKeyState(-1), moveDelta);
}

/**
  \brief Slips the selected assembly key: moves the sub-take start with it (assembly channel only).
  \param delta  Parameter change.
*/
// 0x83944550
void ICEAuthor::SlipParameter(float delta)
{
    if (TheICEManager.GetChannelManager()->GetCurrentChannelID() == eICE_CHANNEL_ASSEMBLY)
        mTake.SlipParameter(eICE_CHANNEL_ASSEMBLY, GetCurrentInterval(), IsEndKeyState(-1), delta);
}

/**
  \brief Copies the masked key elements of the current channel's selected key into the copy buffer.
  \return  false when an element could not be copied.
*/
// 0x83948BE8
bool ICEAuthor::CopyKeyElements()
{
    int channel = TheICEManager.GetChannelManager()->GetCurrentChannelID();
    const ICEChannelDescription &desc = ICEChannelDescriptions[channel];
    int numKeyElements = desc.NumKeyElements;

    for (int i = 0; i < numKeyElements; ++i)
    {
        int elementID = desc.KeyElements[i];
        if (TheICEElementManager.GetElementValueByID(elementID)->GetMask() && !CopyKeyElement(elementID))
            return false;
    }
    return true;
}

/**
  \brief Pastes the masked key elements of the current channel from the copy buffer into the
         selected key.
  \return  false when an element could not be pasted.
*/
// 0x83948C90
bool ICEAuthor::PasteKeyElements()
{
    int channel = TheICEManager.GetChannelManager()->GetCurrentChannelID();
    const ICEChannelDescription &desc = ICEChannelDescriptions[channel];
    int numKeyElements = desc.NumKeyElements;

    for (int i = 0; i < numKeyElements; ++i)
    {
        int elementID = desc.KeyElements[i];
        if (TheICEElementManager.GetElementValueByID(elementID)->GetMask() && !PasteKeyElement(elementID))
            return false;
    }
    return true;
}

/**
  \brief Parameter change per frame of shuttling: the zoomed range over the take length.
*/
// 0x83944600
float ICEAuthor::GetShuttleSpeed()
{
    float *limits = (mState == eICE_STATE_ASSEMBLY_MARK) ? mAssemblyTakeParamLimits : mParamLimits;

    if (mTake.GetLength() > 0.0f)
        return (limits[1] - limits[0]) / mTake.GetLength();
    return 1.0f;
}

/**
  \brief Moves the active scene (of a scene-based context, not while playing) to a time.
  \param time  Scene time.
*/
// 0x83944658
void ICEAuthor::SetSceneTime(float time)
{
    if (TheICEContextManager.GetContextByIndex(mContextIndex)->GetSceneBased() && mState != eICE_STATE_PLAYING_ANIMATION)
    {
        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene != NULL)
        {
            scene->SetTime(time);
            TheICEManager.GetChannelManager()->OnSceneSetTime(time);
        }
    }
}

/**
  \brief The transformation from a space to the world: player space is the avatar's (or, for no
         avatar, the camera anchor's) position and orientation, hybrid space only its position,
         scene space the active scene's transform; world space is the identity.
  \param transMat  Receives the matrix.
  \param space     The space (eICESpace).
  \param avatar    Avatar number (above the element's minimum: avatar - 1 is the scene avatar index).
*/
// 0x83944700
void ICEAuthor::GetSpaceTransformationMatrix(ICE::Matrix4 *transMat, unsigned char space, unsigned char avatar)
{
    ICE::Matrix4 transformMat;
    ICE::Identity(&transformMat);

    switch (space)
    {
        case eICE_PLAYER_SPACE:
            if (avatar > TheICEElementManager.GetElementDescByID(eICE_INTERVAL_AVATAR_EYE)->GetMinUnsignedInt())
            {
                bool lockToRenderObject = mTake.GetValueInt(eICE_INTERVAL_PLAYER_SPACE_LOCK_TO_RENDER_OBJECT) != 0;
                ICE::Copy(&transformMat, TheICESceneManager->GetAvatarOrientation(avatar - 1, lockToRenderObject),
                          TheICESceneManager->GetAvatarPosition(avatar - 1, lockToRenderObject));
            }
            else if (TheICEManager.GetCameraMover() != NULL)
            {
                const ICECameraAnchor *anchor = TheICEManager.GetCameraMover()->GetAnchor();
                if (anchor != NULL)
                    ICE::Copy(&transformMat, anchor->GetOrientation(), anchor->GetPosition());
            }
            break;

        case eICE_HYBRID_SPACE:
            if (avatar > TheICEElementManager.GetElementDescByID(eICE_INTERVAL_AVATAR_EYE)->GetMinUnsignedInt())
            {
                bool lockToRenderObject = mTake.GetValueInt(eICE_INTERVAL_PLAYER_SPACE_LOCK_TO_RENDER_OBJECT) != 0;
                ICE::Copy(&transformMat.v3, TheICESceneManager->GetAvatarPosition(avatar - 1, lockToRenderObject), 1.0f);
            }
            else if (TheICEManager.GetCameraMover() != NULL)
            {
                const ICECameraAnchor *anchor = TheICEManager.GetCameraMover()->GetAnchor();
                if (anchor != NULL)
                    ICE::Copy(&transformMat.v3, anchor->GetPosition(), 1.0f);
            }
            break;

        case eICE_SCENE_SPACE:
        {
            ICEScene *scene = TheICESceneManager->GetActiveScene();
            if (scene != NULL)
                ICE::Copy(&transformMat, &scene->GetOrientation(), &scene->GetPosition());
            break;
        }
    }

    ICE::Copy(transMat, &transformMat);
}

/**
  \brief The transformation from the world to a space (the inverse of GetSpaceTransformationMatrix).
*/
// 0x83944A10
void ICEAuthor::GetWorldTransformationMatrix(ICE::Matrix4 *transMat, unsigned char space, unsigned char avatar)
{
    ICE::Matrix4 transformMat;
    ICE::Identity(&transformMat);
    GetSpaceTransformationMatrix(&transformMat, space, avatar);
    ICE::InvertTransformationMatrix(&transformMat, &transformMat);
    ICE::Copy(transMat, &transformMat);
}

/**
  \brief The rotation from the world to a space's orientation (player or scene space; identity for
         the others).
*/
// 0x83944B20
void ICEAuthor::GetWorldOrientationMatrix(ICE::Matrix4 *orientMat, unsigned char space, unsigned char avatar)
{
    ICE::Matrix4 orientationMat;
    ICE::Identity(&orientationMat);

    switch (space)
    {
        case eICE_PLAYER_SPACE:
            if (avatar > TheICEElementManager.GetElementDescByID(eICE_INTERVAL_AVATAR_EYE)->GetMinUnsignedInt())
            {
                bool lockToRenderObject = mTake.GetValueInt(eICE_INTERVAL_PLAYER_SPACE_LOCK_TO_RENDER_OBJECT) != 0;
                ICE::TransposeMatrix(&orientationMat, TheICESceneManager->GetAvatarOrientation(avatar - 1, lockToRenderObject));
            }
            else if (TheICEManager.GetCameraMover() != NULL)
            {
                const ICECameraAnchor *anchor = TheICEManager.GetCameraMover()->GetAnchor();
                if (anchor != NULL)
                    ICE::TransposeMatrix(&orientationMat, anchor->GetOrientation());
            }
            break;

        case eICE_SCENE_SPACE:
        {
            ICEScene *scene = TheICESceneManager->GetActiveScene();
            if (scene != NULL)
                ICE::TransposeMatrix(&orientationMat, &scene->GetOrientation());
            break;
        }
    }

    ICE::Copy(orientMat, &orientationMat);
}

/**
  \brief Transforms a point from one space to another through the world, with the scene's
         animation elevation fix-up applied leaving and removed entering scene space.
*/
// 0x83944CF0
void ICEAuthor::TransformSpace(ICE::Vector3 *toTransformed, unsigned char fromSpace, unsigned char fromAvatar, unsigned char toSpace, unsigned char toAvatar)
{
    ICE::Matrix4 transMat;
    ICE::Identity(&transMat);

    if (fromSpace == eICE_SCENE_SPACE)
        TheICEManager.FixAnimElevation(toTransformed);
    GetSpaceTransformationMatrix(&transMat, fromSpace, fromAvatar);
    ICE::MulMatrix(toTransformed, &transMat, toTransformed);

    GetWorldTransformationMatrix(&transMat, toSpace, toAvatar);
    if (toSpace == eICE_SCENE_SPACE)
        toTransformed->z -= TheICEManager.GetAnimElevationFixup(toTransformed);
    ICE::MulMatrix(toTransformed, &transMat, toTransformed);
}

/**
  \brief Moves the eye positions of an interval's two keys into another space (and avatar), so the
         camera path stays where it was.
*/
// 0x83948D38
void ICEAuthor::SwitchEyeSpace(unsigned short intervalIndex, unsigned char toSpace, unsigned char toAvatar)
{
    unsigned char fromSpace = GetEyeSpace(intervalIndex);
    unsigned char fromAvatar = mTake.GetValueInt(eICE_INTERVAL_AVATAR_EYE, intervalIndex);
    if (fromSpace == toSpace && fromAvatar == toAvatar)
        return;

    int startKey = GetIntervalKey(intervalIndex);
    int endKey = startKey + 1;
    float startX = GetValueFloat(eICE_KEY_EYE_X, startKey);
    float startY = GetValueFloat(eICE_KEY_EYE_Y, startKey);
    float startZ = GetValueFloat(eICE_KEY_EYE_Z, startKey);
    ICE::Vector3 vEyeStart(startX, startY, startZ);
    float endX = GetValueFloat(eICE_KEY_EYE_X, endKey);
    float endY = GetValueFloat(eICE_KEY_EYE_Y, endKey);
    float endZ = GetValueFloat(eICE_KEY_EYE_Z, endKey);
    ICE::Vector3 vEyeEnd(endX, endY, endZ);

    TransformSpace(&vEyeStart, fromSpace, fromAvatar, toSpace, toAvatar);
    TransformSpace(&vEyeEnd, fromSpace, fromAvatar, toSpace, toAvatar);

    SetValueFloat(eICE_KEY_EYE_X, startKey, vEyeStart.x);
    SetValueFloat(eICE_KEY_EYE_Y, startKey, vEyeStart.y);
    SetValueFloat(eICE_KEY_EYE_Z, startKey, vEyeStart.z);
    SetValueFloat(eICE_KEY_EYE_X, endKey, vEyeEnd.x);
    SetValueFloat(eICE_KEY_EYE_Y, endKey, vEyeEnd.y);
    SetValueFloat(eICE_KEY_EYE_Z, endKey, vEyeEnd.z);
}

/**
  \brief Moves the look-at positions of an interval's two keys into another space (and avatar).
*/
// 0x83948F68
void ICEAuthor::SwitchLookSpace(unsigned short intervalIndex, unsigned char toSpace, unsigned char toAvatar)
{
    unsigned char fromSpace = GetLookSpace(intervalIndex);
    unsigned char fromAvatar = mTake.GetValueInt(eICE_INTERVAL_AVATAR_LOOK, intervalIndex);
    if (fromSpace == toSpace && fromAvatar == toAvatar)
        return;

    int startKey = GetIntervalKey(intervalIndex);
    int endKey = startKey + 1;
    float startX = GetValueFloat(eICE_KEY_LOOK_X, startKey);
    float startY = GetValueFloat(eICE_KEY_LOOK_Y, startKey);
    float startZ = GetValueFloat(eICE_KEY_LOOK_Z, startKey);
    ICE::Vector3 vLookStart(startX, startY, startZ);
    float endX = GetValueFloat(eICE_KEY_LOOK_X, endKey);
    float endY = GetValueFloat(eICE_KEY_LOOK_Y, endKey);
    float endZ = GetValueFloat(eICE_KEY_LOOK_Z, endKey);
    ICE::Vector3 vLookEnd(endX, endY, endZ);

    TransformSpace(&vLookStart, fromSpace, fromAvatar, toSpace, toAvatar);
    TransformSpace(&vLookEnd, fromSpace, fromAvatar, toSpace, toAvatar);

    SetValueFloat(eICE_KEY_LOOK_X, startKey, vLookStart.x);
    SetValueFloat(eICE_KEY_LOOK_Y, startKey, vLookStart.y);
    SetValueFloat(eICE_KEY_LOOK_Z, startKey, vLookStart.z);
    SetValueFloat(eICE_KEY_LOOK_X, endKey, vLookEnd.x);
    SetValueFloat(eICE_KEY_LOOK_Y, endKey, vLookEnd.y);
    SetValueFloat(eICE_KEY_LOOK_Z, endKey, vLookEnd.z);
}

/**
  \brief Advances take playback: follows the active scene's time (resuming it if paused) or,
         without a scene, real time scaled by the camera's simulation speed. At the end of the
         zoomed range playback stops and rewinds to its start.
  \param realTimeElapsed  Elapsed real time.
  \return                 false when playback stopped.
*/
// 0x83944DF8
bool ICEAuthor::AdvanceAnimation(float realTimeElapsed)
{
    ICEScene *scene = TheICESceneManager->GetActiveScene();

    float simTime = 1.0f;
    if (TheICEManager.GetCameraMover() != NULL)
        simTime = TheICEManager.GetCameraMover()->GetSimTime();

    if (scene != NULL)
    {
        if (!scene->IsPlaying())
            scene->UnPause();
        if (mTake.GetLength() > 0.0f)
            mTake.SetParameter(scene->GetTimeElapsed() / mTake.GetLength(), false, false);
    }
    else if (mTake.GetLength() > 0.0f)
    {
        mTake.SetParameter(simTime / mTake.GetLength() * realTimeElapsed + mTake.GetParameter(), false, false);
    }

    // Real-time frames played: the parameter's progress in take frames at the simulation speed.
    float takeLength = mTake.GetLength();
    float param = mTake.GetParameter();
    mRealTimeFrame = ((param - mRealTimeParam) * takeLength) / simTime + mRealTimeFrame;
    mRealTimeParam = param;

    // At the end of the zoomed range: stop and rewind to its start.
    if (mTake.GetParameter() >= mParamLimits[1])
    {
        TheICERenderer->PlaybackStop(mTake.GetLength() * mTake.GetParameter());
        mTake.SetParameter(mParamLimits[0], false, false);
        mRealTimeParam = mTake.GetParameter();
        if (scene != NULL && scene->IsPlaying())
            scene->Pause();
        TheICEWorldManager->Reset();
        return false;
    }

    return true;
}

/**
  \brief Advances assembly playback. In an interval that plays a sub-take the parameter follows the
         scene's time through the sub-take (from the interval's take start); otherwise it moves at
         the shuttle speed. A change of parameter moves the scene (sub-takes), resets the world
         effects and tells the camera mover. At the end of the zoomed range playback stops.
  \param realTimeFramesElapsed  Elapsed real time in frames.
  \return                       false when playback stopped or the assembly has no intervals.
*/
// 0x83945020
bool ICEAuthor::AdvanceAssemblyAnimation(float realTimeFramesElapsed)
{
    if (mTake.GetNumIntervals(eICE_CHANNEL_ASSEMBLY) == 0)
        return false;

    float param = mTake.GetParameter();
    ICEScene *scene = TheICESceneManager->GetActiveScene();
    ICECameraMover *cameraMover = TheICEManager.GetCameraMover();

    float simTime = 1.0f;
    if (cameraMover != NULL)
        simTime = cameraMover->GetSimTime();

    if (scene != NULL)
    {
        if (!scene->IsPlaying())
            scene->UnPause();

        if (mTake.GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE) != 0)
        {
            // Follow the scene: its time through the sub-take, from the interval's take start.
            float subTakeParam = scene->GetTimeElapsed() / mTake.GetSubTakeLength() - mTake.GetValueFloat(eICE_INTERVAL_TAKE_START);
            float intervalStart = GetIntervalStart(mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY));
            if (mTake.SetParameter(ICE::Clamp(GetSubAssemRatio() * subTakeParam + intervalStart, 0.0f, 1.0f), false, false))
            {
                SetSceneTime(mTake.GetSubTakeLength() * mTake.GetSubParameter());
                TheICEWorldManager->ResetEffects();
                if (cameraMover != NULL)
                    cameraMover->OnTakeChange();
            }
        }
        else if (mTake.SetParameter(GetShuttleSpeed() * realTimeFramesElapsed + param, false, false))
        {
            if (mTake.GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE) != 0)
            {
                SetSceneTime(mTake.GetSubTakeLength() * mTake.GetSubParameter());
                TheICEWorldManager->ResetEffects();
                if (cameraMover != NULL)
                    cameraMover->OnTakeChange();
            }
        }
    }
    else if (mTake.SetParameter(GetShuttleSpeed() * realTimeFramesElapsed + param, false, false))
    {
        TheICEWorldManager->ResetEffects();
        if (cameraMover != NULL)
            cameraMover->OnTakeChange();
    }

    // Real-time frames played: the parameter's progress in take frames at the simulation speed.
    float takeLength = mTake.GetLength();
    float newParam = mTake.GetParameter();
    mRealTimeFrame = ((newParam - mRealTimeParam) * takeLength) / simTime + mRealTimeFrame;
    mRealTimeParam = newParam;

    // At the end of the zoomed range: stop and rewind to its start.
    if (mTake.GetParameter() >= mParamLimits[1])
    {
        TheICERenderer->PlaybackStop(mTake.GetLength() * mTake.GetParameter());
        mTake.SetParameter(mParamLimits[0], false, false);
        mRealTimeParam = mTake.GetParameter();
        if (scene != NULL && scene->IsPlaying())
            scene->Pause();
        TheICEWorldManager->Reset();
        return false;
    }

    return true;
}

/**
  \brief Inserts an assembly segment that plays the selected take: assembly keys at the current
         parameter and markedLength after it (an existing key is used where one is already there),
         soft keys between them removed, and the first key's interval set to the sub-take starting
         at markInParam.
  \param markInParam   Start parameter within the sub-take.
  \param markedLength  Length of the segment (parameter units).
  \return              false when the segment does not fit.
*/
// 0x83949198
bool ICEAuthor::InsertTakeSegment(float markInParam, float markedLength)
{
    float param = mTake.GetParameter();
    if (param == 1.0f)
        return false;
    if (markInParam < 0.0f)
        return false;

    float markOutParam = param + markedLength;
    if (markOutParam >= 1.0f || markedLength <= 0.0f)
        return false;

    // Where a key is already there (the insert fails), the nearer end of the current interval.
    unsigned short startInterval;
    if (mTake.Insert(eICE_CHANNEL_ASSEMBLY, false))
    {
        startInterval = mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY) + 1;
    }
    else
    {
        unsigned short interval = mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY);
        if (ICE::Abs(param - mTake.GetIntervalStart(eICE_CHANNEL_ASSEMBLY, interval))
            <= ICE::Abs(param - mTake.GetIntervalEnd(eICE_CHANNEL_ASSEMBLY, interval)))
            startInterval = mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY);
        else
            startInterval = mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY) + 1;
    }
    int startKey = mTake.GetIntervalKey(eICE_CHANNEL_ASSEMBLY, startInterval);

    mTake.SetParameter(markOutParam, false, false);

    unsigned short endInterval;
    if (mTake.Insert(eICE_CHANNEL_ASSEMBLY, false))
    {
        endInterval = mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY) + 1;
    }
    else
    {
        unsigned short interval = mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY);
        if (ICE::Abs(param - mTake.GetIntervalStart(eICE_CHANNEL_ASSEMBLY, interval))
            <= ICE::Abs(param - mTake.GetIntervalEnd(eICE_CHANNEL_ASSEMBLY, interval)))
            endInterval = mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY);
        else
            endInterval = mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY) + 1;
    }
    unsigned short endKey = mTake.GetIntervalKey(eICE_CHANNEL_ASSEMBLY, endInterval);

    if (endKey - startKey > 1)
        mTake.DeleteAssemblySoftKeys(startKey, endKey);

    JumpToPreviousKey();
    mTake.SetValue(eICE_INTERVAL_TAKE_START, startKey, ICEValue(markInParam));
    mTake.SetValue(eICE_INTERVAL_TAKE_NUMBER, startKey, ICEValue(mAssemblyTakeNum));
    mTake.SetValue(eICE_INTERVAL_CONTAINS_SUBTAKE, startKey, ICEValue(1));
    mTake.SetParameter(param, true, false);
    return true;
}

/**
  \brief Removes the sub-take of the current assembly interval: not allowed while the parameter
         sits on a key of the interval or its neighbours. The interval stops playing a sub-take
         when a neighbour plays one; the keys it shares with neighbours that play none are deleted.
  \return  false when the parameter is on a key.
*/
// 0x839493C8
bool ICEAuthor::DeleteTakeSegment()
{
    int interval = mTake.GetCurrentInterval(eICE_CHANNEL_ASSEMBLY);
    float param = mTake.GetParameter();

    unsigned short firstInterval = (interval > 0) ? interval - 1 : 0;
    int lastInterval = interval + 1;
    if (interval >= mTake.GetNumIntervals(eICE_CHANNEL_ASSEMBLY) - 1)
        lastInterval = mTake.GetNumIntervals(eICE_CHANNEL_ASSEMBLY) - 1;

    for (unsigned short i = firstInterval; i <= lastInterval; ++i)
    {
        float keyParam = mTake.GetIntervalStart(eICE_CHANNEL_ASSEMBLY, i);
        if (param == ICE::Clamp(param, keyParam - ICE::ICE_SMALL_FLOAT, keyParam + ICE::ICE_SMALL_FLOAT))
            return false;
    }

    bool previousHasSubTake = true;
    bool nextHasSubTake = true;
    if (interval > 0)
        previousHasSubTake = (mTake.GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE, interval - 1) > 0) ? true : false;
    if (interval < mTake.GetNumIntervals(eICE_CHANNEL_ASSEMBLY) - 1)
        nextHasSubTake = (mTake.GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE, interval + 1) > 0) ? true : false;

    if (previousHasSubTake || nextHasSubTake)
        mTake.SetValue(eICE_INTERVAL_CONTAINS_SUBTAKE, interval, ICEValue(0));

    if (mTake.GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE) != 0)
    {
        JumpToPreviousKey();
        if (!previousHasSubTake)
            Delete();
        JumpToNextKey();
        if (!nextHasSubTake)
            Delete();
        mTake.SetParameter(param, false, false);
    }

    return true;
}

/**
  \brief Changes the take length by a number of seconds (at least one frame's worth of length,
         1.0), moving every key (except the assembly's) so that it keeps its time.
  \param change  Change in seconds.
  \return        false when change is 0.
*/
// 0x83945388
bool ICEAuthor::ChangeTakeLength(float change)
{
    if (change == 0.0f)
        return false;

    float newLength = change * ICE::ICE_FPS + mTake.GetLength();
    if (newLength < 1.0f)
        newLength = 1.0f;

    for (int channel = 0; channel < eICE_NUM_CHANNELS; ++channel)
    {
        if (channel == eICE_CHANNEL_ASSEMBLY)
            continue;

        int numIntervals = mTake.GetNumIntervals(channel);
        for (int interval = 1; interval < numIntervals; ++interval)
        {
            float intervalParam = mTake.GetIntervalStart(channel, interval);
            mTake.MoveParameter(channel, interval, 0, (mTake.GetLength() * intervalParam) * (1.0f / newLength) - intervalParam);
        }
    }

    mTake.SetLength(newLength);
    return true;
}

/**
  \brief ChangeTakeLength for an assembly: only the assembly channel's keys keep their time.
*/
// 0x83945490
bool ICEAuthor::ChangeAssemTakeLength(float change)
{
    if (change == 0.0f)
        return false;

    float newLength = change * ICE::ICE_FPS + mTake.GetLength();
    if (newLength < 1.0f)
        newLength = 1.0f;

    int numIntervals = mTake.GetNumIntervals(eICE_CHANNEL_ASSEMBLY);
    for (int interval = 1; interval < numIntervals; ++interval)
    {
        float intervalParam = mTake.GetIntervalStart(eICE_CHANNEL_ASSEMBLY, interval);
        mTake.MoveParameter(eICE_CHANNEL_ASSEMBLY, interval, 0, (mTake.GetLength() * intervalParam) * (1.0f / newLength) - intervalParam);
    }

    mTake.SetLength(newLength);
    return true;
}

/**
  \brief Sets a take's length, scaling the parameters of its keys (except the assembly's) so that
         they keep their time.
*/
// 0x83945588
void ICEAuthor::ScaleTakeLength(ICETake *take, float newLength)
{
    if (take == NULL)
        return;

    float scale = take->GetLength() / newLength;
    for (int channel = 0; channel < eICE_NUM_CHANNELS; ++channel)
    {
        if (channel == eICE_CHANNEL_ASSEMBLY)
            continue;

        int numIntervals = take->GetNumIntervals(channel);
        for (int interval = 1; interval < numIntervals; ++interval)
            take->ScaleParameter(channel, interval, 0, scale, false);
    }

    take->SetLength(newLength);
}

/**
  \brief Scales the sub-take start of every assembly interval for a sub-take length change.
*/
// 0x83949598
void ICEAuthor::ScaleTakeLengthInAssembly(ICETake *take, float newLength)
{
    if (take == NULL)
        return;

    float scale = take->GetSubTakeLength() / newLength;
    int numIntervals = take->GetNumIntervals(eICE_CHANNEL_ASSEMBLY);
    for (int interval = 0; interval < numIntervals; ++interval)
        take->SetValue(eICE_INTERVAL_TAKE_START, interval, ICEValue(take->GetValueFloat(eICE_INTERVAL_TAKE_START, interval) * scale));
}

/**
  \brief Sets the length of every take (and the sub-take starts of every assembly) of the current
         group.
*/
// 0x83949630
void ICEAuthor::ScaleCameraGroupLength(float newLength)
{
    ICEGroup *group = GetCurrentGroup();
    if (group == NULL)
        return;

    int numAssemblies = group->GetNumAssemblyTakes();
    for (int i = 0; i < numAssemblies; ++i)
    {
        ICETakeData *assemblyData = group->GetAssembly(i);
        if (assemblyData != NULL)
        {
            ICETake take;
            take.SetDataPointers(assemblyData, false);
            take.SetParameter(0.0f, true, false);
            ScaleTakeLengthInAssembly(&take, newLength);
        }
    }

    int numTakes = group->GetNumTakes();
    for (int i = 0; i < numTakes; ++i)
    {
        ICETakeData *takeData = group->GetTake(i);
        if (takeData != NULL)
        {
            ICETake take;
            take.SetDataPointers(takeData, false);
            take.SetParameter(0.0f, true, false);
            ScaleTakeLength(&take, newLength);
        }
    }
}
