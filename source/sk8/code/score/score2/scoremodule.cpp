// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ScoreModule: score2 scoring of one skater (collectors per physics state, sequences, lines, meters).

#include "scoremodule.h"

#include "debugdraw.h"
#include "main/sk8units.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_trick.h"
#include "score/score2/nursary/aircollector.h"
#include "score/score2/nursary/globalmetrics.h"
#include "score/score2/nursary/grindcollector.h"
#include "score/score2/nursary/groundcollector.h"
#include "score/score2/nursary/othercollector.h"
#include "score/score2/nursary/scoreholder.h"
#include "score/score2/types/publictypes.h"
#include "score/score2/types/sequence.h"
#include "score/score2/types/toolkit.h"
#include "physics/output/conditioners/externaldata.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xless.h"

#include <string.h>

/// Key of the "default" attribute collection the score2 tunables are read from.
#define SCORING2_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Score {

/**
  \brief Creates the score holder, the global metrics, the four collectors, the line timer, the
         momentum meter and the debug draw, then resets everything.
  \param physOut  The skater's physics output.
*/
// 0x82F97210
ScoreModule::ScoreModule(Sk8::Physics::PhysOut *physOut)
: mPhysOut(physOut),
  mScoring2_states(SCORING2_COLLECTION_DEFAULT, 0), mScoring2_general(SCORING2_COLLECTION_DEFAULT, 0)
{
    mScoreHolder = new (kMemCategory_Physics, "Score::ScoreHolder", EA::Allocator::MEM_PERM) ScoreHolder(physOut);
    mGlobalMetrics = new (kMemCategory_Physics, "Score::GlobalMetrics", EA::Allocator::MEM_PERM) GlobalMetrics(physOut);
    mAirCollector = new (kMemCategory_Physics, "Score::AirCollector", EA::Allocator::MEM_PERM) AirCollector(physOut, mGlobalMetrics, mScoreHolder);
    mGrindCollector = new (kMemCategory_Physics, "Score::GrindCollector", EA::Allocator::MEM_PERM) GrindCollector(physOut, mGlobalMetrics, mScoreHolder);
    mGroundCollector = new (kMemCategory_Physics, "Score::GroundCollector", EA::Allocator::MEM_PERM) GroundCollector(physOut, mGlobalMetrics, mScoreHolder);
    mOtherCollector = new (kMemCategory_Physics, "Score::OtherCollector", EA::Allocator::MEM_PERM) OtherCollector(physOut, mGlobalMetrics, mScoreHolder);
    mLineTimer = new (kMemCategory_Physics, "Score::LineTimer", EA::Allocator::MEM_PERM) LineTimer(physOut);
    mMomentumMeter = new (kMemCategory_Physics, "Score::MomentumMeter", EA::Allocator::MEM_PERM) MomentumMeter(physOut);
    mDebugDraw = new (kMemCategory_Physics, "Score::Score2DebugDraw", EA::Allocator::MEM_PERM) Score2DebugDraw(mPhysOut, mScoreHolder, mLineTimer, mMomentumMeter);
    Reset();
}

// 0x82F93368
ScoreModule::~ScoreModule()
{
    delete mDebugDraw;
    mDebugDraw = NULL;
    delete mMomentumMeter;
    mMomentumMeter = NULL;
    delete mLineTimer;
    mLineTimer = NULL;
    delete mOtherCollector;
    mOtherCollector = NULL;
    delete mGroundCollector;
    mGroundCollector = NULL;
    delete mGrindCollector;
    mGrindCollector = NULL;
    delete mAirCollector;
    mAirCollector = NULL;
    delete mGlobalMetrics;
    mGlobalMetrics = NULL;
    delete mScoreHolder;
    mScoreHolder = NULL;
}

/**
  \brief Resets every part and starts in the other collector, teleported (nothing scores until the
         skater has been on the ground).
*/
// 0x82F8CE50
void ScoreModule::Reset()
{
    mScoreHolder->Reset();
    mGlobalMetrics->Reset();
    mAirCollector->Reset();
    mGrindCollector->Reset();
    mGroundCollector->Reset();
    mOtherCollector->Reset();
    mLineTimer->Reset();
    mMomentumMeter->Reset();
    mDebugDraw->Reset();

    mCurrentCollector = mOtherCollector;
    mCurrentCollector->Enter();
    mFilteredPhysState = Sk8::Physics::FILTERED_PHYSICS_STATE_TELEPORT;
    mPositionLastFrame = rw::math::vpu::GetVector3_Zero();
    mNumFramesGroundSequenceMaintainsLine = 0;
    mJustEnteredWipeout = false;
    mResetSequence = false;
    mIsMultiplierActive = false;
    mSkaterHasBeenOnGround = false;
    mPhysOut->GetScoring2()->SetHasBeenReset(true);
}

