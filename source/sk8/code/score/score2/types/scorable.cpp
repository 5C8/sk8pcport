// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scorable: one trick being scored (looked up in the trick database, timed and announced).

#include "scorable.h"

#include "generated/attribsys/classes/scoring2_general.h"
#include "main/sk8units.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_animation.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace Score {

// 0x82F8B508
Scorable::Scorable()
{
    Reset();
}

// 0x82F89BC8
Scorable::~Scorable()
{
}

// 0x82F89BD0
void Scorable::Reset()
{
    mTrickScoringSettings.Reset();
    mPointRateScalar = 0.0f;
    mStartTick = 0;
    mPointScalar = 0.0f;
    mMinTrickTimeInTicks = 0;
    mScore = 0.0f;
    mIsBeginningAnnounced = false;
    mIsEndingAnnounced = false;
    mWasATapTrick = false;
    mStartedSwitched = false;
    mStartedFakie = false;
}

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
/// Prints a scoring warning (the failed expression, then the message) when expr is false.
#define SCORING_WARNING(expr, ...) if (!(expr)) { XCORE_PRINT("Scoring", "[Scoring][WARNING] (%s): ", #expr); XCORE_PRINT("Scoring", __VA_ARGS__); }

/// Starts scoring trick name (looked up in the trick database) from startTick with points scaled by pointScalar;
/// it can be announced after its minimum time plus additionalMinTrickTime seconds.
// 0x82F8DBF8
void Scorable::Init(const char *name, float pointScalar, const Sk8::Physics::PhysOut *physOut, unsigned int startTick, float additionalMinTrickTime)
{
    mIsBeginningAnnounced = false;
    mIsEndingAnnounced = false;
    mWasATapTrick = false;
    mStartedSwitched = GetPhysOutVar(physOut, Animation, IsRidingSwitch);
    mStartedFakie = GetPhysOutVar(physOut, Animation, IsRidingFakie);
    mPointScalar = pointScalar;
    mScore = 0.0f;
    mStartTick = startTick;
    mTrickScoringSettings.LookupTrick(name);

    if (mTrickScoringSettings.IsValid())
    {
        // The point rate (points per second of a held trick) grows with the trick's base score.
        const Sk8::PointNegGraphData8 &pointRateGraph = TheGlobalAttributeCollection::Get().scoring2_general_default->PointRateScalarVsBaseScore();
        mPointRateScalar = mPointScalar * pointRateGraph.Evaluate(static_cast<float>(mTrickScoringSettings.GetBaseScore()));
        mMinTrickTimeInTicks = static_cast<unsigned int>((mTrickScoringSettings.GetMinTrickTime() + additionalMinTrickTime) * kfUpdateHz);
    }
    else
    {
        SCORING_WARNING(0, "Invalid scorable assigned for trick '%s'\n", name);
        mPointRateScalar = 0.0f;
        mMinTrickTimeInTicks = 0;
    }
}

/// Whether the trick can be announced now: valid, not announced yet and held for its minimum time.
// 0x82F8DE30
bool Scorable::IsReadyToBeAnnounced() const
{
    if (mIsBeginningAnnounced || !mTrickScoringSettings.IsValid())
    {
        return false;
    }
    const unsigned int currentTick = TheSimulation::Get().GetGameTick();
    XCORE_ASSERT(currentTick >= mStartTick);

    bool isReady = true;
    if (currentTick - mStartTick < mMinTrickTimeInTicks)
    {
        isReady = false;
    }
    return isReady;
}

/**
  \brief Announces the start of the trick (held for its minimum time) and awards its base score; the
         point rate then adds points while it is held (AwardExtraPoints).
*/
// 0x82F91798
void Scorable::AnnounceBeginning()
{
    XCORE_ASSERT(!mIsBeginningAnnounced);
    mIsBeginningAnnounced = true;
    AwardBaseScore();
}

/// Announces the end of the trick; one that ends before its beginning was announced was a tap trick.
// 0x82F91820
void Scorable::AnnounceEnding()
{
    XCORE_ASSERT(!mIsEndingAnnounced);
    XCORE_ASSERT(mWasATapTrick == false);

    if (!mIsBeginningAnnounced)
    {
        mWasATapTrick = true;
        AwardBaseScore();
    }
    mIsEndingAnnounced = true;
}

/// Ends the trick because it turned into another one (no score of its own).
// 0x82F89C48
void Scorable::AnnounceConvertedFrom()
{
    XCORE_ASSERT(!mIsEndingAnnounced);
    XCORE_ASSERT(mWasATapTrick == false);
    mIsEndingAnnounced = true;
}

/// Starts the trick that another one turned into: announced at once, with its base score.
// 0x82F91900
void Scorable::AnnounceConvertedTo()
{
    XCORE_ASSERT(!mIsBeginningAnnounced);
    mIsBeginningAnnounced = true;
    AwardBaseScore();
}

/// The trick's base score times the point scalar (and the tap trick scalar for a tap trick).
// 0x82F8DF20
float Scorable::CalculateBaseScore() const
{
    const float baseScore = static_cast<float>(mTrickScoringSettings.GetBaseScore()) * mPointScalar;

    if (mWasATapTrick)
    {
        return TheGlobalAttributeCollection::Get().scoring2_general_default->TapTrickPointScalar() * baseScore;
    }
    return baseScore;
}

// 0x82F8E020
void Scorable::AwardBaseScore()
{
    mScore += CalculateBaseScore();
}

/// Adds points (scaled by the point rate) to the score.
// 0x82F89CE8
void Scorable::AwardExtraPoints(float points)
{
    mScore += mPointRateScalar * points;
}

} // namespace Score
} // namespace Sk8
