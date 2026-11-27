// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AirCollector: scores the skater's time in the air (trajectory, spins, flips, grabs and air tricks).

#include "aircollector.h"

#include "globalmetrics.h"
#include "scoreholder.h"
#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_physics.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "scaffold/core/math/math.h"
#include "score/score2/types/sequence.h"
#include "sim/sim.h"
namespace Sk8 {
namespace Score {

// 0x82F96B38
AirCollector::AirCollector(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder)
: Nursary(physOut, globalMetrics, scoreHolder), mPlayerSpinTracker(eRotationTypeYaw), mBoardSpinTracker(eRotationTypeYaw)
{
    Reset();
}

// 0x82F8C220
AirCollector::~AirCollector()
{
}

/**
  \brief Starts a new air period: takes the takeoff deck position and normal, zeroes the metrics and
         points, restarts both spin trackers from the current skeleton and board transforms and resets
         the first and air scorables.
*/
// 0x82F8F428
void AirCollector::Reset()
{
    Nursary::Reset();
    mTakeoffDeckPos = GetPhysOutVar(mPhysOut, SkateboardReckoning, DeckPosition);
    mTakeoffNormal = mGlobalMetrics->GetTakeoffNormal();
    mMetric_HorizontalDistance = 0.0f;
    mMetric_HeightToPeak = 0.0f;
    mMetric_TotalHeightGain = 0.0f;
    mTotalTrickPoints = 0.0f;
    mTakeoffAltitude = mTakeoffDeckPos.GetY();
    mHighestAltitude = mTakeoffAltitude;
    mAirGrabTime = 0.0f;
    mHorizontalDistancePoints = 0.0f;
    mHeightToPeakPoints = 0.0f;
    mTotalHeightGainPoints = 0.0f;
    mPlayerSpinPoints = 0.0f;
    mPlayerFlipPoints = 0.0f;
    mPlayerSpinTracker.Reset(GetPhysOutVar(mPhysOut, Skeleton, SkeletonRootMatrix));
    mBoardSpinTracker.Reset(GetPhysOutVar(mPhysOut, SkateboardReckoning, Transform));
    mIsAccumulatingBothBoardAndPlayerSpin = true;
    mBankedSpinValueInDegrees = 0.0f;
    mTrickCount = 0;
    mTweakedGrabSequenceCount = 0;
    mMetric_NumPlayerFlips = 0;
    mTransitionToAirPointScalar = 1.0f;
    mMetric_PlayerSpin180Count = 0;
    mAirFrames = 0;
    mStartedSwitched = false;
    mStartedFakie = false;
    mStartedFromStationary = false;
    mStartedFromManual = false;
    mStartedFromGrind = false;
    mTweakOccuredInAir = false;
    mGrabOccuredInAir = false;
    mAirScorable.Reset();
    mFirstScorable.Reset();
}

/**
  \brief Removes from a vector its component along another vector.
  \param inVec         The vector to project.
  \param componentVec  The direction to remove (need not be unit length, must not be zero).
  \return              inVec minus its projection onto componentVec.
*/
// 0x82F8C2A8
rw::math::vpu::Vector3 RemoveComponentFromVector(const rw::math::vpu::Vector3 &inVec, const rw::math::vpu::Vector3 &componentVec)
{
    const float lengthComponentVecSquared = rw::math::vpu::Dot(componentVec, componentVec);
    const float inVecAlongComponentVec = rw::math::vpu::Dot(inVec, componentVec);
    // The projection of inVec onto componentVec is (inVec . componentVec / |componentVec|^2) componentVec.
    XCORE_ASSERT(lengthComponentVecSquared > 0.000001f);
    const float projectionScale = inVecAlongComponentVec / lengthComponentVecSquared;
    return inVec - componentVec * rw::math::vpu::VecFloat(projectionScale);
}

/**
  \brief Enters the air: rewards the previous air sequence, resets, and sets the air point scalar from
         how the air started (out of a manual or grind, from standing still, switch or fakie).
*/
// 0x82F8F660
void AirCollector::Enter()
{
    // A new air rewards the previous air sequence if its reward is still pending (an air entered
    // again before the reward frames ran out), then starts from a clean state.
    mScoreHolder->StartAirSequence();
    Nursary::Enter();
    Reset();

    // Bonus for taking off out of a manual or a grind: the previous trick of the sequence tells which.
    const Scorable *lastTrick = mScoreHolder->GetSequence()->GetMostRecentScorable();
    if (lastTrick != NULL)
    {
        const ETrickType lastTrickType = lastTrick->GetTrickType();
        mStartedFromManual = lastTrickType == eTrickTypeManual;
        mStartedFromGrind = lastTrickType == eTrickTypeGrind;

        if (mStartedFromManual)
            mTransitionToAirPointScalar = mScoring2_states.AirFromManualBonusScale() * mTransitionToAirPointScalar;
        if (mStartedFromGrind)
            mTransitionToAirPointScalar = mScoring2_states.AirFromGrindBonusScale() * mTransitionToAirPointScalar;
    }

    // Bonus for an air launched from standing still: the centre of mass moved slower than the
    // launch speed across the skater's up vector (both squared, no square root needed).
    const rw::math::vpu::Vector3 skaterUpVector = GetPhysOutVar(mPhysOut, SystemReckoning, UpVector);
    const rw::math::vpu::Vector3 dampedCentreOfMassVelocity = GetPhysOutVar(mPhysOut, SystemReckoning, DampedCentreOfMassVelocity);
    const rw::math::vpu::Vector3 groundVelocity = RemoveComponentFromVector(dampedCentreOfMassVelocity, skaterUpVector);
    const float minSpeed = mScoring2_states.AirLaunchMinGroundSpeedForNonStationary();
    mStartedFromStationary = rw::math::vpu::VecFloat(minSpeed * minSpeed) > rw::math::vpu::Dot(groundVelocity, groundVelocity);

    mStartedSwitched = GetPhysOutVar(mPhysOut, Animation, IsRidingSwitch);
    mStartedFakie = GetPhysOutVar(mPhysOut, Animation, IsRidingFakie);

    if (mStartedFromStationary)
        mTransitionToAirPointScalar = mScoring2_states.AirFromStationaryBonusScale() * mTransitionToAirPointScalar;

    // Bonus for an air taken off switch or fakie; riding switch and fakie at once is neither.
    if (mStartedSwitched && mStartedFakie)
    {
        mStartedSwitched = false;
        mStartedFakie = false;
    }

    if (mStartedSwitched)
        mTransitionToAirPointScalar = mScoring2_states.AirFromSwitchBonusScale() * mTransitionToAirPointScalar;
    if (mStartedFakie)
        mTransitionToAirPointScalar = mScoring2_states.AirFromFakieBonusScale() * mTransitionToAirPointScalar;

    // Tells the score output the skater left the ground this frame.
    mPhysOut->GetScoring2()->SetJustTookOff(true);
}

/**
  \brief Adds an air metric's points to the trick score.
  \param id      The metric's scorable.
  \param points  Its points.
*/
// 0x82F8A600
void AirCollector::AddMetricToTrickScore(EScorableID id, float points)
{
    mScoreHolder->AddToTrickScore(id, points);
}

/**
  \brief Ends an air metric with its points.
  \param id      The metric's scorable.
  \param points  Its points.
*/
// 0x82F8F900
void AirCollector::EndMetric(EScorableID id, float points)
{
    mScoreHolder->EndAirTrick(id, points);
}

/**
  \brief Whether the landing was sketchy: the board moving fast and pointing more than
         MIN_ANGLE_FOR_SKETCHY_LANDING degrees away from its velocity across the ground.
*/
// 0x82F8C390
bool AirCollector::WasLandingSketchy()
{
    const rw::math::vpu::Vector3 skateboardVelocity = GetPhysOutVar(mPhysOut, SkateboardMotion, DeckVelocity);
    const rw::math::vpu::Vector3 groundUpVector = GetPhysOutVar(mPhysOut, Ground, GroundUpVector);
    static float MIN_SPEED_FOR_SKETCHY_LANDING = 3.0f;
    const rw::math::vpu::Vector3 skateboardDirection = GetPhysOutVar(mPhysOut, SkateboardReckoning, Transform).zAxis;

    // Too slow a landing never looks sketchy.
    if (!(rw::math::vpu::Dot(skateboardVelocity, skateboardVelocity) > rw::math::vpu::VecFloat(MIN_SPEED_FOR_SKETCHY_LANDING * MIN_SPEED_FOR_SKETCHY_LANDING)))
        return false;

    // Board direction and velocity in the ground plane; the board may land pointing backwards.
    rw::math::vpu::Vector3 landingBoardDir = RemoveComponentFromVector(skateboardDirection, groundUpVector);
    const rw::math::vpu::Vector3 landingVelocityDir = RemoveComponentFromVector(skateboardVelocity, groundUpVector);
    if (rw::math::vpu::VecFloat(0.0f) > rw::math::vpu::Dot(landingBoardDir, landingVelocityDir))
        landingBoardDir = -landingBoardDir;

    // Angle between where the board points and where it travels, in degrees.
    static float MIN_ANGLE_FOR_SKETCHY_LANDING = 30.0f;
    const float angleInDegrees = Math::AngleBetweenVectors(landingBoardDir, landingVelocityDir) * rw::math::vpu::VecFloat(rw::math::fpu::RADIANS_TO_DEGREES);
    return fabsf(angleInDegrees) > MIN_ANGLE_FOR_SKETCHY_LANDING;
}

/**
  \brief Leaves the air: optionally ends the air trick and the air metrics, then hands the air period's
         data to the score holder.
  \param scoreTricksInProgress  Whether the trick and metrics in progress are scored.
*/
// 0x82F92588
void AirCollector::Exit(bool scoreTricksInProgress)
{
    if (scoreTricksInProgress)
    {
        EndCurrentTrick();
        mAirScorable.Reset();
        EndMetric(eScorableID_air_horizontal_distance, mHorizontalDistancePoints);
        EndMetric(eScorableID_air_height_to_peak, mHeightToPeakPoints);
        EndMetric(eScorableID_air_total_height_gain, mTotalHeightGainPoints);
        EndMetric(eScorableID_air_player_spin, mPlayerSpinPoints);
        EndMetric(eScorableID_air_player_flip, mPlayerFlipPoints);
    }

    // The air ended in a wipeout when the filtered physics state says so.
    const bool wipedOut = GetPhysOutVar(mPhysOut, Filtered, FilteredPhysicsState) == Sk8::Physics::FILTERED_PHYSICS_STATE_WIPEOUT;

    // Hand the air period to the score holder; it rewards the air sequence a couple of frames later,
    // once the landing turned out clean or sketchy.
    AirPeriodData airData;
    airData.mInitialTrick = mFirstScorable;
    airData.mInAirFrames = mAirFrames;
    airData.mHorizontalDistance = mMetric_HorizontalDistance;
    airData.mHorizontalDistancePoints = mHorizontalDistancePoints;
    airData.mHeightToPeak = mMetric_HeightToPeak;
    airData.mHeightToPeakPoints = mHeightToPeakPoints;
    airData.mTotalHeightGain = mMetric_TotalHeightGain;
    airData.mTotalHeightGainPoints = mTotalHeightGainPoints;

    airData.mPlayerSpinPoints = mPlayerSpinPoints;
    airData.mPlayerFlipPoints = mPlayerFlipPoints;
    airData.mGrabTime = mAirGrabTime;
    airData.mPlayerSpin180Count = mMetric_PlayerSpin180Count;
    airData.mPlayerSpinRawAngleInDegrees = mPlayerSpinTracker.GetAccumulatedAngleInDegrees();
    airData.mPlayerNumFlips = mMetric_NumPlayerFlips;

    airData.mTrickCount = mTrickCount;
    airData.mTweakOccured = mTweakOccuredInAir;
    airData.mGrabOccured = mGrabOccuredInAir;
    airData.mStartedFakie = mStartedFakie;
    airData.mStartedSwitched = mStartedSwitched;
    airData.mWipedOut = wipedOut;
    mScoreHolder->EndAirSequence(airData);
}

/**
  \brief Per-frame trick analysis in the air: scores the trajectory and the air tricks, notes a tweak
         beyond the tweak threshold and counts the frame.
*/
// 0x82F96C40
void AirCollector::Update2_TrickAnalysis()
{
    mTotalTrickPoints = 0.0f;
    mTotalTrickPoints += UpdateTrajectoryMetrics();
    mTotalTrickPoints += UpdateTricks();

    // A tweak counts once either tweak axis passes the threshold.
    if (!mTweakOccuredInAir)
    {
        const float tweakThreshold = mScoring2_general.TweakThreshold();
        if (fabsf(mAnimAnalysis.mAnimTrickData.mTweakX) > tweakThreshold
            || fabsf(mAnimAnalysis.mAnimTrickData.mTweakY) > tweakThreshold)
        {
            mTweakOccuredInAir = true;
        }
    }

    // Frames spent in the air.
    ++mAirFrames;
}

/**
  \brief Rounds an angle to a whole number of steps, away from zero once past the threshold.
  \param angle      The angle.
  \param threshold  Added to the angle's size before dividing.
  \param divisor    Size of one step.
  \return           The signed step count.
*/
// 0x82F8C590
int RoundAngle(float angle, float threshold, float divisor)
{
    int roundedAngle = (int)((fabsf(angle) + threshold) / divisor);
    if (angle < 0.0f)
        roundedAngle = -roundedAngle;
    return roundedAngle;
}

/**
  \brief The air's spin so far in degrees: the banked spin, the player's spin while it is tracked
         separately, and the board's spin.
  \return Degrees, signed.
*/
// 0x82F8A620
float AirCollector::GetCombinedSpinValueInDegrees() const
{
    const float boardSpinInDegrees = mBoardSpinTracker.GetAccumulatedAngleInDegrees();
    if (mIsAccumulatingBothBoardAndPlayerSpin)
        return mBankedSpinValueInDegrees + boardSpinInDegrees;
    return mPlayerSpinTracker.GetAccumulatedAngleInDegrees() + mBankedSpinValueInDegrees + boardSpinInDegrees;
}

/// Prints a scoring warning when expr is false: the failed expression, then the message, both on the
/// caller's line.
#define SCORING_WARNING(expr, ...) \
    if (!(expr)) { XCORE_PRINT("Scoring", "[Scoring][WARNING] (%s): ", #expr); XCORE_PRINT("Scoring", __VA_ARGS__); }

/**
  \brief Updates the trajectory metrics (horizontal distance, height to peak and total height gain from
         the takeoff), the player and board spin trackers, the 180 spin count and the flip count, and
         scores them through the scoring2_states point graphs.
  \return The air's metric points this frame (the total height gain points included; the trick
          score gets the others only).
*/
// 0x82F92768
float AirCollector::UpdateTrajectoryMetrics()
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;

    // Trajectory metrics, measured from the takeoff deck position:
    //  - total height gain: height along the takeoff surface's normal (negative below the takeoff),
    //  - horizontal distance: distance in the world's horizontal plane,
    //  - height to peak: highest deck altitude reached above the takeoff altitude.
    const rw::math::vpu::Vector3 deckPosition = GetPhysOutVar(physOut, SkateboardReckoning, DeckPosition);
    rw::math::vpu::Vector3 takeoffOffset = deckPosition - mTakeoffDeckPos;
    mMetric_TotalHeightGain = rw::math::vpu::Dot(takeoffOffset, mTakeoffNormal);
    takeoffOffset.SetY(0.0f);
    mMetric_HorizontalDistance = rw::math::vpu::Magnitude(takeoffOffset);

    const float deckAltitude = deckPosition.GetY();
    mHighestAltitude = rw::math::fpu::Max<float>(deckAltitude, mHighestAltitude);
    mMetric_HeightToPeak = mHighestAltitude - mTakeoffAltitude;

    // Spin: while no air trick is going on, the player's and the board's trackers both accumulate and
    // the board's spin counts (the combined value adds the board's spin to the banked spin).
    // During an air trick only the player's spin counts: the board's tracker is restarted every
    // frame, so a board flipped or spun by the trick adds nothing.
    // Whenever the mode changes the player's spin so far is banked and both trackers restart from
    // the current transforms.
    const rw::math::vpu::Matrix44Affine &skaterMatrix = GetPhysOutVar(physOut, Skeleton, SkeletonRootMatrix);
    const rw::math::vpu::Matrix44Affine &boardMatrix = GetPhysOutVar(physOut, SkateboardReckoning, Transform);
    if (mAirScorable.IsValid())
    {
        if (mIsAccumulatingBothBoardAndPlayerSpin)
        {
            // An air trick started: bank the player's spin so far and track the player alone.
            mPlayerSpinTracker.Update(skaterMatrix);
            mBankedSpinValueInDegrees = mPlayerSpinTracker.GetAccumulatedAngleInDegrees() + mBankedSpinValueInDegrees;
            mPlayerSpinTracker.Reset(skaterMatrix);
            mBoardSpinTracker.Reset(boardMatrix);
            mIsAccumulatingBothBoardAndPlayerSpin = false;
        }
        else
        {
            // During the air trick: the board's spin does not count.
            mBoardSpinTracker.Reset(boardMatrix);
            mPlayerSpinTracker.Update(skaterMatrix);
        }
    }
    else if (mIsAccumulatingBothBoardAndPlayerSpin)
    {
        // No air trick: both spins accumulate.
        mPlayerSpinTracker.Update(skaterMatrix);
        mBoardSpinTracker.Update(boardMatrix);
    }
    else
    {
        // The air trick ended: bank the player's spin and track both again.
        mPlayerSpinTracker.Update(skaterMatrix);
        mBankedSpinValueInDegrees = mPlayerSpinTracker.GetAccumulatedAngleInDegrees() + mBankedSpinValueInDegrees;
        mPlayerSpinTracker.Reset(skaterMatrix);
        mBoardSpinTracker.Reset(boardMatrix);
        mIsAccumulatingBothBoardAndPlayerSpin = true;
    }

    // Whole half turns of the combined spin, rounded up past AirThresholdFor180Spins.
    mMetric_PlayerSpin180Count = GetSpin180CountFromAngle(GetCombinedSpinValueInDegrees(), mScoring2_states.AirThresholdFor180Spins());

    // Flips: counted once the skater is upside down in a flip while an announced grab is held (the
    // direction comes from the air output; a flip that changes direction mid air is reported).
    if (GetPhysOutVar(physOut, Air, IsFlipping))
    {
        const rw::math::vpu::Vector3 skaterUpVector = skaterMatrix.yAxis;
        const bool isUpsideDown = rw::math::vpu::VecFloat(0.0f) > skaterUpVector.GetY();
        const int numFlips = GetPhysOutVar(mPhysOut, Air, IsFrontFlipping) ? 1 : -1;
        const bool isGrabbing = mAirScorable.IsValid() && mAirScorable.IsBeginningAnnounced()
                                && mAirScorable.GetScorableIDCategory() == eScorableIDCategory_GRABS;

        SCORING_WARNING((mMetric_NumPlayerFlips == 0) || (mMetric_NumPlayerFlips == numFlips), "[SCORING] Flip changed mid air? was %d now %d\n", mMetric_NumPlayerFlips, numFlips);
        if (isUpsideDown && isGrabbing)
            mMetric_NumPlayerFlips = numFlips;
    }

    const float spinInDegrees = (float)(180 * mMetric_PlayerSpin180Count);
    mHorizontalDistancePoints = mScoring2_states.AirHorizontalTravel().Evaluate(mMetric_HorizontalDistance) * mTransitionToAirPointScalar;
    mHeightToPeakPoints = mScoring2_states.AirHeightToPeak().Evaluate(mMetric_HeightToPeak) * mTransitionToAirPointScalar;
    mTotalHeightGainPoints = mScoring2_states.AirTotalHeightGain().Evaluate(mMetric_TotalHeightGain) * mTransitionToAirPointScalar;
    mPlayerSpinPoints = mScoring2_states.AirPlayerSpin().Evaluate(fabsf(spinInDegrees)) * mTransitionToAirPointScalar;
    mPlayerFlipPoints = mScoring2_states.AirPointsPerFlip() * (float)abs(mMetric_NumPlayerFlips) * mTransitionToAirPointScalar;

    // The total height gain is not added to the trick score (AddMetricToTrickScore ignores the ids).
    AddMetricToTrickScore(eScorableID_air_horizontal_distance, mHorizontalDistancePoints);
    AddMetricToTrickScore(eScorableID_air_height_to_peak, mHeightToPeakPoints);
    AddMetricToTrickScore(eScorableID_air_player_spin, mPlayerSpinPoints);
    AddMetricToTrickScore(eScorableID_air_player_flip, mPlayerFlipPoints);
    return mTotalHeightGainPoints + mPlayerFlipPoints + mPlayerSpinPoints + mHorizontalDistancePoints + mHeightToPeakPoints;
}

#undef SCORING_WARNING

/**
  \brief Keeps the air's first trick: while the air scorable is it, it is copied to mFirstScorable.
*/
// 0x82F8C5E0
void AirCollector::UpdateScorableList()
{
    if (mAirScorable.IsValid() && mTrickCount == 1)
        mFirstScorable = mAirScorable;
}

/**
  \brief Ends the air trick in progress, if any: announces its ending and ends it with its points.
*/
// 0x82F91CD0
void AirCollector::EndCurrentTrick()
{
    if (mAirScorable.IsValid())
    {
        mScoreHolder->AnnounceTrickEnding(mAirScorable);
        EndMetric(mAirScorable.GetScorableID(), mAirScorable.GetScore());
        UpdateScorableList();
    }
}

/**
  \brief Starts a new air trick in the air scorable.
  \param newScorableID           The trick's scorable.
  \param startTick               Simulation tick the trick started on.
  \param additionalMinTrickTime  Extra time the trick must last before it is announced.
*/
// 0x82F95278
void AirCollector::StartNewTrick(EScorableID newScorableID, unsigned int startTick, float additionalMinTrickTime)
{
    XCORE_ASSERT(IsValidScorableID(newScorableID));
    StartScorable(mAnimAnalysis.mAnimTrickData.mName2, newScorableID, mTransitionToAirPointScalar, &mAirScorable, startTick, additionalMinTrickTime);
    mScoreHolder->AttemptToAnnounceTrickBeginning(mAirScorable);

    // A grab held in the air is reported in the air period data.
    if (mAirScorable.GetScorableIDCategory() == eScorableIDCategory_GRABS)
        mGrabOccuredInAir = true;
    ++mTrickCount;
    UpdateScorableList();
}

/**
  \brief Converts the air trick in progress into another trick (one that consumes it): the new
         trick keeps the air's point scalar and starts now.
  \param newScorableID  The new trick's scorable.
*/
// 0x82F953F0
void AirCollector::ConvertToTrick(EScorableID newScorableID)
{
    XCORE_ASSERT(IsValidScorableID(newScorableID));
    Scorable oldScorable = mAirScorable;
    StartScorable(mAnimAnalysis.mAnimTrickData.mName2, newScorableID, mTransitionToAirPointScalar, &mAirScorable, TheSimulation::Get().GetGameTick(), 0.0f);
    mScoreHolder->ConvertTrick(oldScorable, mAirScorable);
    UpdateScorableList();
}

/**
  \brief Follows the animation's trick: ends, starts or converts the air trick when the animation's
         scorable changes, and scores grab time.
  \return The air trick's points so far.
*/
// 0x82F95550
float AirCollector::UpdateTricks()
{
    const EScorableID newScorableID = mAnimAnalysis.mScorableID;

    if (newScorableID != mAirScorable.GetScorableID())
    {
        if (!IsValidScorableID(newScorableID))
        {
            EndCurrentTrick();
            mAirScorable.Reset();
        }
        else if (IsValidScorableID(GetScorableIDConsumed(newScorableID)))
        {
            ConvertToTrick(newScorableID);
        }
        else
        {
            // A grab changing into another grab before it was announced (a tapped grab) carries its
            // start tick over; from the second such change on, the new grab must last longer.
            const bool isGrabTransition = mAirScorable.IsValid() && !mAirScorable.IsBeginningAnnounced()
                                          && mAirScorable.GetScorableIDCategory() == eScorableIDCategory_GRABS
                                          && GetScorableIDCategory(newScorableID) == eScorableIDCategory_GRABS;
            if (isGrabTransition)
            {
                float additionalMinTrickTime = 0.0f;
                ++mTweakedGrabSequenceCount;
                if (mTweakedGrabSequenceCount > 1)
                    additionalMinTrickTime = mScoring2_states.AdditionalMinTrickTimeForTappedGrabTransitions();
                StartNewTrick(newScorableID, mAirScorable.GetStartTick(), additionalMinTrickTime);
            }
            else
            {
                mTweakedGrabSequenceCount = 0;
                EndCurrentTrick();
                StartNewTrick(newScorableID, TheSimulation::Get().GetGameTick(), 0.0f);
            }
        }
    }

    mScoreHolder->UpdateActiveScorable(mAirScorable);
    UpdateScorableList();

    if (!mAirScorable.IsValid() || !mAirScorable.IsBeginningAnnounced())
        return 0.0f;

    // Grabs score by the time held.
    if (mAirScorable.GetScorableIDCategory() == eScorableIDCategory_GRABS)
    {
        const float timestep = GetPhysOutVar(mPhysOut, Physics, Timestep);
        mAirGrabTime = timestep + mAirGrabTime;
        mAirScorable.AwardExtraPoints(mScoring2_states.AirGrabTimeScore().Evaluate(mAirGrabTime) * timestep);
    }

    AddMetricToTrickScore(mAirScorable.GetScorableID(), mAirScorable.GetScore());
    return mAirScorable.GetScore();
}

/**
  \brief Whether the air counts toward an activity sequence: when already in one, after more than 5
         air frames, or when the animation does a trick.
  \param wasInSequence  Whether the skater was already in a sequence.
*/
// 0x82F8A670
bool AirCollector::IsActivitySequenceWorthy(bool wasInSequence) const
{
    return wasInSequence || mAirFrames > 5 || mAnimAnalysis.mAnimTrickData.mAnimTrickBits.mIsTrick;
}

/**
  \brief Fraction of the line timer an air uses up (AirLineCountdown).
*/
// 0x82F8C640
float AirCollector::GetLineDecrimentFraction() const
{
    return mScoring2_states.AirLineCountdown();
}

/**
  \brief Fraction of the momentum meter an air uses up (AirMomentumCountdown).
*/
// 0x82F8C650
float AirCollector::GetMomentumDecrimentFraction() const
{
    return mScoring2_states.AirMomentumCountdown();
}

/**
  \brief Writes the air's metrics and points to the scoring2 physics output.
*/
// 0x82F8A6B8
void AirCollector::FillPhysOut()
{
    mPhysOut->GetScoring2()->SetIsInState_Air(true);
    mPhysOut->GetScoring2()->SetInAirFrames(mAirFrames);
    mPhysOut->GetScoring2()->SetAirFirstScorableID(mFirstScorable.GetScorableID());
    mPhysOut->GetScoring2()->SetAirHorizontalDistance(mMetric_HorizontalDistance);
    mPhysOut->GetScoring2()->SetAirHorizontalDistancePoints(mHorizontalDistancePoints);
    mPhysOut->GetScoring2()->SetAirHeightToPeak(mMetric_HeightToPeak);
    mPhysOut->GetScoring2()->SetAirHeightToPeakPoints(mHeightToPeakPoints);
    mPhysOut->GetScoring2()->SetAirTotalHeightGain(mMetric_TotalHeightGain);
    mPhysOut->GetScoring2()->SetAirTotalHeightGainPoints(mTotalHeightGainPoints);
    mPhysOut->GetScoring2()->SetAirPlayerSpin180Count(mMetric_PlayerSpin180Count);
    mPhysOut->GetScoring2()->SetAirPlayerSpinRawAngleInDegrees(GetCombinedSpinValueInDegrees());
    mPhysOut->GetScoring2()->SetAirPlayerSpinPoints(mPlayerSpinPoints);
    mPhysOut->GetScoring2()->SetAirPlayerNumFlips(mMetric_NumPlayerFlips);
    mPhysOut->GetScoring2()->SetAirPlayerFlipPoints(mPlayerFlipPoints);
    mPhysOut->GetScoring2()->SetAirGrabTime(mAirGrabTime);
    mPhysOut->GetScoring2()->SetAirGrabOccured(mGrabOccuredInAir);
}

/**
  \brief Number of half turns in a spin, away from zero once past the threshold.
  \param angleInDegrees  The spin.
  \param threshold       Degrees added to the spin's size before counting (AirThresholdFor180Spins).
  \return                The signed number of 180 degree turns.
*/
// 0x82F8C660
int AirCollector::GetSpin180CountFromAngle(const float angleInDegrees, const float threshold)
{
    int spin180Count = (int)((fabsf(angleInDegrees) + threshold) * (1.0f / 180.0f));
    if (angleInDegrees < 0.0f)
        spin180Count = -spin180Count;
    return spin180Count;
}

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/**
  \brief Prints the air's state, metrics and points on the debug overlay.
  \param textX     Column of the text.
  \param outTextY  Row of the text; advanced by each line printed.
*/
// 0x82F8F910
void AirCollector::DebugDraw(int textX, int &outTextY) const
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    const char *stance = mStartedSwitched ? "Switch" : (mStartedFakie ? "Fakie" : "Regular");
    const char *launch = mStartedFromStationary ? "Stationary" : "Moving";
    const char *transition = mStartedFromManual ? "Manual" : (mStartedFromGrind ? "Grind" : "Normal");

    const float boardSpinInDegrees = mBoardSpinTracker.GetAccumulatedAngleInDegrees();
    float spinInDegrees;
    if (mIsAccumulatingBothBoardAndPlayerSpin)
        spinInDegrees = boardSpinInDegrees + mBankedSpinValueInDegrees;
    else
        spinInDegrees = (mPlayerSpinTracker.GetAccumulatedAngleInDegrees() + boardSpinInDegrees) + mBankedSpinValueInDegrees;

    overlay.PrintTextLine(textX, outTextY, "%1.2f: %s from %s %s", mTransitionToAirPointScalar, stance, launch, transition);
    overlay.PrintTextLine(textX, outTextY, "Spin: %d (%2.2fd) (%2.2f)", 180 * mMetric_PlayerSpin180Count, spinInDegrees, mPlayerSpinPoints);
    // Binary bug, kept: the format has four values, only three are passed.
    overlay.PrintTextLine(textX, outTextY, "Spin: (player=%2.2fd board=%2.2fd acc=%2.2fd) (%2.2f)",
                          mPlayerSpinTracker.GetAccumulatedAngleInDegrees(), mBoardSpinTracker.GetAccumulatedAngleInDegrees(),
                          mBankedSpinValueInDegrees);

    const Sk8::Physics::PhysOut_Air *air = mPhysOut->GetAir();
    const char *flipDirection;
    if (air->GetIsFlipping())
        flipDirection = air->GetIsFrontFlipping() ? "FrontFlipping" : "BackFlipping";
    else
        flipDirection = air->GetIsFrontFlipping() ? "FLIPERROR" : "";

    const rw::math::vpu::Vector3 skaterUpVector = GetPhysOutVar(mPhysOut, Skeleton, SkeletonRootMatrix).yAxis;
    const int numFlips = air->GetIsFrontFlipping() ? 1 : -1;
    const bool isUpsideDown = rw::math::vpu::VecFloat(0.0f) > skaterUpVector.GetY();
    const bool isGrabbing = mAirScorable.IsValid() && mAirScorable.IsBeginningAnnounced()
                            && mAirScorable.GetScorableIDCategory() == eScorableIDCategory_GRABS;
    overlay.PrintTextLine(textX, outTextY, "Player Flips: %d (%d%s%s) (%2.2f) %s", mMetric_NumPlayerFlips, numFlips,
                          isUpsideDown ? "D" : "U", isGrabbing ? "G" : "", mPlayerFlipPoints, flipDirection);

    overlay.PrintTextLine(textX, outTextY, "Horizontal Distance: %2.2f (%2.2f)", mMetric_HorizontalDistance, mHorizontalDistancePoints);
    overlay.PrintTextLine(textX, outTextY, "Height to Peak: %2.2f (%2.2f)", mMetric_HeightToPeak, mHeightToPeakPoints);
    overlay.PrintTextLine(textX, outTextY, "Total Height Gain: %2.2f (%2.2f)", mMetric_TotalHeightGain, mTotalHeightGainPoints);
    overlay.PrintTextLine(textX, outTextY, "Grab: %2.2fs", mAirGrabTime);
    if (mAirScorable.IsValid())
        overlay.PrintTextLine(textX, outTextY, "Trick '%s': %2.2f", mAirScorable.GetTrickScoringSettings().GetTrickName(), mAirScorable.GetScore());
    overlay.PrintTextLine(textX, outTextY, "Total Trick Points : %2.2f", mTotalTrickPoints);
}

} // namespace Score
} // namespace Sk8