/**
  \brief Rewards the pending air sequence with the landing bonuses: riding switch, riding fakie (both
         at once is riding regular), landing in a grind or in a manual.
*/
// 0x82F8CFD0
void ScoreModule::RewardAirSequence()
{
    if (mScoreHolder->IsAirSequenceRewardPending())
    {
        float pointScalar = 1.0f;

        bool isRidingSwitch = GetPhysOutVar(mPhysOut, Animation, IsRidingSwitch);
        bool isRidingFakie = GetPhysOutVar(mPhysOut, Animation, IsRidingFakie);
        if (isRidingSwitch && isRidingFakie)
        {
            isRidingSwitch = false;
            isRidingFakie = false;
        }

        const bool landedInGrind = mCurrentCollector == mGrindCollector;
        const bool landedInManual = mCurrentCollector == mGroundCollector && mGroundCollector->IsManualling();

        if (isRidingSwitch)
            pointScalar *= mScoring2_states.AirToSwitchedBonusScale();
        if (isRidingFakie)
            pointScalar *= mScoring2_states.AirToFakieBonusScale();
        if (landedInGrind)
            pointScalar *= mScoring2_states.AirToGrindBonusScale();
        if (landedInManual)
            pointScalar *= mScoring2_states.AirToManualBonusScale();

        mScoreHolder->RewaredAirSequence(pointScalar);
    }
}

// 0x82F8D0F8
void ScoreModule::CheckForAirSequenceReward()
{
    if (mScoreHolder->CheckForAirSequenceReward())
        RewardAirSequence();
}

/**
  \brief Scores one frame: picks the collector for the physics state, lets it analyse the frame, runs
         the line timer and momentum meter down, ends sequences and lines and fills the PhysOut.
  \param externalInput  The game's per-frame scoring input (resets, trick patterns, multiplier).
*/
// 0x82F98FA0
void ScoreModule::Update(const Sk8::Physics::PhysOutConditionerExternalInput &externalInput)
{
    if (externalInput.mResetScoring)
        Reset();

    // The distance travelled counts only from the frame after scoring was reactivated.
    const bool skaterHasBeenOnGround = mSkaterHasBeenOnGround;

    DigestExternalInput(externalInput);
    mGlobalMetrics->Update();
    mScoreHolder->StartUpdate();
    ManageCurrentCollector();
    mCurrentCollector->Update1_Common();
    mCurrentCollector->Update2_TrickAnalysis();
    CheckForAirSequenceReward();

    // While in a sequence the line timer may not run out, except that a sequence on the ground keeps
    // the line alive only for MaxSecondsGroundSequenceMaintainsLine.
    const bool isOnGround = mCurrentCollector == mGroundCollector;
    const bool preventLineTimerFromReachingZero =
        mScoreHolder->GetSequence()->IsInSequence()
        && (!isOnGround || mNumFramesGroundSequenceMaintainsLine < static_cast<unsigned int>(mScoring2_states.MaxSecondsGroundSequenceMaintainsLine() * kfUpdateHz));

    if (mLineTimer->Decriment(mCurrentCollector->GetLineDecrimentFraction(), preventLineTimerFromReachingZero) && isOnGround)
        ++mNumFramesGroundSequenceMaintainsLine;
    else
        mNumFramesGroundSequenceMaintainsLine = 0;

    mMomentumMeter->Decriment(mCurrentCollector->GetMomentumDecrimentFraction(), false);

    CheckSequence();
    CheckLine();
    FillPhysOut();
    mDebugDraw->DoIt(mCurrentCollector);

    const rw::math::vpu::Vector3 &deckPosition = GetPhysOutVar(mPhysOut, SkateboardReckoning, DeckPosition);
    if (skaterHasBeenOnGround
        && !GetPhysOutVar(mPhysOut, State, IsWipingOut)
        && GetPhysOutVar(mPhysOut, Filtered, FilteredPhysicsState) != Sk8::Physics::FILTERED_PHYSICS_STATE_TELEPORT)
    {
        mPhysOut->GetScoring2()->SetDistanceTravelledThisFrame(Magnitude(deckPosition - mPositionLastFrame).GetFloat());
    }

    mPositionLastFrame = deckPosition;
}

// 0x82F8AB58
bool ScoreModule::IsMultiplierActive() const
{
    return mIsMultiplierActive;
}

// 0x82F8AB68
float ScoreModule::GetActiveMultiplier() const
{
    if (mIsMultiplierActive)
        return mMomentumMeter->GetMultiplier();

    return 1.0f;
}

