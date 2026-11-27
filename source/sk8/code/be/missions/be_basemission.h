// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::BaseMissionBackEnd, the base of the mission back ends: what the front end shows of the
/// running challenge.

#ifndef BE_MISSIONS_BE_BASEMISSION_H
#define BE_MISSIONS_BE_BASEMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_missionobjectives.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {
namespace BE {

/// Base of the mission back ends (one per challenge type): the data the front end shows for the
/// running challenge - title, objectives, time, cash, rounds, race HUD, leaderboard and X Games
/// standings, the end-of-mission and sign-up options - read from the challenge database.
class BaseMissionBackEnd
{
protected:
    float mCurrentTime;
    float mTotalTime;
    bool mbEndResult;
    int mEventCash;
    int mSponsorCash;
    int mActivePlayerIndex;
    int mMaxRounds;
    int mCurrentRound;
    bool mbWinState;
    int mObjectiveCount;
    ChallengeObjectiveItem mObjectiveInfo[3];
    int mNumLeaderboardColumns;
    eLeaderboardColumn mLeaderboardColumns[5];
    eLeaderboardType mLeaderboardType;
    int mNumEndMissionOptions;
    eSk8BEEndMissionOptions mEndMissionOptions[8];
    Sk8::Challenge::eChallengeTypes mMissionType;
    int mNumSignUpOptions;
    eSk8BESignUpMissionOptions mSignUpOptions[5];
    char mScratchBuffer[128];
    unsigned __int64 mCharacterIDs[6];

public:
    BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes challengetype);

    // 0x838EA098
    virtual ~BaseMissionBackEnd()
    {
    }

    virtual const char *GetTitle();

    virtual const char *GetDescription();

    virtual const char *GetLocation();

    void SetCurrentTime(float time);

    float GetTickCount();

    void SetTotalTime(float currenttime);

    float GetTotalTime();

    void SetEventCash(int cash);

    int GetEventCash();

    void SetSponsorCash(int cash);

    int GetSponsorCash();

    void SetCurrentScore(int score);

    int GetCurrentScore();

    void SetScoreToBeat(int score);

    int GetScoreToBeat();

    void SetEndResult(bool win);

    bool GetEndResult();

    void SetMaxRounds(int maxRounds);

    int GetMaxRounds() const;

    void SetCurrentRound(int currentRound);

    int GetCurrentRound() const;

    void SetActivePlayerIndex(int index);

    int GetActivePlayerIndex();

    // 0x838E9F48
    virtual bool GetIsTurnBased()
    {
        return false;
    }

    Sk8::Challenge::eChallengeTypes GetMissionType();

    void Reset();

    void GrabCommonData();

    virtual void GrabDataFromDatabase() = 0;

    // 0x838E9F58
    virtual void GrabUpdatingDataFromDatabase()
    {
    }

    ChallengeObjectiveItem &GetObjective(int index);

    void SetObjectiveHALString(int index, const char *halID, int points, bool clearComplete);

    void PrepareObjectives(ChallengeRuntime::cActivity *pActivity);

    void SetObjectiveComplete(int index, bool isComplete);

    void MarkAllTrickObjectives(bool isComplete);

    void SetProSpotObjective(int index, int intValue, int intGoalValue);

    void SetOTSObjective(int intGoalValue);

    virtual const char *GetRaceHUDTitle();

    // 0x838E9F60
    virtual const char *GetRaceHUDCurrentPlayerValue()
    {
        return NULL;
    }

    // 0x838E9F70
    virtual const char *GetRaceHUDPlayerValue(int playerIndex)
    {
        return NULL;
    }

    // 0x838E9F80
    virtual eRaceHUDStyle GetRaceHUDStyle()
    {
        return eRaceHUDStyle_Top3;
    }

    // 0x838E9F90
    virtual const char *GetRaceHUDLapField()
    {
        return NULL;
    }

    virtual const char *GetLeaderboardSubTitle();

    // 0x838E9FA0
    virtual int GetLeaderboardNumColumns()
    {
        return mNumLeaderboardColumns;
    }

    virtual const char *GetLeaderboardColumnHeader(int index);

    virtual const char *GetLeaderboardCellText(int row, int column);

    virtual const char *GetLeaderboardMessage();

    virtual eSk8HUDLeaderboardOptions GetLeaderboardOptions();

    virtual eSk8HUDLeaderboardBottomScreen GetLeaderboardBottomState();

    // 0x838E9FB0
    virtual void OnLeaderboardRefresh()
    {
    }

    // 0x838E9FB8
    virtual bool GetLeaderboardDoRefreshOnButtonPress()
    {
        return false;
    }

    virtual int GetLeaderboardPlayerIndex(int row) const;

    // 0x838E9FC8
    virtual void SetLeaderboardType(eLeaderboardType leaderboardType)
    {
        mLeaderboardType = leaderboardType;
    }

    // 0x838E9FE0
    virtual eLeaderboardType GetLeaderboardType() const
    {
        return mLeaderboardType;
    }

    // 0x838E9FF0
    virtual const char *GetXGamesStandingsCellText(int row, int column)
    {
        return mScratchBuffer;
    }

    // 0x838EA008
    virtual const char *GetXGamesStandingsSlotTitle(int slot)
    {
        return mScratchBuffer;
    }

    // 0x838EA020
    virtual const char *GetXGamesStandingsSlotValue(int slot)
    {
        return mScratchBuffer;
    }

    int GetNumEndMissionOptions();

    void ResetMissionOptions();

    eSk8BEEndMissionOptions GetEndMissionOption(int index);

    const char *GetEndMissionOptionText(int index);

    void AddEndMissionOption(eSk8BEEndMissionOptions missionoption);

    int GetNumSignUpOptions();

    const char *GetSignUpOptionText(int index);

    eSk8BESignUpMissionOptions GetSignUpOption(int index);

    void AddSignUpOption(eSk8BESignUpMissionOptions missionsignup);

    void ResetSignUpOptions();

    // 0x838EA038
    virtual void Restart()
    {
    }

    // 0x838EA040
    virtual void TrickPeformed(const char *pTrickHAL, bool bSwitchStach)
    {
    }

    void SetObjectiveCount(int count);

    int GetObjectiveCount();

    void IncrementTrickType(Sk8::Score::ETrickType tricktype);

    bool GetWinState();

    virtual void SetWinState(bool bEnable);

    virtual const char *GetIconString();

    void ResetCharacterIDs();

    unsigned __int64 GetCharacterID(int intIndex);

    void SetCharacterID(int intIndex, unsigned __int64 newID);

    bool CharacterNotInMission(unsigned __int64 checkID);

    void ShuffleCharacterIDs(int intPlayerCount);

    void GetTimeFromFloat(float time, int &hours, int &minutes, int &seconds, int &milliseconds, bool roundUp) const;

protected:
    const char *GetMetricText(ChallengeObjectiveItem *objective);

    void LocalizeTime(char *localizedTimeStr, float time);

    void SwapCharacterIDs(int intSource, int intTarget);

    int GetPointRequirementObjectiveIndex();
};

extern sEndMissionObjective gEndMissionObjectives[8];
extern const char *gSignUpObjectives[5];

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_BASEMISSION_H
