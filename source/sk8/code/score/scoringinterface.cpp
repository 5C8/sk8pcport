// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Queries of a skater's scoring state (PhysOut_Scoring2) for the challenges and missions: tricks,
/// air, grinds, powerslides and manuals in progress or just completed, their metrics and sequences.

#include "scoringinterface.h"

#include "be/missions/be_missionmanager.h"
#include "be/missions/be_skatemission.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/phystypes.h"
#include "rw/math/fpu/scalar.h"

namespace Sk8 {
namespace Score {

/*
    Every query takes the skater's PhysOut and reads its Scoring2 block (filled by the score2 module).
*/
/// Whether the skater is doing a trick.
// 0x82F82108
bool IsInACurrentTrick(const Sk8::Physics::PhysOut *physOut)
{
    return GetPhysOutVar(physOut, Scoring2, ActiveTricks).GetNumEntries() > 0;
}


/// (Any of the up to four tricks in progress at once, e.g. a grab during a flip.)
/// Whether one of the skater's active tricks is of type trickType.
// 0x82F82130
bool IsDoingATrickOfType(const Sk8::Physics::PhysOut *physOut, ETrickType trickType)
{
    const Sk8::Quicklist<Scorable, 4> &activeTricks = GetPhysOutVar(physOut, Scoring2, ActiveTricks);
    const int numActiveTricks = activeTricks.GetNumEntries();

    for (int i = 0; i < numActiveTricks; ++i)
    {
        if (activeTricks.GetByIndex(i).GetTrickType() == trickType)
        {
            return true;
        }
    }
    return false;
}


/// (Landed, converted into another one or ended by a wipeout.)
/// Whether a trick ended this frame.
// 0x82F82210
bool WasTrickCompleted(const Sk8::Physics::PhysOut *physOut)
{
    return GetPhysOutVar(physOut, Scoring2, TricksEnded).GetNumEntries() > 0;
}

/// The type of the trick that ended this frame (WasTrickCompleted must be true).
// 0x82F82238
ETrickType GetCompletedTrick_TrickType(const Sk8::Physics::PhysOut *physOut)
{
    const Sk8::Quicklist<Scorable, 4> &tricksEnded = GetPhysOutVar(physOut, Scoring2, TricksEnded);

    if (tricksEnded.GetNumEntries() > 0)
    {
        return tricksEnded.GetByIndex(0).GetTrickType();
    }
    else
    {
        XCORE_ASSERT(0);
        return eTrickTypeNone;
    }
}

/// The trick index of the trick that ended this frame, or -1 (none, or not in the trick database).
// 0x82F822F8
int GetCompletedTrick_TrickIndex(const Sk8::Physics::PhysOut *physOut)
{
    const Sk8::Quicklist<Scorable, 4> &tricksEnded = GetPhysOutVar(physOut, Scoring2, TricksEnded);

    if (tricksEnded.GetNumEntries() > 0)
    {
        return tricksEnded.GetByIndex(0).GetTrickIndex();
    }
    return -1;
}

/// Whether an air ended this frame (landed or
/// wiped out).
// 0x82F7FFD8
bool JustFinishedAir(const Sk8::Physics::PhysOut *physOut)
{
    return GetPhysOutVar(physOut, Scoring2, AirFinished);
}

// 0x82F7FFE8
bool IsInAirState(const Sk8::Physics::PhysOut *physOut)
{
    return GetPhysOutVar(physOut, Scoring2, IsInState_Air);
}

// 0x82F7FFF8
bool GetCurrentAir_Metric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric, float &outValue)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, IsInState_Air));

    // A metric of the air the skater is in (IsInAirState must be true): horizontal distance, height
    // to the peak, degrees of spin or time in the air; false (asserts) for another metric type.
    // The value is the one so far: GetCompletedAirMetric gives the final one on landing.
    switch (metric)
    {
        // Distance from the take-off point.
        case eTrickMetricTypeDistanceOverall:
            outValue = GetPhysOutVar(physOut, Scoring2, AirHorizontalDistance);
            return true;

        // Height of the peak above the take-off point.
        case eTrickMetricTypeHeight:
            outValue = GetPhysOutVar(physOut, Scoring2, AirHeightToPeak);
            return true;

        // The skater's spin so far, in whole 180 degree turns.
        case eTrickMetricTypePlayerYaw:
            outValue = static_cast<float>(180 * GetPhysOutVar(physOut, Scoring2, AirPlayerSpin180Count));
            return true;

        // Time in the air, in seconds.
        case eTrickMetricTypeTime:
            outValue = GetPhysOutVar(physOut, Scoring2, InAirFrames) * kUpdateTime;
            return true;

        // The other metrics (height gain, flips) are only known once the air is over
        // (GetCompletedAirMetric); a challenge asking for them in the air is a bug.
        // So is any other metric type.
        default:
            XCORE_ASSERT_MSG(false, "Unexpected metric type %u used in Challenge!\n", metric);
            return false;
    }
}


// 0x82F80190
float GetCompletedAirGrabTime(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
    return GetPhysOutVar(physOut, Scoring2, AirFinishedData).mGrabTime;
}


