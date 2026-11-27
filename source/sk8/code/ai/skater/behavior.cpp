// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Behavior: the move stack operations an AI skater behavior runs on its controller.

#include "behavior.h"

#include "aicontroller.h"
#include "ai/skater/moves/followpathmove.h"
#include "ai/skater/moves/stopmove.h"

namespace Sk8 {
namespace AI {

// 0x828056C8
#line 7
void Behavior::OnBegin()
{
    mAIController->ClearMoveStack();
}

/**
    \brief Creates a move of type MoveType and pushes it on the controller's move stack.
    \return The pushed move.
*/
// 0x82837D70: Sk8::AI::Behavior::DoPushMove<Sk8::AI::FollowPathMove>
// 0x82837D80: Sk8::AI::Behavior::DoPushMove<Sk8::AI::StopMove>
template <class MoveType>
#line 14
Move *Behavior::DoPushMove()
{
    return mAIController->PushMove<MoveType>();
}

#if !defined(EA_PLATFORM_XENON)
// The two instances the PDB lists. Other libraries (challenge's CustomBehavior::PushMove) call them
// without seeing the template body; VC8 kept the COMDATs ai_lib.obj instantiated, clang drops an
// implicit instance it inlined everywhere, so the PC build instantiates them explicitly.
template Move *Behavior::DoPushMove<FollowPathMove>();
template Move *Behavior::DoPushMove<StopMove>();
#endif

// 0x828056D8
#line 19
void Behavior::DoPopMove()
{
    mAIController->PopMove();
}

// 0x828056E8
#line 24
void Behavior::DoClearMoveStack()
{
    mAIController->ClearMoveStack();
}

// 0x828056F8
#line 29
const Move *Behavior::DoGetCurrentMove() const
{
    return mAIController->GetCurrentMove();
}

// 0x82805708
#line 34
Move *Behavior::DoGetCurrentMove()
{
    return mAIController->GetCurrentMove();
}

} // namespace AI
} // namespace Sk8
