// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ScoreHolder: the session, line, sequence, air sequence and trick scores of one player.

#ifndef SCORE_SCORE2_NURSARY_SCOREHOLDER_H
#define SCORE_SCORE2_NURSARY_SCOREHOLDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "score/score2/types/sequence.h"
#include "score/score2/types/toolkit.h"
#include "util/simpledatastructures.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

class Sequence;

/// Holds a player's running scores (session, line, sequence, air sequence, current trick), the
/// per-frame lists of tricks begun, ended and converted, and the per-line/per-sequence trick counts
/// used for repetition penalties; banks the scores as tricks, sequences and lines end.
class ScoreHolder
{
    friend class Score2DebugDraw;   // DoIt prints the raw sequence score parts

    Sk8::Physics::PhysOut *mPhysOut;
    Sequence *mSequence;
    Attrib::Gen::scoring2_general mScoring2_general;
    float mSessionScore;
    float mLineScore;
    float mSequenceScore;
    float mBankedSequenceScore;
    float mAirSequenceScore;
    float mAirSequenceScorePending;
    float mTrickScore;
    int mInitialSequenceScore;
    Sk8::Quicklist<Scorable,4> mTricksBegun;
    Sk8::Quicklist<Scorable,4> mTricksEnded;
    Sk8::Quicklist<Scorable,4> mTricksConvertedFrom;
    Sk8::Quicklist<Scorable,4> mTricksConvertedTo;
    Sk8::Histogram<enum EScorableID,139> mLineAccumulator;
    Sk8::Histogram<enum EScorableID,139> mTricksInSequence;
    Sk8::Histogram<enum ETrickType,12> mTrickTypesInSequence;
    AirPeriodData mPendingAirPeriodData;
    unsigned int mAirSequenceRewardPendingFrameCount;
    bool mAirSequenceRewardPending;

public:
    ScoreHolder(Sk8::Physics::PhysOut *physOut);

    ~ScoreHolder();

    void StartUpdate();

    void Reset();

    // 0x82F89F20
    Sequence *GetSequence()
    {
        return mSequence;
    }

    const Sequence *GetSequence() const;

    float GetSessionScore() const;

    float GetLineScore() const;

    // 0x82F89F30
    float GetSequenceScore() const
    {
        return mAirSequenceScorePending + mAirSequenceScore + mSequenceScore;
    }

    // 0x82F89F50
    float GetAirSequenceScore() const
    {
        return mAirSequenceScore;
    }

    // 0x82F89F60
    float GetAirSequenceScorePending() const
    {
        return mAirSequenceScorePending;
    }

    // 0x82F89F70
    float GetTrickScore() const
    {
        return mTrickScore;
    }

    // 0x82F89F80
    float GetFloatHUDSequenceScore() const
    {
        return mTrickScore + mAirSequenceScorePending + mAirSequenceScore + mSequenceScore;
    }

    // 0x82F89FA8
    int GetIntSessionScore() const
    {
        return (int)mSessionScore;
    }

    // 0x82F89FC8
    int GetIntLineScore() const
    {
        return (int)mLineScore;
    }

    // 0x82F89FE8
    int GetIntSequenceScore() const
    {
        return (int)GetSequenceScore();
    }

    // 0x82F8A020
    int GetIntTrickScore() const
    {
        return (int)mTrickScore;
    }

    // 0x82F8A040
    int GetHUDSequenceScore() const
    {
        return GetIntSequenceScore() + GetIntTrickScore();
    }

    void ClearTrickScore();

    void EndSequence(float adjustedSequenceScore, bool isLineTimerActive);

    void AddToTrickScore(EScorableID s, float points);

    void EndTrick(EScorableID s, float points);

    void EndAirTrick(EScorableID s, float points);

    void EndLine();

    // 0x82F8A090
    const Sk8::Quicklist<Scorable,4> &GetTricksBegun() const
    {
        return mTricksBegun;
    }

    // 0x82F8A0A0
    const Sk8::Quicklist<Scorable,4> &GetTricksEnded() const
    {
        return mTricksEnded;
    }

    // 0x82F8A0B0
    const Sk8::Quicklist<Scorable,4> &GetTricksConvertedFrom() const
    {
        return mTricksConvertedFrom;
    }

    // 0x82F8A0C0
    const Sk8::Quicklist<Scorable,4> &GetTricksConvertedTo() const
    {
        return mTricksConvertedTo;
    }

    // 0x82F8B6E0
    void ResetTricksBegun()
    {
        mTricksBegun.Reset();
    }

    // 0x82F8B6F0
    void ResetTricksEnded()
    {
        mTricksEnded.Reset();
    }

    // 0x82F8B700
    void ResetTricksConverted()
    {
        mTricksConvertedFrom.Reset();
        mTricksConvertedTo.Reset();
    }

    // 0x82F8B718
    void ResetPerFrameLists()
    {
        ResetTricksBegun();
        ResetTricksEnded();
        ResetTricksConverted();
        mSequence->ResetActiveScorables();      // sequence.cpp, inlined by link-time code generation
    }

    void AttemptToAnnounceTrickBeginning(Scorable &scorable);

    void AnnounceTrickEnding(Scorable &scorable);

    void UpdateActiveScorable(Scorable &scorable);

    void ConvertTrick(Scorable &oldTrick, Scorable &newTrick);

    void Wipeout();

    void StartAirSequence();

    void EndAirSequence(const AirPeriodData &airPeriodData);

    // 0x82F8A0D0
    bool IsAirSequenceRewardPending() const
    {
        return mAirSequenceRewardPending;
    }

    void RewaredAirSequence(float pointScalar);

    bool CheckForAirSequenceReward();

    float CalcPointPenalty(EScorableID s) const;

    void FillPhysOut();

private:
    void EndTrickGeneric(EScorableID s);
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_NURSARY_SCOREHOLDER_H
