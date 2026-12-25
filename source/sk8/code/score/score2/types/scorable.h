// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scorable: one trick being scored in a line (its scoring settings, score, start tick and announcements).

#ifndef SCORE_SCORE2_TYPES_SCORABLE_H
#define SCORE_SCORE2_TYPES_SCORABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "publictypes.h"
#include "score/trickscoringsettings.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

/// A trick in progress or done in a scoring line: its trick scoring settings, points (with rate and point
/// scalars), start tick and minimum time, whether it was announced, and how it started (tap, switch, fakie).
class Scorable
{
    TrickScoringSettings mTrickScoringSettings;
    float mPointRateScalar;
    float mPointScalar;
    float mScore;
    unsigned int mStartTick;
    unsigned int mMinTrickTimeInTicks;
    bool mIsBeginningAnnounced;
    bool mIsEndingAnnounced;
    bool mWasATapTrick;
    bool mStartedSwitched;
    bool mStartedFakie;

public:
    Scorable();

    ~Scorable();

    void Reset();

    void Init(const char *name, float pointScalar, const Sk8::Physics::PhysOut *physOut, unsigned int startTick, float additionalMinTrickTime);
#if defined(SK8_ONLINE_ON)
    // PC online (port/online/game/turns.cpp): a scorable of a trick given by its index alone, as another console's
    // S.K.A.T.E. sequence reaches this one's mission.
    void InitFromTrickIndex(unsigned int trickIndex)
    {
        Reset();
        mTrickScoringSettings.LookupTrick(trickIndex);
    }
#endif

    void AnnounceBeginning();

    void AnnounceEnding();

    void AnnounceConvertedFrom();

    void AnnounceConvertedTo();

    bool IsReadyToBeAnnounced() const;

    void AwardExtraPoints(float points);

    // 0x82F894F0
    int GetRawBaseScore() const
    {
        return mTrickScoringSettings.GetBaseScore();
    }

    // 0x82D55660
    float GetScore() const
    {
        return mScore;
    }

    // 0x82F89560
    float GetPointRateScalar() const
    {
        return mPointRateScalar;
    }

    float GetPointScalar() const;

    // 0x827EDBE8
    EScorableID GetScorableID() const
    {
        return mTrickScoringSettings.GetScorableID();
    }

    // 0x82F8DAA8
    EScorableIDCategory GetScorableIDCategory() const
    {
        return Score::GetScorableIDCategory(GetScorableID());
    }

    // 0x82F7FF18
    ETrickType GetTrickType() const
    {
        return Score::GetTrickType(GetScorableID());
    }

    // 0x82F8B4D0
    bool IsValid() const
    {
        return mTrickScoringSettings.IsValid() && static_cast<unsigned int>(mTrickScoringSettings.GetScorableID()) <= eScorableID_nofoot_air;
    }

    // 0x82F7FF40
    int GetTrickIndex() const
    {
        return mTrickScoringSettings.GetTrickIndexAsInt();
    }

    // 0x82F89570
    unsigned int GetStartTick() const
    {
        return mStartTick;
    }

    // 0x82D55670
    const TrickScoringSettings &GetTrickScoringSettings() const
    {
        return mTrickScoringSettings;
    }

    // 0x82F89580
    bool IsBeginningAnnounced() const
    {
        return mIsBeginningAnnounced;
    }

    // 0x82F89590
    bool IsEndingAnnounced() const
    {
        return mIsEndingAnnounced;
    }

    // 0x82D55678
    bool WasATapTrick() const
    {
        return mWasATapTrick;
    }

    // 0x82D55688
    bool StartedSwitched() const
    {
        return mStartedSwitched;
    }

    // 0x82D55698
    bool StartedFakie() const
    {
        return mStartedFakie;
    }

private:
    float CalculateBaseScore() const;

    void AwardBaseScore();
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_TYPES_SCORABLE_H
