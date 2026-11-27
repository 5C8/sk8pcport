// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FollowPathBehavior: the AI behavior that makes a skater follow an AI path.

#include "followpathbehavior.h"

#include "ai/skater/aicontroller.h"
#include "ai/skater/moves/followpathmove.h"

namespace Sk8 {
namespace AI {
AIProcessID FollowPathBehavior::mAIProcessID;

/**
  \brief Creates the behavior for a controller.
  \param controller  The AI controller the behavior runs on.
*/
// 0x82819D88
#line 15
FollowPathBehavior::FollowPathBehavior(AIController *controller)
: Behavior(controller)
{
}

/**
  \brief Starts following: clears the controller's moves and pushes a follow path move (the setters below then
         configure it).
*/
// 0x8283A558
#line 19
void FollowPathBehavior::OnBegin()
{
    DoClearMoveStack();

    XCORE_ASSERT(mAIController);
    DoPushMove<FollowPathMove>();
}

/**
  \brief Stops following: pops the follow path move.
*/
// 0x82808648
#line 28
void FollowPathBehavior::OnEnd()
{
    DoPopMove();
}

/**
  \brief Sets how the follow path move picks a branch.
  \param branchMode  The branch mode.
*/
// 0x82808658
#line 33
void FollowPathBehavior::SetBranchMode(PathFollowing::BranchMode branchMode)
{
    FollowPathMove *move = static_cast<FollowPathMove *>(DoGetCurrentMove());
    XCORE_ASSERT(move);
    move->SetBranchMode(branchMode);
}

/**
  \brief Sets how the follow path move swaps the path's tricks.
  \param trickSwapMode  The trick swap mode.
*/
// 0x828086D0
#line 43
void FollowPathBehavior::SetTrickSwapMode(PathFollowing::TrickSwapMode trickSwapMode)
{
    FollowPathMove *move = static_cast<FollowPathMove *>(DoGetCurrentMove());
    XCORE_ASSERT(move);
    move->SetTrickSwapMode(trickSwapMode);
}

/**
  \brief Sets the trick pattern the follow path move looks for.
  \param pattern  The trick pattern.
*/
// 0x82808748
#line 53
void FollowPathBehavior::SetTrickPattern(const Sk8::Score::TrickPattern &pattern)
{
    FollowPathMove *move = static_cast<FollowPathMove *>(DoGetCurrentMove());
    XCORE_ASSERT(move);
    move->SetTrickPattern(pattern);
}

/**
  \brief Sets the trick patterns the follow path move must not use.
  \param patterns     The trick patterns.
  \param numPatterns  How many there are.
*/
// 0x828087E8
#line 63
void FollowPathBehavior::SetInvalidTrickPatterns(const Sk8::Score::TrickPattern *patterns, int numPatterns)
{
    FollowPathMove *move = static_cast<FollowPathMove *>(DoGetCurrentMove());
    XCORE_ASSERT(move);
    move->SetInvalidTrickPatterns(patterns, numPatterns);
}

/**
  \brief Sets the filter that chooses the paths the follow path move may take.
  \param filter  The path filter.
*/
// 0x82808858
#line 73
void FollowPathBehavior::SetFilter(const Sk8::AIPath::IFilter *filter)
{
    FollowPathMove *move = static_cast<FollowPathMove *>(DoGetCurrentMove());
    XCORE_ASSERT(move);
    move->SetFilter(filter);
}

/**
  \brief Makes the follow path move keep to one path: the behavior's single filter, set to the path ID.
  \param id  The path ID.
*/
// 0x828088D0
#line 83
void FollowPathBehavior::SetPathID(const Sk8::AIPath::AIPathID &id)
{
    mSingleFilter.SetPathID(id);
    SetFilter(&mSingleFilter);
}

/**
  \brief Sets the ambition level of the follow path move.
  \param level  The ambition level.
*/
// 0x82808960
#line 89
void FollowPathBehavior::SetAmbitionLevel(float level)
{
    FollowPathMove *move = static_cast<FollowPathMove *>(DoGetCurrentMove());
    XCORE_ASSERT(move);
    move->SetAmbitionLevel(level);
}

} // namespace AI
} // namespace Sk8