/// (JustFinishedAir must be true, as for every GetCompletedAir query.)
/// The air time of the air that ended this frame, in seconds.
// 0x82F80200
float GetCompletedAirTime(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
    return GetPhysOutVar(physOut, Scoring2, AirFinishedData).mInAirFrames * kUpdateTime;
}


/**
  The spin is counted in half turns (mPlayerSpin180Count), so the result is a multiple of 180.
*/
/// The skater's spin in the air that ended this frame, in whole 180 degree turns.
// 0x82F802A0
int GetCompletedAirDegreesOfSpin(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
    return 180 * GetPhysOutVar(physOut, Scoring2, AirFinishedData).mPlayerSpin180Count;
}


/// The number of flips the skater did in the air that ended this frame.
/// (The player's own flips, not the board's.)
// 0x82F80318
int GetCompletedAirNumFrontFlips(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
    return GetPhysOutVar(physOut, Scoring2, AirFinishedData).mPlayerNumFlips;
}


/// The height of the peak of the air that ended this frame,
/// above its take-off point.
// 0x82F80388
float GetCompletedAirHeight(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
    return GetPhysOutVar(physOut, Scoring2, AirFinishedData).mHeightToPeak;
}


/// The horizontal distance from the take-off point to the landing
/// of the air that ended this frame.
// 0x82F803F8
float GetCompletedAirHorizontalDistance(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
    return GetPhysOutVar(physOut, Scoring2, AirFinishedData).mHorizontalDistance;
}


/// The height the skater gained from the take-off to the landing
/// of the air that ended this frame (a step up).
// 0x82F80468
float GetCompletedAirHeightGain(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
    return GetPhysOutVar(physOut, Scoring2, AirFinishedData).mTotalHeightGain;
}


/// A metric of the air that ended this frame (JustFinishedAir must be true): horizontal distance,
/// height, height gain, spin, flips or time; 0 for another metric type (asserts).
// 0x82F804D8
float GetCompletedAirMetric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, AirFinished));
    float value;

    switch (metric)
    {
        case eTrickMetricTypeDistanceOverall:
            value = GetCompletedAirHorizontalDistance(physOut);
            break;

        case eTrickMetricTypeHeight:
            value = GetCompletedAirHeight(physOut);
            break;

        case eTrickMetricTypeStepUp:
            value = GetCompletedAirHeightGain(physOut);
            break;

        case eTrickMetricTypePlayerYaw:
            value = static_cast<float>(GetCompletedAirDegreesOfSpin(physOut));
            break;

        case eTrickMetricTypePlayerPitch:
            value = static_cast<float>(GetCompletedAirNumFrontFlips(physOut));
            break;

        case eTrickMetricTypeTime:
            value = GetCompletedAirTime(physOut);
            break;

        default:
            XCORE_ASSERT_MSG(false, "Unexpected metric type %u requested on air complete!\n", metric);
            value = 0.0f;
    }
    return value;
}


/// The length of the grind that ended this frame.
// 0x82F80660
float GetCompletedGrindDistance(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, JustFinishedGrind));
    return GetPhysOutVar(physOut, Scoring2, FinishedGrindLength);
}


/// A metric of the grind that ended this frame: only its distance.
// 0x82F806D0
float GetCompletedGrindMetric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, JustFinishedGrind));

    if (metric == eTrickMetricTypeDistanceAccumulated)
    {
        return GetCompletedGrindDistance(physOut);
    }
    else
    {
        // A grind has no other metric.
        XCORE_ASSERT_MSG(false, "Unexpected metric type %u requested on grind complete!\n", metric);
        return 0.0f;
    }
}


/// The length of the powerslide that ended this frame
/// (JustFinishedPowerslide must be true).
// 0x82F807A8
float GetCompletedPowerslideDistance(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, JustFinishedPowerslide));
    return GetPhysOutVar(physOut, Scoring2, FinishedPowerslideLength);
}


/// A metric of the powerslide that ended this frame: only its distance.
// 0x82F80818
float GetCompletedPowerslideMetric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, JustFinishedPowerslide));

    if (metric == eTrickMetricTypeDistanceAccumulated)
    {
        return GetCompletedPowerslideDistance(physOut);
    }
    else
    {
        // A powerslide has no other metric (its time is not
        // measured).
        XCORE_ASSERT_MSG(false, "Unexpected metric type %u requested on powerslide complete!\n", metric);
        return 0.0f;
    }
}


/// The length of the manual that ended this frame
/// (JustFinishedManual must be true).
// 0x82F808F0
float GetCompletedManualDistance(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, JustFinishedManual));
    return GetPhysOutVar(physOut, Scoring2, FinishedManualLength);
}


/// A metric of the manual that ended this frame: only its distance.
// 0x82F80960
float GetCompletedManualMetric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, JustFinishedManual));

    if (metric == eTrickMetricTypeDistanceAccumulated)
    {
        return GetCompletedManualDistance(physOut);
    }
    else
    {
        // A manual has no other metric (its time is not
        // measured).
        XCORE_ASSERT_MSG(false, "Unexpected metric type %u requested on manual complete!\n", metric);
        return 0.0f;
    }
}


