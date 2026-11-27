// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Scoring2: physics output of the score2 trick scoring system.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_SCORING2_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_SCORING2_H

#if defined _MSC_VER
    #pragma once
#endif

#include "score/score2/types/toolkit.h"
#include "util/simpledatastructures.h"
#include "physics/output/data/physout_air.h"
#include "score/scoredebug.h"

namespace Sk8 {
namespace Physics {

/// Physics output of the score2 trick scoring system: line, session, sequence and trick scores, line timer
/// and momentum meter values, grind, manual and powerslide lengths, air statistics (distance, height,
/// spin, flips, grab time), banked points, the lists of tricks begun, ended, converted and active, the
/// trick and trick type histograms and pattern matches of the current and finished sequences, and the
/// air period data. Get/Set accessors for every member; Reset restores the defaults.
struct PhysOut_Scoring2
{
private:
    int mLineScore;
    int mSessionScore;
    int mSequenceScore;
    int mTrickScore;
    int mWipedoutTrickScore;
    int mHUDSequenceScore;
    int mPreMultipliedHUDSequenceScore;
    float mLineTimerSeconds;
    int mLineTimerPoints;
    float mMomentumMeterSeconds;
    int mMomentumMeterPoints;
    float mMomentumMeterMultiplier;
    float mCurrentGrindLength;
    float mFinishedGrindLength;
    int mInAirFrames;
    float mManualLength;
    float mPowerslideLength;
    float mFinishedManualLength;
    float mFinishedPowerslideLength;
    unsigned int mFinishedSequenceTrickCount;
    unsigned int mFinishedSequenceTappedTrickCount;
    unsigned int mFinishedSequenceStoredTrickCount;
    unsigned int mFinishedSequenceStartVisualGameTick;
    unsigned int mFinishedSequenceStartSimGameTick;
    unsigned int mFinishedSequenceReplayStartFrameNumber;
    unsigned int mFinishedSequenceScore;
    unsigned int mCurrentSequenceTrickCount;
    unsigned int mCurrentSequenceStoredTrickCount;
    unsigned int mLiveCappedSequenceTrickCount;
    float mAirHorizontalDistance;
    float mAirHorizontalDistancePoints;
    float mAirHeightToPeak;
    float mAirHeightToPeakPoints;
    float mAirTotalHeightGain;
    float mAirTotalHeightGainPoints;
    float mAirPlayerSpinPoints;
    float mAirPlayerFlipPoints;
    float mAirGrabTime;
    int mAirPlayerSpin180Count;
    float mAirPlayerSpinRawAngleInDegrees;
    int mAirPlayerNumFlips;
    int mBankedPointChangeThisFrame;
    int mAudioBankedPointChange;
    float mDistanceTravelledThisFrame;
    Sk8::Score::EScorableID mAirFirstScorableID;
    Sk8::Quicklist<Sk8::Score::Scorable,4> mTricksBegun;
    Sk8::Quicklist<Sk8::Score::Scorable,4> mTricksEnded;
    Sk8::Quicklist<Sk8::Score::Scorable,4> mTricksConvertedFrom;
    Sk8::Quicklist<Sk8::Score::Scorable,4> mTricksConvertedTo;
    Sk8::Quicklist<Sk8::Score::Scorable,4> mActiveTricks;
    Sk8::Histogram<enum Sk8::Score::EScorableID,139> mTricksInCurrentSequence;
    Sk8::Histogram<enum Sk8::Score::ETrickType,12> mTrickTypesInCurrentSequence;
    Sk8::Histogram<enum Sk8::Score::EScorableID,139> mTricksInCompletedSequence;
    Sk8::Histogram<enum Sk8::Score::ETrickType,12> mTrickTypesInCompletedSequence;
    Sk8::Score::TrickPatternMatcherGroup::MatchResults mFinishedSequencePatternMatches;
    Sk8::Score::TrickPatternMatcherGroup::MatchResults mCurrentSequencePatternMatches;
    Sk8::Quicklist<Sk8::Score::Scorable,4> mFinishedSequenceScorables;
    Sk8::Quicklist<Sk8::Score::Scorable,4> mCurrentSequenceScorables;
    Sk8::Score::AirPeriodData mAirFinishedData;
    bool mLineTimerFinished;
    bool mMomentumMeterFinished;
    bool mSequenceCompleted;
    bool mSequenceBegun;
    bool mInSequence;
    bool mJustWipedOut;
    bool mJustFinishedGrind;
    bool mJustFinishedManual;
    bool mJustFinishedPowerslide;
    bool mIsInState_Grinding;
    bool mIsInState_Ground;
    bool mIsInState_Air;
    bool mIsInState_Other;
    bool mWipeoutInterruptedTrick;
    bool mJustTookOff;
    bool mAirFinished;
    bool mAirGrabOccured;
    bool mJustReactivatedScoring;
    bool mJustStartedLineTimer;
    bool mHasBeenReset;

public:
    const int &GetLineScore() const;

