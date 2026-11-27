// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FollowPathMove: the AI move that makes a skater follow an AI path through the controller's path controller.

#include "followpathmove.h"

#include "ai/pathcontroller.h"
#include "ai/skater/aicontroller.h"

namespace Sk8 {
namespace AI {
AIProcessID FollowPathMove::mAIProcessID;

/**
  \brief Creates the move for a controller: random branching and trick swapping, no filter, trick pattern or
         invalid trick patterns, no speed adjustment and half ambition.
  \param controller  The AI controller the move runs on.
*/
// 0x827FAB08
#line 17
FollowPathMove::FollowPathMove(AIController *controller)
: Move(controller),
  mBranchMode(PathFollowing::eBranchMode_BranchRandom),
  mTrickSwapMode(PathFollowing::eTrickSwapMode_RandomSwap)
{
    mNumInvalidTrickPatterns = 0;
    mFilter = NULL;
    mSpeedAdjustment = 0.0f;
    mAmbitionLevel = 0.5f;
}

/// Starts the move: hands the settings to the path controller.
// 0x82808B68
#line 24
void FollowPathMove::OnBegin()
{
    UpdatePathController();
}

/// Ends the move (nothing to undo).
// 0x827FAC50
#line 29
void FollowPathMove::OnEnd()
{
}

/**
  \brief Updates the move: hands the settings to the path controller (the setters may have changed them).
  \param dT  Time step (unused).
  \return    True (the move keeps running).
*/
// 0x82808B70
#line 34
bool FollowPathMove::OnUpdate(const float dT)
{
    UpdatePathController();
    return true;
}

/**
  \brief Lets the path controller generate the skater's action graph intents.
  \param intents  The intents to fill.
  \param aiOut    The AI output.
*/
// 0x8283B160
#line 41
void FollowPathMove::OnUpdateActionGraphIntent(Sk8::Intents *intents, AIOut *aiOut)
{
    mAIController->GetPathController()->GenerateActionGraphIntents(mAIController->GetActor(), intents, aiOut);
}

/**
  \brief Copies the move's settings (speed, branching, trick swapping and pattern, filter, ambition, skater
         profile, invalid trick patterns) into the path controller's influence.
*/
// 0x827FAC58
#line 46
void FollowPathMove::UpdatePathController()
{
    PathFollowing::Influence &influence = mAIController->GetPathController()->GetInfluence();

    influence.SetSpeedAdjustment(mSpeedAdjustment);
    influence.SetBranchMode(mBranchMode);
    influence.SetTrickSwapMode(mTrickSwapMode);
    influence.SetTrickPattern(mTrickPattern);
    influence.SetFilter(mFilter);
    influence.SetAmbitionLevel(mAmbitionLevel);
    influence.SetSkaterProfile(mAIController->GetSkaterProfile());
    influence.SetInvalidTrickPatterns(mInvalidTrickPatterns, mNumInvalidTrickPatterns);
}

/**
  \brief Sets how much faster or slower than its normal speed the skater rides.
  \param speed  The speed adjustment, -1 to 1.
*/
// 0x827FAD50
#line 61
void FollowPathMove::SetSpeedAdjustment(const float speed)
{
    XCORE_ASSERT_MSG(speed >= -1.0f && speed <= 1.0f, "Speed must be between -1.0 and 1.0");
    mSpeedAdjustment = speed;
}

/// Sets how the skater picks a branch.
// 0x827FADF0
#line 67
void FollowPathMove::SetBranchMode(PathFollowing::BranchMode mode)
{
    mBranchMode = mode;
}

/// Sets how the skater swaps the path's tricks.
// 0x827FAE00
#line 72
void FollowPathMove::SetTrickSwapMode(PathFollowing::TrickSwapMode mode)
{
    mTrickSwapMode = mode;
}

/// Sets the trick pattern the skater looks for.
// 0x827FAE10
#line 77
void FollowPathMove::SetTrickPattern(const Sk8::Score::TrickPattern &pattern)
{
    mTrickPattern = pattern;
}

/// Sets the filter that chooses the paths the skater may take.
// 0x827FAE48
#line 82
void FollowPathMove::SetFilter(const Sk8::AIPath::IFilter *filter)
{
    mFilter = filter;
}

/// Sets the ambition level.
// 0x827FAE58
#line 87
void FollowPathMove::SetAmbitionLevel(float level)
{
    mAmbitionLevel = level;
}

/**
  \brief Copies the trick patterns the skater must not use (at most BE::kMaxTracked).
  \param patterns     The trick patterns.
  \param numPatterns  How many there are.
*/
// 0x827FAE68
#line 92
void FollowPathMove::SetInvalidTrickPatterns(const Sk8::Score::TrickPattern *patterns, int numPatterns)
{
    XCORE_ASSERT(numPatterns <= BE::kMaxTracked);
    mNumInvalidTrickPatterns = numPatterns;
    for (int i = 0; i < numPatterns; ++i)
        mInvalidTrickPatterns[i] = patterns[i];
}

} // namespace AI
} // namespace Sk8
