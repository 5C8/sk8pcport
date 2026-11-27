// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptInputIntegration: the button map and exclusivity groups of the front end's Apt input, and the
/// input state stack of active controllers.

#include "aptinputintegration.h"

#include "apt.h"
#include "input/inputman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "rw/math/vpu/detail/xbox2/scalar_operation_platform_inline.h"

// The #line directives put each assert on the line the binary passes as __LINE__.

/// A right stick axis must move further than this to count as moved.
static const float kAptRStickDeadZone = 0.00100000005f;

namespace Sk8 {

// Sk8::Input::kNumInputs, the number of game controllers, is declared in input/inputman.h.



namespace FE {

/// Number of entries in AptInputIntegration::mPlatformButtonMap.
enum { kNumPlatformButtons = sizeof(AptInputIntegration::mPlatformButtonMap) / sizeof(AptInputIntegration::mPlatformButtonMap[0]) };

/// PopInputState's choice of the longer pop delay (8 updates instead of 3): constant false in this build (the
/// original condition is unknown; the binary only jumps over the longer delay).
enum { kUseLongPopInputDelay = 0 };

/// Delay (updates) and controller linking of each exclusivity group.
const tExclusivityInfo AptInputIntegration::mExclusivityGroupsDelay[2] = { { 2, eExclusivityController_Linked }, { 5, eExclusivityController_Inpedendant } };
/// Whether buttons of one exclusivity group block each other.
bool AptInputIntegration::mEnforceMutualExclusiveParam = true;

/// The game input states Apt reads: Apt button, state and exclusivity group of each.
tAptInputMap AptInputIntegration::mPlatformButtonMap[56] = {
    { Sk8::Input::kIS_AptStart, "AptStart", AptInputType_PadStart, AptInputState_Pressed, eExclusivityGroups_Buttons },
    { Sk8::Input::kIS_AptSelect, "AptSelect", AptInputType_PadSelect, AptInputState_Pressed, eExclusivityGroups_Buttons },
    { Sk8::Input::kIS_AptNext, "AptNext", AptInputType_PadCross, AptInputState_Pressed, eExclusivityGroups_Buttons },
    { Sk8::Input::kIS_AptPrevious, "AptPrevious", AptInputType_PadCircle, AptInputState_Pressed, eExclusivityGroups_Buttons },
    { Sk8::Input::kIS_AptOption, "AptOption", AptInputType_PadSquare, AptInputState_Pressed, eExclusivityGroups_Buttons },
    { Sk8::Input::kIS_AptMisc, "AptMisc", AptInputType_PadTriangle, AptInputState_Pressed, eExclusivityGroups_Buttons },
    { Sk8::Input::kIS_AptRShift1, "AptRShift1", AptInputType_PadR2, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRShift2, "AptRShift2", AptInputType_PadR2, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRShift3, "AptRShift3", AptInputType_PadR3, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLShift1, "AptLShift1", AptInputType_PadL2, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLShift2, "AptLShift2", AptInputType_PadL2, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLShift3, "AptLShift3", AptInputType_PadL3, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptUp, "AptUp", AptInputType_Up, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDown, "AptDown", AptInputType_Down, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLeft, "AptLeft", AptInputType_Left, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRight, "AptRight", AptInputType_Right, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDUp, "AptDUp", AptInputType_Up, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDDown, "AptDDown", AptInputType_Down, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDLeft, "AptDLeft", AptInputType_Left, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDRight, "AptDRight", AptInputType_Right, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRStickUp, "AptRStickUp", AptInputType_Up, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRStickDown, "AptRStickDown", AptInputType_Down, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRStickLeft, "AptRStickLeft", AptInputType_Left, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRStickRight, "AptRStickRight", AptInputType_Right, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLStickUp, "AptLStickUp", AptInputType_Up, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLStickDown, "AptLStickDown", AptInputType_Down, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLStickLeft, "AptLStickLeft", AptInputType_Left, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLStickRight, "AptLStickRight", AptInputType_Right, AptInputState_Pressed, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptUpReleased, "AptUpReleased", AptInputType_Up, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDownReleased, "AptDownReleased", AptInputType_Down, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLeftReleased, "AptLeftReleased", AptInputType_Left, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRightReleased, "AptRightReleased", AptInputType_Right, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDUpReleased, "AptDUpReleased", AptInputType_Up, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDDownReleased, "AptDDownReleased", AptInputType_Down, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDLeftReleased, "AptDLeftReleased", AptInputType_Left, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptDRightReleased, "AptDRightReleased", AptInputType_Right, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLStickUReleased, "AptLStickUReleased", AptInputType_Up, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLStickDReleased, "AptLStickDReleased", AptInputType_Down, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLStickLReleased, "AptLStickLReleased", AptInputType_Left, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLStickRReleased, "AptLStickRReleased", AptInputType_Right, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRStickUReleased, "AptRStickUReleased", AptInputType_Up, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRStickDReleased, "AptRStickDReleased", AptInputType_Down, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRStickLReleased, "AptRStickLReleased", AptInputType_Left, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRStickRReleased, "AptRStickRReleased", AptInputType_Right, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptStartReleased, "AptStartReleased", AptInputType_PadStart, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptSelectReleased, "AptSelectReleased", AptInputType_PadSelect, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptNextReleased, "AptNextReleased", AptInputType_PadCross, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptPreviousReleased, "AptPreviousReleased", AptInputType_PadCircle, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptOptionReleased, "AptOptionReleased", AptInputType_PadSquare, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptMiscReleased, "AptMiscReleased", AptInputType_PadTriangle, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRShift1Released, "AptRShift1Released", AptInputType_PadR2, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRShift2Released, "AptRShift2Released", AptInputType_PadR2, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptRShift3Released, "AptRShift3Released", AptInputType_PadR3, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLShift1Released, "AptLShift1Released", AptInputType_PadL2, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLShift2Released, "AptLShift2Released", AptInputType_PadL2, AptInputState_Released, eExclusivityGroups_Count },
    { Sk8::Input::kIS_AptLShift3Released, "AptLShift3Released", AptInputType_PadL3, AptInputState_Released, eExclusivityGroups_Count }
};

/**
  \brief Clears the issue counters and the last right stick values, then activates the controllers (Reset).
*/
// 0x837B5AE8
AptInputIntegration::AptInputIntegration()
    : mCurDepth(0), mPopInputDelay(-1)
{
    for (int i = 0; i < kNumPlatformButtons; i++)
    {
        for (int j = 0; j < Sk8::Input::kNumInputs; j++)
        {
            mUpdatesSinceIssue[i][j] = 0;
        }
    }

    for (int j = 0; j < Sk8::Input::kNumInputs; j++)
    {
        mLastRStickX[j] = 0.0f;
        mLastRStickY[j] = 0.0f;
    }

    Reset();
}

// 0x837B5C18
AptInputIntegration::~AptInputIntegration()
{
}

/**
  \brief Back to input depth 0, with the active controllers of every depth set from the locked controllers.
*/
// 0x837B5C30
void AptInputIntegration::Reset()
{
    // The controllers the front end is locked to (-1: none); with a lock only those controllers are active.
    int lockedController0 = 0;
    int lockedController1 = 1;

    for (int j = 0; j < kInputStackDepth; j++)
    {
        for (int i = 0; i < Sk8::Input::kNumInputs; i++)
        {
            mActiveController[j][i] = true;

            if (lockedController0 >= 0 || lockedController1 >= 0)
            {
                mActiveController[j][i] = (i == lockedController0 || i == lockedController1);
            }
        }
    }

    mCurDepth = 0;
}

/**
  \brief Ages the buttons issued earlier, then (unless a pop delay is running) issues the pressed buttons of the
         active controllers of the current depth and records their moved right sticks.
*/
// 0x837B5D38
void AptInputIntegration::Update()
{
    // Per exclusivity group and controller: a button of the group was issued too recently for another one.
    bool addedMutuallyExclusiveValue[eExclusivityGroups_Count][Sk8::Input::kNumInputs];

    for (int i = 0; i < eExclusivityGroups_Count; i++)
    {
        for (int j = 0; j < Sk8::Input::kNumInputs; j++)
        {
            addedMutuallyExclusiveValue[i][j] = false;
        }
    }

    // mUpdatesSinceIssue counts the updates since a button was issued (0: not issued); its group stays blocked
    // until the count passes the group's delay.
    for (int i = 0; i < kNumPlatformButtons; i++)
    {
        eExclusivityGroups group = mPlatformButtonMap[i].exclusiveGroup;
        for (int j = 0; j < Sk8::Input::kNumInputs; j++)
        {
            if (mUpdatesSinceIssue[i][j] != 0)
            {
                mUpdatesSinceIssue[i][j]++;
                if (group < eExclusivityGroups_Count)
                {
                    if (mExclusivityGroupsDelay[group].Type == eExclusivityController_Linked)
                    {
                        // A linked group blocks every controller.
                        for (int k = 0; k < Sk8::Input::kNumInputs; k++)
                        {
                            addedMutuallyExclusiveValue[group][k] = true;
                        }
                    }
                    else
                    {
                        addedMutuallyExclusiveValue[group][j] = true;
                    }
                }
            }

            if (group < eExclusivityGroups_Count && mUpdatesSinceIssue[i][j] > mExclusivityGroupsDelay[group].Delay)
            {
                mUpdatesSinceIssue[i][j] = 0;
            }
        }
    }

    // After PopInputState the input is ignored for mPopInputDelay updates.
    if (mPopInputDelay-- >= 0)
    {
        return;
    }
    mPopInputDelay = -1;

    for (int j = 0; j < Sk8::Input::kNumInputs; j++)
    {
        if (mActiveController[mCurDepth][j])
        {
            Sk8::Input::InputSK8 *pInput = Sk8::SK8App->GetSimInput(j);
            if (pInput->IsActive())
            {
                for (int i = 0; i < kNumPlatformButtons; i++)
                {
                    eExclusivityGroups group = mPlatformButtonMap[i].exclusiveGroup;
#line 154
                    XCORE_ASSERT(group <= eExclusivityGroups_Count);

                    if (pInput->GetState(mPlatformButtonMap[i].inputState))
                    {
                        if (!mEnforceMutualExclusiveParam || group == eExclusivityGroups_Count || !addedMutuallyExclusiveValue[group][j])
                        {
                            if (group < eExclusivityGroups_Count)
                            {
                                if (mExclusivityGroupsDelay[group].Type == eExclusivityController_Linked)
                                {
                                    for (int k = 0; k < Sk8::Input::kNumInputs; k++)
                                    {
                                        addedMutuallyExclusiveValue[group][k] = true;
                                    }
                                }
                                else
                                {
                                    addedMutuallyExclusiveValue[group][j] = true;
                                }
                            }

                            mUpdatesSinceIssue[i][j] = 1;
                        }
                    }
                }

                float y = pInput->getAptRStickYValue();
                float x = pInput->getAptRStickXValue();

                if (rw::math::vpu::Abs(y) > kAptRStickDeadZone || rw::math::vpu::Abs(x) > kAptRStickDeadZone)
                {
                    mLastRStickY[j] = y;
                    mLastRStickX[j] = x;

                    // Filled in but never passed to Apt in this build.
                    AptAnalogStickInfo analogInfo;
                    analogInfo.fXAxisValue = x;
                    analogInfo.fYAxisValue = y;
                    analogInfo.nController = static_cast<unsigned char>(j);
                    analogInfo.nSide = AptInputType_RightAnalogStick;
                }
            }
        }
    }
}

/**
  \brief Sets whether a controller is active at the current input depth.
  \param controller  The controller, or -1 for all of them (then Apt's queued input is dropped too).
  \param status      true to activate it.
*/
// 0x837B6278
void AptInputIntegration::SetActiveStatus(int controller, bool status)
{
    if (controller == -1)
    {
        for (int i = 0; i < Sk8::Input::kNumInputs; i++)
        {
            mActiveController[mCurDepth][i] = status;
        }

        AptFlushInputQueue();
    }
    else
    {
#line 222
        XCORE_ASSERT(controller < Sk8::Input::kNumInputs);
        mActiveController[mCurDepth][controller] = status;
    }
}

/**
  \brief Opens a new input depth with every controller inactive.
  \return  The new depth (the handle for PopInputState).
*/
// 0x837B6350
int AptInputIntegration::PushInputState()
{
#line 230
    XCORE_ASSERT_MSG(mCurDepth < kInputStackDepth - 1, "Input states has overflow stack size of %d", kInputStackDepth);


    mCurDepth++;
    SetActiveStatus(-1, false);

    return mCurDepth;
}

/**
  \brief Closes an input depth: the depths above handle move down one, and the input is ignored for a few updates.
  \param handle  The depth PushInputState returned.
*/
// 0x837B63E0
void AptInputIntegration::PopInputState(int handle)
{
#line 242
    XCORE_ASSERT_MSG(mCurDepth > 0, "Too Many PopInputStates have occured");
    XCORE_ASSERT(handle < kInputStackDepth);

    if (handle >= 0 && handle < mCurDepth)
    {
        for (int i = handle; i < kInputStackDepth - 1; i++)
        {
            for (int j = 0; j < Sk8::Input::kNumInputs; j++)
            {
                mActiveController[i][j] = mActiveController[i + 1][j];
            }
        }
    }

    mCurDepth--;

    // The binary jumps over the longer delay unconditionally: a condition that was constant false in this build.
    if (kUseLongPopInputDelay)
    {
        mPopInputDelay = 8;
    }
    else
    {
        mPopInputDelay = 3;
    }
}

} // namespace FE
} // namespace Sk8