/**
  \brief Updates the sequence and, when it just finished, banks it: the pending air sequence is
         rewarded, a wipeout scales the score by WipeoutSequencePenalty, and with the multiplier active
         the momentum meter takes the sequence (stoking the line timer once its multiplier is above
         1) and the score is multiplied into the line.
*/
// 0x82F90E68
void ScoreModule::CheckSequence()
{
    bool isActivitySequenceWorthy;
    float sequencePenalty;

    if (mJustEnteredWipeout)
    {
        mScoreHolder->Wipeout();
        isActivitySequenceWorthy = false;
        sequencePenalty = mScoring2_general.WipeoutSequencePenalty();
    }
    else
    {
        isActivitySequenceWorthy = mCurrentCollector->IsActivitySequenceWorthy(mScoreHolder->GetSequence()->IsInSequence());
        sequencePenalty = 1.0f;
    }

    mScoreHolder->GetSequence()->Update(isActivitySequenceWorthy, mResetSequence);

    if (mScoreHolder->GetSequence()->JustFinishedSequence())
    {
        RewardAirSequence();

        float rawSequenceScore = mScoreHolder->GetSequenceScore();
        if (sequencePenalty < 1.0f)
            rawSequenceScore *= sequencePenalty;

        const bool isMultiplierActive = IsMultiplierActive();
        float multiplier = 1.0f;
        if (isMultiplierActive)
        {
            multiplier = mMomentumMeter->GetMultiplier();
            mMomentumMeter->EndSequence(rawSequenceScore);

            if (mMomentumMeter->GetMultiplier() > 1.01f)
                mLineTimer->StokeWithPoints(rawSequenceScore);
        }

        mScoreHolder->EndSequence(multiplier * rawSequenceScore, isMultiplierActive && mLineTimer->GetPointsRemaining() > 0.0f);
    }
}

/**
  \brief Ends the line on a wipeout or when the line timer runs out (reported as finished, the timer
         and the momentum multiplier reset); a line timer with no time left ends it quietly.
*/
// 0x82F8D150
void ScoreModule::CheckLine()
{
    if (mJustEnteredWipeout || mLineTimer->JustReachedZero())
    {
        mPhysOut->GetScoring2()->SetLineTimerFinished(true);
        mLineTimer->Reset();
        mMomentumMeter->EndLine();
        mScoreHolder->EndLine();
    }
    else if (mLineTimer->GetSecondsRemaining() <= 0.0f)
    {
        mScoreHolder->EndLine();
    }
}

/**
  \brief Takes the game's per-frame input: manual connectors, sequence reset, multiplier and the trick
         patterns to activate or deactivate.
*/
// 0x82F8AB98
void ScoreModule::DigestExternalInput(const Sk8::Physics::PhysOutConditionerExternalInput &externalInput)
{
    enum { kNumTrickPatterns = 3 };

    mGroundCollector->SetManualsAreConnectors(externalInput.mManualsAreConnectors);
    mResetSequence = externalInput.mResetSequence && mScoreHolder->GetSequence()->IsInSequence();
    mIsMultiplierActive = externalInput.mIsMultiplierActive;

    Sequence *sequence = mScoreHolder->GetSequence();
    for (unsigned int i = 0; i < kNumTrickPatterns; ++i)
    {
        if (externalInput.mActivateTrickPatterns[i])
            sequence->ActivateTrickPattern(i, externalInput.mTrickPatterns[i]);
        else if (externalInput.mDeactivateTrickPatterns[i])
            sequence->DeactivateTrickPattern(i);
    }
}