    const int &GetSessionScore() const;

    const int &GetSequenceScore() const;

    const int &GetTrickScore() const;

    const int &GetWipedoutTrickScore() const;

    const int &GetHUDSequenceScore() const;

    const int &GetPreMultipliedHUDSequenceScore() const;

    const float &GetLineTimerSeconds() const;

    const int &GetLineTimerPoints() const;

    const float &GetMomentumMeterSeconds() const;

    const int &GetMomentumMeterPoints() const;

    const float &GetMomentumMeterMultiplier() const;

    const float &GetCurrentGrindLength() const;

    const float &GetFinishedGrindLength() const;

    const int &GetInAirFrames() const;

    const float &GetManualLength() const;

    const float &GetPowerslideLength() const;

    const float &GetFinishedManualLength() const;

    const float &GetFinishedPowerslideLength() const;

    const unsigned int &GetFinishedSequenceTrickCount() const;

    const unsigned int &GetFinishedSequenceTappedTrickCount() const;

    const unsigned int &GetFinishedSequenceStoredTrickCount() const;

    const unsigned int &GetFinishedSequenceStartVisualGameTick() const;

    const unsigned int &GetFinishedSequenceStartSimGameTick() const;

    const unsigned int &GetFinishedSequenceReplayStartFrameNumber() const;

    const unsigned int &GetFinishedSequenceScore() const;

    const unsigned int &GetCurrentSequenceTrickCount() const;

    const unsigned int &GetCurrentSequenceStoredTrickCount() const;

    const unsigned int &GetLiveCappedSequenceTrickCount() const;

    const float &GetAirHorizontalDistance() const;

    const float &GetAirHorizontalDistancePoints() const;

    const float &GetAirHeightToPeak() const;

    const float &GetAirHeightToPeakPoints() const;

    const float &GetAirTotalHeightGain() const;

    const float &GetAirTotalHeightGainPoints() const;

    const float &GetAirPlayerSpinPoints() const;

    const float &GetAirPlayerFlipPoints() const;

    const float &GetAirGrabTime() const;

    const int &GetAirPlayerSpin180Count() const;

    const float &GetAirPlayerSpinRawAngleInDegrees() const;

    const int &GetAirPlayerNumFlips() const;

    const int &GetBankedPointChangeThisFrame() const;

    const int &GetAudioBankedPointChange() const;

    const float &GetDistanceTravelledThisFrame() const;

    const Sk8::Score::EScorableID &GetAirFirstScorableID() const;

    const Sk8::Quicklist<Sk8::Score::Scorable,4> &GetTricksBegun() const;

    const Sk8::Quicklist<Sk8::Score::Scorable,4> &GetTricksEnded() const;

    const Sk8::Quicklist<Sk8::Score::Scorable,4> &GetTricksConvertedFrom() const;

    const Sk8::Quicklist<Sk8::Score::Scorable,4> &GetTricksConvertedTo() const;

    const Sk8::Quicklist<Sk8::Score::Scorable,4> &GetActiveTricks() const;

    const Sk8::Histogram<enum Sk8::Score::EScorableID,139> &GetTricksInCurrentSequence() const;

    const Sk8::Histogram<enum Sk8::Score::ETrickType,12> &GetTrickTypesInCurrentSequence() const;

    const Sk8::Histogram<enum Sk8::Score::EScorableID,139> &GetTricksInCompletedSequence() const;

    const Sk8::Histogram<enum Sk8::Score::ETrickType,12> &GetTrickTypesInCompletedSequence() const;

    const Sk8::Score::TrickPatternMatcherGroup::MatchResults &GetFinishedSequencePatternMatches() const;

    const Sk8::Score::TrickPatternMatcherGroup::MatchResults &GetCurrentSequencePatternMatches() const;

    const Sk8::Quicklist<Sk8::Score::Scorable,4> &GetFinishedSequenceScorables() const;

    const Sk8::Quicklist<Sk8::Score::Scorable,4> &GetCurrentSequenceScorables() const;

    const Sk8::Score::AirPeriodData &GetAirFinishedData() const;

    const bool GetLineTimerFinished() const;

    const bool GetMomentumMeterFinished() const;

    const bool GetSequenceCompleted() const;

    const bool GetSequenceBegun() const;

    const bool GetInSequence() const;

