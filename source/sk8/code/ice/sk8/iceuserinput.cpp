// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICEInputHandler: the ICE editor's input handler of the game, which queues ICE actions from the presentation
/// input's IceAction* input states.

#include "iceuserinput.h"

#include "input/inputsk8.h"
#include "main/sk8appman.h"
#include "scaffold/core/input/inputpad.h"

namespace ICE {
namespace User {

/**
  \brief Creates the game's ICE input handler.
  \return  The handler, NULL when out of memory.
*/
// 0x82A7AB40
ICEInputHandler *GetInputHandler()
{
    return new User_ICEInputHandler;
}

} // namespace User
} // namespace ICE

/**
  \brief Creates the handler on the presentation input with all inputs released.
*/
// 0x82A7A8E8
User_ICEInputHandler::User_ICEInputHandler()
: mInput(NULL)
{
    Init();
}

/**
  \brief Destroys the handler (the input is the presentation's, not released here).
*/
// 0x82A7A600
User_ICEInputHandler::~User_ICEInputHandler()
{
    if (mInput != NULL)
        mInput = NULL;
}

/**
  \brief Reads every ICE action from the presentation input (while its pad is active) and queues the changes.
*/
// 0x82A7ABA0
void User_ICEInputHandler::UpdateInput()
{
    if (mInput != NULL && mInput->IsActive())
    {
        // Presses are queued only when they go down; held and analog values on every change (back to 0 too).
        ProcessInput(ICE::ICE_ACTION_SOUTH_PRESS, mInput->getIceActionSouthPressValue(), false);
        ProcessInput(ICE::ICE_ACTION_SOUTH, mInput->getIceActionSouthValue(), true);
        ProcessInput(ICE::ICE_ACTION_NORTH_PRESS, mInput->getIceActionNorthPressValue(), false);
        ProcessInput(ICE::ICE_ACTION_NORTH, mInput->getIceActionNorthValue(), true);
        ProcessInput(ICE::ICE_ACTION_EAST, mInput->getIceActionEastValue(), true);
        ProcessInput(ICE::ICE_ACTION_EAST_PRESS, mInput->getIceActionEastPressValue(), false);
        ProcessInput(ICE::ICE_ACTION_WEST, mInput->getIceActionWestValue(), true);
        ProcessInput(ICE::ICE_ACTION_WEST_PRESS, mInput->getIceActionWestPressValue(), false);
        ProcessInput(ICE::ICE_ACTION_DOWN, mInput->getIceActionDownValue(), true);
        ProcessInput(ICE::ICE_ACTION_DOWN_PRESS, mInput->getIceActionDownPressValue(), false);
        ProcessInput(ICE::ICE_ACTION_UP, mInput->getIceActionUpValue(), true);
        ProcessInput(ICE::ICE_ACTION_UP_PRESS, mInput->getIceActionUpPressValue(), false);
        ProcessInput(ICE::ICE_ACTION_LEFT, mInput->getIceActionLeftValue(), true);
        ProcessInput(ICE::ICE_ACTION_LEFT_PRESS, mInput->getIceActionLeftPressValue(), false);
        ProcessInput(ICE::ICE_ACTION_RIGHT, mInput->getIceActionRightValue(), true);
        ProcessInput(ICE::ICE_ACTION_RIGHT_PRESS, mInput->getIceActionRightPressValue(), false);
        ProcessInput(ICE::ICE_ACTION_L1, mInput->getIceActionL1Value(), true);
        ProcessInput(ICE::ICE_ACTION_L1_PRESS, mInput->getIceActionL1PressValue(), false);
        ProcessInput(ICE::ICE_ACTION_L2, mInput->getIceActionL2Value(), true);
        ProcessInput(ICE::ICE_ACTION_L2_PRESS, mInput->getIceActionL2PressValue(), false);
        ProcessInput(ICE::ICE_ACTION_L3, mInput->getIceActionL3Value(), true);
        ProcessInput(ICE::ICE_ACTION_L3_PRESS, mInput->getIceActionL3PressValue(), false);
        ProcessInput(ICE::ICE_ACTION_R1, mInput->getIceActionR1Value(), true);
        ProcessInput(ICE::ICE_ACTION_R1_PRESS, mInput->getIceActionR1PressValue(), false);
        ProcessInput(ICE::ICE_ACTION_R2, mInput->getIceActionR2Value(), true);
        ProcessInput(ICE::ICE_ACTION_R2_PRESS, mInput->getIceActionR2PressValue(), false);
        ProcessInput(ICE::ICE_ACTION_R3, mInput->getIceActionR3Value(), true);
        ProcessInput(ICE::ICE_ACTION_R3_RELEASE, mInput->getIceActionR3ReleaseValue(), false);
        ProcessInput(ICE::ICE_ACTION_LEFTSTICK_LEFT, mInput->getIceActionLeftStickLeftValue(), true);
        ProcessInput(ICE::ICE_ACTION_LEFTSTICK_RIGHT, mInput->getIceActionLeftStickRightValue(), true);
        ProcessInput(ICE::ICE_ACTION_LEFTSTICK_UP, mInput->getIceActionLeftStickUpValue(), true);
        ProcessInput(ICE::ICE_ACTION_LEFTSTICK_DOWN, mInput->getIceActionLeftStickDownValue(), true);
        ProcessInput(ICE::ICE_ACTION_RIGHTSTICK_LEFT, mInput->getIceActionRightStickLeftValue(), true);
        ProcessInput(ICE::ICE_ACTION_RIGHTSTICK_RIGHT, mInput->getIceActionRightStickRightValue(), true);
        ProcessInput(ICE::ICE_ACTION_RIGHTSTICK_UP, mInput->getIceActionRightStickUpValue(), true);
        ProcessInput(ICE::ICE_ACTION_RIGHTSTICK_DOWN, mInput->getIceActionRightStickDownValue(), true);
    }
}