/**
  \brief The physics state scoring uses this frame.

  A requested teleport counts as a wipeout. Until the skater has been on the ground (wheels down or
  grinding) everything but a wipeout counts as teleported. On a change of state, a flip animation still
  playing on landing keeps the air state and a ground trick animation still playing at takeoff keeps
  the ground state.
  \return The filtered physics state.
*/
// 0x82F97B48
Sk8::Physics::eFilteredPhysicsState ScoreModule::CalculateFilteredPhysicsState()
{
    const Sk8::Physics::eFilteredPhysicsState filteredState = GetPhysOutVar(mPhysOut, Filtered, FilteredPhysicsState);

    if (GetPhysOutVar(mPhysOut, State, PhysicsRequestedTeleport))
        return Sk8::Physics::FILTERED_PHYSICS_STATE_WIPEOUT;

    if ((filteredState == Sk8::Physics::FILTERED_PHYSICS_STATE_GROUND && GetPhysOutVar(mPhysOut, Collision, NumWheelsInContact) > 0)
        || filteredState == Sk8::Physics::FILTERED_PHYSICS_STATE_GRIND)
    {
        if (!mSkaterHasBeenOnGround)
        {
            mPhysOut->GetScoring2()->SetJustReactivatedScoring(true);
            mSkaterHasBeenOnGround = true;
        }
    }

    if (!mSkaterHasBeenOnGround && filteredState != Sk8::Physics::FILTERED_PHYSICS_STATE_WIPEOUT)
        return Sk8::Physics::FILTERED_PHYSICS_STATE_TELEPORT;

    if (filteredState == mFilteredPhysState)
        return filteredState;

    const EScorableID currentScorableID = AnimNameToScorableID(GetPhysOutVar(mPhysOut, Trick, CurrentAnimData).mName);
    if (!IsValidScorableID(currentScorableID))
        return filteredState;

    const EScorableIDCategory scorableCategory = GetScorableIDCategory(currentScorableID);
    if (filteredState == Sk8::Physics::FILTERED_PHYSICS_STATE_GROUND)
    {
        if (mFilteredPhysState == Sk8::Physics::FILTERED_PHYSICS_STATE_AIR && scorableCategory == eScorableIDCategory_FLIPS)
            return Sk8::Physics::FILTERED_PHYSICS_STATE_AIR;
    }
    else if (filteredState == Sk8::Physics::FILTERED_PHYSICS_STATE_AIR)
    {
        if (mFilteredPhysState == Sk8::Physics::FILTERED_PHYSICS_STATE_GROUND && scorableCategory == eScorableIDCategory_GROUND)
            return Sk8::Physics::FILTERED_PHYSICS_STATE_GROUND;
    }

    return filteredState;
}

/**
  \brief Switches to the collector of this frame's filtered physics state (ground, air, grind, else the
         other collector). The old collector exits scoring its tricks in progress unless the switch is to
         the other collector; entering a wipeout during a sequence-worthy activity is reported as an
         interrupted trick.
*/
// 0x82F97CC8
void ScoreModule::ManageCurrentCollector()
{
    const Sk8::Physics::eFilteredPhysicsState filteredState = CalculateFilteredPhysicsState();

    if (filteredState == mFilteredPhysState)
    {
        if (mResetSequence)
            mCurrentCollector->ResetSequence();
        mFilteredPhysState = filteredState;
        mJustEnteredWipeout = false;
    }
    else
    {
        mJustEnteredWipeout = filteredState == Sk8::Physics::FILTERED_PHYSICS_STATE_WIPEOUT;
        mPhysOut->GetScoring2()->SetWipeoutInterruptedTrick(mJustEnteredWipeout && mCurrentCollector->IsActivitySequenceWorthy(mScoreHolder->GetSequence()->IsInSequence()));

        Nursary *nextCollector;
        switch (filteredState)
        {
        case Sk8::Physics::FILTERED_PHYSICS_STATE_GROUND:
            nextCollector = mGroundCollector;
            break;
        case Sk8::Physics::FILTERED_PHYSICS_STATE_AIR:
            nextCollector = mAirCollector;
            break;
        case Sk8::Physics::FILTERED_PHYSICS_STATE_GRIND:
            nextCollector = mGrindCollector;
            break;
        default:
            nextCollector = mOtherCollector;
            break;
        }

        mCurrentCollector->Exit(nextCollector != mOtherCollector);
        mCurrentCollector = nextCollector;
        mCurrentCollector->Enter();
        mFilteredPhysState = filteredState;
    }
}

/**
  \brief Reports the collector, the scores, the line timer and the momentum meter in the PhysOut.
*/
// 0x82F910A0
void ScoreModule::FillPhysOut()
{
    mCurrentCollector->FillPhysOut();
    mScoreHolder->FillPhysOut();
    mPhysOut->GetScoring2()->SetLineTimerSeconds(mLineTimer->GetSecondsRemaining());
    mPhysOut->GetScoring2()->SetLineTimerPoints(mLineTimer->GetIntPointsRemaining());
    mPhysOut->GetScoring2()->SetPreMultipliedHUDSequenceScore(static_cast<int>(GetActiveMultiplier() * mScoreHolder->GetFloatHUDSequenceScore()));
    mPhysOut->GetScoring2()->SetMomentumMeterSeconds(mMomentumMeter->GetSecondsRemaining());
    mPhysOut->GetScoring2()->SetMomentumMeterPoints(mMomentumMeter->GetIntPointsRemaining());
    mPhysOut->GetScoring2()->SetMomentumMeterFinished(mMomentumMeter->JustReachedZero());
    mPhysOut->GetScoring2()->SetMomentumMeterMultiplier(mMomentumMeter->GetMultiplier());
    mPhysOut->GetScoring2()->SetJustWipedOut(mJustEnteredWipeout);
}

} // namespace Score
} // namespace Sk8