    const bool GetJustWipedOut() const;

    const bool GetJustFinishedGrind() const;

    const bool GetJustFinishedManual() const;

    const bool GetJustFinishedPowerslide() const;

    const bool GetIsInState_Grinding() const;

    const bool GetIsInState_Ground() const;

    const bool GetIsInState_Air() const;

    const bool GetIsInState_Other() const;

    const bool GetWipeoutInterruptedTrick() const;

    const bool GetJustTookOff() const;

    const bool GetAirFinished() const;

    const bool GetAirGrabOccured() const;

    const bool GetJustReactivatedScoring() const;

    const bool GetJustStartedLineTimer() const;

    const bool GetHasBeenReset() const;

    Sk8::Quicklist<Sk8::Score::Scorable,4> &ManageTricksBegun();

    Sk8::Quicklist<Sk8::Score::Scorable,4> &ManageTricksEnded();

    Sk8::Quicklist<Sk8::Score::Scorable,4> &ManageTricksConvertedFrom();

    Sk8::Quicklist<Sk8::Score::Scorable,4> &ManageTricksConvertedTo();

    Sk8::Quicklist<Sk8::Score::Scorable,4> &ManageActiveTricks();

    Sk8::Histogram<enum Sk8::Score::EScorableID,139> &ManageTricksInCurrentSequence();

    Sk8::Histogram<enum Sk8::Score::ETrickType,12> &ManageTrickTypesInCurrentSequence();

    Sk8::Histogram<enum Sk8::Score::EScorableID,139> &ManageTricksInCompletedSequence();

    Sk8::Histogram<enum Sk8::Score::ETrickType,12> &ManageTrickTypesInCompletedSequence();

    Sk8::Score::TrickPatternMatcherGroup::MatchResults &ManageFinishedSequencePatternMatches();

    Sk8::Score::TrickPatternMatcherGroup::MatchResults &ManageCurrentSequencePatternMatches();

    Sk8::Quicklist<Sk8::Score::Scorable,4> &ManageFinishedSequenceScorables();

    Sk8::Quicklist<Sk8::Score::Scorable,4> &ManageCurrentSequenceScorables();

    Sk8::Score::AirPeriodData &ManageAirFinishedData();

    void SetLineScore(const int &val);

    void SetSessionScore(const int &val);

    void SetSequenceScore(const int &val);

    void SetTrickScore(const int &val);

    void SetWipedoutTrickScore(const int &val);

    void SetHUDSequenceScore(const int &val);

    void SetPreMultipliedHUDSequenceScore(const int &val);

    void SetLineTimerSeconds(const float &val);

    void SetLineTimerPoints(const int &val);

    void SetMomentumMeterSeconds(const float &val);

    void SetMomentumMeterPoints(const int &val);

    void SetMomentumMeterMultiplier(const float &val);

    void SetCurrentGrindLength(const float &val);

    void SetFinishedGrindLength(const float &val);

    void SetInAirFrames(const int &val);

    void SetManualLength(const float &val);

    void SetPowerslideLength(const float &val);

    void SetFinishedManualLength(const float &val);

    void SetFinishedPowerslideLength(const float &val);

    void SetFinishedSequenceTrickCount(const unsigned int &val);

    void SetFinishedSequenceTappedTrickCount(const unsigned int &val);

    void SetFinishedSequenceStoredTrickCount(const unsigned int &val);

    void SetFinishedSequenceStartVisualGameTick(const unsigned int &val);

    void SetFinishedSequenceStartSimGameTick(const unsigned int &val);

    void SetFinishedSequenceReplayStartFrameNumber(const unsigned int &val);

    void SetFinishedSequenceScore(const unsigned int &val);

    void SetCurrentSequenceTrickCount(const unsigned int &val);

    void SetCurrentSequenceStoredTrickCount(const unsigned int &val);

    void SetLiveCappedSequenceTrickCount(const unsigned int &val);

    void SetAirHorizontalDistance(const float &val);

    void SetAirHorizontalDistancePoints(const float &val);

    void SetAirHeightToPeak(const float &val);

    void SetAirHeightToPeakPoints(const float &val);

    void SetAirTotalHeightGain(const float &val);

    void SetAirTotalHeightGainPoints(const float &val);

    void SetAirPlayerSpinPoints(const float &val);

    void SetAirPlayerFlipPoints(const float &val);

    void SetAirGrabTime(const float &val);

    void SetAirPlayerSpin180Count(const int &val);

    void SetAirPlayerSpinRawAngleInDegrees(const float &val);

    void SetAirPlayerNumFlips(const int &val);

    void SetBankedPointChangeThisFrame(const int &val);