/// A metric (in outValue) of the air that ended this frame, or of the air the skater is in;
/// false (and 0) when the skater is neither landing nor in the air.
// 0x82F82370
bool GetCompletedTrick_Metric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric, float &outValue)
{
    if (GetPhysOutVar(physOut, Scoring2, AirFinished))
    {
        outValue = GetCompletedAirMetric(physOut, metric);
        return true;
    }
    else if (GetPhysOutVar(physOut, Scoring2, IsInState_Air))
    {
        return GetCurrentAir_Metric(physOut, metric, outValue);
    }

    XCORE_SPAM("GetCompletedTrick_Metric() called by challenge - should be changed to collection complete!\n");
    outValue = 0.0f;
    return false;
}

/// The length of the grind in progress, or of the one that ended if that was longer.
// 0x82F82458
float GetCompletedTrick_GrindDistance(const Sk8::Physics::PhysOut *physOut)
{
    return rw::math::fpu::Max(GetPhysOutVar(physOut, Scoring2, CurrentGrindLength), GetPhysOutVar(physOut, Scoring2, FinishedGrindLength));
}


/// (The first trick begun of the ones in progress.)
/// The type of the skater's first active trick (IsInACurrentTrick must be true).
// 0x82F82478
ETrickType GetCurrentTrick_TrickType(const Sk8::Physics::PhysOut *physOut)
{
    const Sk8::Quicklist<Scorable, 4> &activeTricks = GetPhysOutVar(physOut, Scoring2, ActiveTricks);
    XCORE_ASSERT(activeTricks.GetNumEntries() > 0);
    return activeTricks.GetByIndex(0).GetTrickType();
}


// 0x82F80A38
bool IsSkaterGrinding(const Sk8::Physics::PhysOut *physOut)
{
    return GetPhysOutVar(physOut, Scoring2, IsInState_Grinding);
}

// 0x82F80A48
bool IsInACurrentSequence(const Sk8::Physics::PhysOut *physOut)
{
    return GetPhysOutVar(physOut, Scoring2, InSequence);
}

// 0x82F80A58
bool HasPatternMatched(const Sk8::Physics::PhysOut *physOut, unsigned int patternIndex)
{
    XCORE_ASSERT(patternIndex < TrickPatternMatcherGroup::MAX_TRICK_PATTERNS_ACTIVE);

    // Whether trick pattern patternIndex matched the sequence that ended this frame or the one in
    // progress.

    bool matched = false;

    if (GetPhysOutVar(physOut, Scoring2, SequenceCompleted))
    {
        matched = GetPhysOutVar(physOut, Scoring2, FinishedSequencePatternMatches).DidMatch[patternIndex];
    }

    if (GetPhysOutVar(physOut, Scoring2, InSequence))
    {
        matched |= GetPhysOutVar(physOut, Scoring2, CurrentSequencePatternMatches).DidMatch[patternIndex];
    }
    return matched;
}

// 0x82F80B08
bool WasSequenceCompleted(const Sk8::Physics::PhysOut *physOut)
{
    return GetPhysOutVar(physOut, Scoring2, SequenceCompleted);
}

// 0x82F82538
unsigned char GetCompletedSequence_TrickTypeCount(const Sk8::Physics::PhysOut *physOut, ETrickType trickType)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, SequenceCompleted));
    // How many tricks of type trickType the sequence that ended this frame had.
    return static_cast<unsigned char>(GetPhysOutVar(physOut, Scoring2, TrickTypesInCompletedSequence).GetCount(trickType));
}

/// Hands the sequence that ended this frame to the SKATE game mission.
// 0x82F80B18
bool AddCompletedSkateSequence(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, SequenceCompleted));
    return Sk8::BE::MissionBackEndManager::GetSkateMission()->AddSkateSequence(GetPhysOutVar(physOut, Scoring2, FinishedSequenceStoredTrickCount), GetPhysOutVar(physOut, Scoring2, FinishedSequenceScorables));
}


/// (The mission compares them with the trick types its opponent
/// has to match.)
/// Hands the trick types of the sequence that ended this frame to the SKATE game mission.
// 0x82F80BB0
bool AddCompletedSkateSequenceType(const Sk8::Physics::PhysOut *physOut)
{
    XCORE_ASSERT(GetPhysOutVar(physOut, Scoring2, SequenceCompleted));
    return Sk8::BE::MissionBackEndManager::GetSkateMission()->AddSkateSequenceType(GetPhysOutVar(physOut, Scoring2, FinishedSequenceStoredTrickCount), GetPhysOutVar(physOut, Scoring2, FinishedSequenceScorables));
}



/// Whether the skater wiped out this frame (the line
/// and the sequence in progress are lost).
// 0x82F80C48
bool HasJustWipedOut(const Sk8::Physics::PhysOut *physOut)
{
    return GetPhysOutVar(physOut, Scoring2, JustWipedOut);
}

} // namespace Score
} // namespace Sk8