/**
  \brief Queues an action when its value changed since the last update.
  \param id      The action (ICE::eJoyAtion).
  \param value   Its value now.
  \param analog  Whether to queue a change to 0 too (held and analog inputs; presses only when non-zero).
*/
// 0x82A7AA78
void User_ICEInputHandler::ProcessInput(int id, float value, bool analog)
{
    ICEAction action;
    action.mId = id;
    action.mValue = value;

    if (mPrevAction[id] != value)
    {
        mPrevAction[id] = value;
        if (value != 0.0f || analog)
            mActionQ.push(action);
    }
}

/**
  \brief The oldest queued action; nothing is written when the queue is empty.
  \param id     Receives the action.
  \param value  Receives its value.
*/
// 0x82A790B8
void User_ICEInputHandler::GetInput(int &id, float &value)
{
    if (!mActionQ.empty())
    {
        const ICEAction action = mActionQ.front();
        id = action.mId;
        value = action.mValue;
    }
}

/**
  \brief Whether actions are queued.
  \return  True while the queue is not empty.
*/
// 0x82A758F8
bool User_ICEInputHandler::HasMoreInputs()
{
    return !mActionQ.empty();
}

/**
  \brief Drops the oldest queued action (after GetInput).
*/
// 0x82A7A678
void User_ICEInputHandler::ClearProcessedInput()
{
    mActionQ.pop();
}

/**
  \brief Sets up the inputs: nothing to do.
*/
// 0x82A698E0
void User_ICEInputHandler::InitializeInputs()
{
}

/**
  \brief Takes the presentation input (if not set yet) and marks every action released.
*/
// 0x82A698E8
void User_ICEInputHandler::Init()
{
    if (mInput == NULL)
        mInput = Sk8::SK8App->GetPresInput(1);
    for (int i = 0; i < ICE::ICE_NUM_ACTIONS; ++i)
        mPrevAction[i] = 0.0f;
}