    void SetAudioBankedPointChange(const int &val);

    void SetDistanceTravelledThisFrame(const float &val);

    void SetAirFirstScorableID(const Sk8::Score::EScorableID &val);

    void SetLineTimerFinished(const bool &val);

    void SetMomentumMeterFinished(const bool &val);

    void SetSequenceCompleted(const bool &val);

    void SetSequenceBegun(const bool &val);

    void SetInSequence(const bool &val);

    void SetJustWipedOut(const bool &val);

    void SetJustFinishedGrind(const bool &val);

    void SetJustFinishedManual(const bool &val);

    void SetJustFinishedPowerslide(const bool &val);

    void SetIsInState_Grinding(const bool &val);

    void SetIsInState_Ground(const bool &val);

    void SetIsInState_Air(const bool &val);

    void SetIsInState_Other(const bool &val);

    void SetWipeoutInterruptedTrick(const bool &val);

    void SetJustTookOff(const bool &val);

    void SetAirFinished(const bool &val);

    void SetAirGrabOccured(const bool &val);

    void SetJustReactivatedScoring(const bool &val);

    void SetJustStartedLineTimer(const bool &val);

    void SetHasBeenReset(const bool &val);

    void SetTricksBegun(const Sk8::Quicklist<Sk8::Score::Scorable,4> &val);

    void SetTricksEnded(const Sk8::Quicklist<Sk8::Score::Scorable,4> &val);

    void SetTricksConvertedFrom(const Sk8::Quicklist<Sk8::Score::Scorable,4> &val);

    void SetTricksConvertedTo(const Sk8::Quicklist<Sk8::Score::Scorable,4> &val);

    void SetActiveTricks(const Sk8::Quicklist<Sk8::Score::Scorable,4> &val);

    void SetTricksInCurrentSequence(const Sk8::Histogram<enum Sk8::Score::EScorableID,139> &val);

    void SetTrickTypesInCurrentSequence(const Sk8::Histogram<enum Sk8::Score::ETrickType,12> &val);

    void SetTricksInCompletedSequence(const Sk8::Histogram<enum Sk8::Score::EScorableID,139> &val);

    void SetTrickTypesInCompletedSequence(const Sk8::Histogram<enum Sk8::Score::ETrickType,12> &val);

    void SetFinishedSequencePatternMatches(const Sk8::Score::TrickPatternMatcherGroup::MatchResults &val);

    void SetCurrentSequencePatternMatches(const Sk8::Score::TrickPatternMatcherGroup::MatchResults &val);

    void SetFinishedSequenceScorables(const Sk8::Quicklist<Sk8::Score::Scorable,4> &val);

    void SetCurrentSequenceScorables(const Sk8::Quicklist<Sk8::Score::Scorable,4> &val);

    void SetAirFinishedData(const Sk8::Score::AirPeriodData &val);

