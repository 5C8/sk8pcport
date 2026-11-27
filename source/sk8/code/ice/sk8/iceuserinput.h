// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICEInputHandler: the ICE input handler of the game, fed by the presentation input.

#ifndef ICE_SK8_ICEUSERINPUT_H
#define ICE_SK8_ICEUSERINPUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/queue.h"
#include "ICE/runtime/common/interfaces/iiceinputhandler.h"
#include "ice/sk8/iceusergeneric.h"

namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input
} // namespace Sk8

/// The game's implementation of the ICE input handler: UpdateInput reads the buttons and sticks of the presentation input
/// (SK8App->GetPresInput(1)) and ProcessInput queues an ICEAction(id, value) for every one of the 39 inputs whose value
/// changed (mPrevAction keeps the last values; buttons only when pressed, analog inputs always); GetInput gives the oldest
/// queued action and ClearProcessedInput drops it. ICE::User::GetInputHandler creates the handler (0xD0 bytes).
class User_ICEInputHandler : public ICEInputHandler
{
    float mPrevAction[39];
    Sk8::Input::InputSK8 *mInput;
    eastl::queue<ICEAction,eastl::deque<ICEAction,eastl::allocator,32> > mActionQ;

public:
    User_ICEInputHandler();

    virtual ~User_ICEInputHandler();

    virtual void GetInput(int &id, float &value);

    virtual bool HasMoreInputs();

    virtual void ClearProcessedInput();

    virtual void InitializeInputs();

    virtual void UpdateInput();

private:
    void Init();

    void ProcessInput(int id, float value, bool analog);
};

namespace ICE {
namespace User {

ICEInputHandler *GetInputHandler();

} // namespace User
} // namespace ICE

#endif // ICE_SK8_ICEUSERINPUT_H