    PhysOut_Scoring2();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Scoring2
#define PHYSOUT_VALUES(X) \
    X(int, LineScore, 0) \
    X(int, SessionScore, 0) \
    X(int, SequenceScore, 0) \
    X(int, TrickScore, 0) \
    X(int, WipedoutTrickScore, 0) \
    X(int, HUDSequenceScore, 0) \
    X(int, PreMultipliedHUDSequenceScore, 0) \
    X(float, LineTimerSeconds, 0.0f) \
    X(int, LineTimerPoints, 0) \
    X(float, MomentumMeterSeconds, 0.0f) \
    X(int, MomentumMeterPoints, 0) \
    X(float, MomentumMeterMultiplier, 1.0f) \
    X(float, CurrentGrindLength, 0.0f) \
    X(float, FinishedGrindLength, 0.0f) \
    X(int, InAirFrames, 0) \
    X(float, ManualLength, 0.0f) \
    X(float, PowerslideLength, 0.0f) \
    X(float, FinishedManualLength, 0.0f) \
    X(float, FinishedPowerslideLength, 0.0f) \
    X(unsigned int, FinishedSequenceTrickCount, 0) \
    X(unsigned int, FinishedSequenceTappedTrickCount, 0) \
    X(unsigned int, FinishedSequenceStoredTrickCount, 0) \
    X(unsigned int, FinishedSequenceStartVisualGameTick, 0) \
    X(unsigned int, FinishedSequenceStartSimGameTick, 0) \
    X(unsigned int, FinishedSequenceReplayStartFrameNumber, 0) \
    X(unsigned int, FinishedSequenceScore, 0) \
    X(unsigned int, CurrentSequenceTrickCount, 0) \
    X(unsigned int, CurrentSequenceStoredTrickCount, 0) \
    X(unsigned int, LiveCappedSequenceTrickCount, 0) \
    X(float, AirHorizontalDistance, 0.0f) \
    X(float, AirHorizontalDistancePoints, 0.0f) \
    X(float, AirHeightToPeak, 0.0f) \
    X(float, AirHeightToPeakPoints, 0.0f) \
    X(float, AirTotalHeightGain, 0.0f) \
    X(float, AirTotalHeightGainPoints, 0.0f) \
    X(float, AirPlayerSpinPoints, 0.0f) \
    X(float, AirPlayerFlipPoints, 0.0f) \
    X(float, AirGrabTime, 0.0f) \
    X(int, AirPlayerSpin180Count, 0) \
    X(float, AirPlayerSpinRawAngleInDegrees, 0.0f) \
    X(int, AirPlayerNumFlips, 0) \
    X(int, BankedPointChangeThisFrame, 0) \
    X(int, AudioBankedPointChange, 0) \
    X(float, DistanceTravelledThisFrame, 0.0f) \
    X(Sk8::Score::EScorableID, AirFirstScorableID, Sk8::Score::eScorableID_INVALID)
#define PHYSOUT_BOOLS(X) \
    X(bool, LineTimerFinished, false) \
    X(bool, MomentumMeterFinished, false) \
    X(bool, SequenceCompleted, false) \
    X(bool, SequenceBegun, false) \
    X(bool, InSequence, false) \
    X(bool, JustWipedOut, false) \
    X(bool, JustFinishedGrind, false) \
    X(bool, JustFinishedManual, false) \
    X(bool, JustFinishedPowerslide, false) \
    X(bool, IsInState_Grinding, false) \
    X(bool, IsInState_Ground, false) \
    X(bool, IsInState_Air, false) \
    X(bool, IsInState_Other, false) \
    X(bool, WipeoutInterruptedTrick, false) \
    X(bool, JustTookOff, false) \
    X(bool, AirFinished, false) \
    X(bool, AirGrabOccured, false) \
    X(bool, JustReactivatedScoring, false) \
    X(bool, JustStartedLineTimer, false) \
    X(bool, HasBeenReset, false)
#define PHYSOUT_STRUCTS(X) \
    X(Sk8::Quicklist<Sk8::Score::Scorable PHYSOUT_COMMA 4>, TricksBegun, PHYSOUT_CALL_RESET) \
    X(Sk8::Quicklist<Sk8::Score::Scorable PHYSOUT_COMMA 4>, TricksEnded, PHYSOUT_CALL_RESET) \
    X(Sk8::Quicklist<Sk8::Score::Scorable PHYSOUT_COMMA 4>, TricksConvertedFrom, PHYSOUT_CALL_RESET) \
    X(Sk8::Quicklist<Sk8::Score::Scorable PHYSOUT_COMMA 4>, TricksConvertedTo, PHYSOUT_CALL_RESET) \
    X(Sk8::Quicklist<Sk8::Score::Scorable PHYSOUT_COMMA 4>, ActiveTricks, PHYSOUT_CALL_RESET) \
    X(Sk8::Histogram<enum Sk8::Score::EScorableID PHYSOUT_COMMA 139>, TricksInCurrentSequence, PHYSOUT_CALL_RESET) \
    X(Sk8::Histogram<enum Sk8::Score::ETrickType PHYSOUT_COMMA 12>, TrickTypesInCurrentSequence, PHYSOUT_CALL_RESET) \
    X(Sk8::Histogram<enum Sk8::Score::EScorableID PHYSOUT_COMMA 139>, TricksInCompletedSequence, PHYSOUT_CALL_RESET) \
    X(Sk8::Histogram<enum Sk8::Score::ETrickType PHYSOUT_COMMA 12>, TrickTypesInCompletedSequence, PHYSOUT_CALL_RESET) \
    X(Sk8::Score::TrickPatternMatcherGroup::MatchResults, FinishedSequencePatternMatches, PHYSOUT_CALL_RESET) \
    X(Sk8::Score::TrickPatternMatcherGroup::MatchResults, CurrentSequencePatternMatches, PHYSOUT_CALL_RESET) \
    X(Sk8::Quicklist<Sk8::Score::Scorable PHYSOUT_COMMA 4>, FinishedSequenceScorables, PHYSOUT_CALL_RESET) \
    X(Sk8::Quicklist<Sk8::Score::Scorable PHYSOUT_COMMA 4>, CurrentSequenceScorables, PHYSOUT_CALL_RESET) \
    X(Sk8::Score::AirPeriodData, AirFinishedData, PHYSOUT_CALL_RESET)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_SCORING2_H
