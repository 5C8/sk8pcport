// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::DeathRaceMissionBackEnd: the death race mission back end (racers, laps, gates, split
/// and lap times for the leaderboard and race HUD).

#include "be_deathracemission.h"

#include "be_missionmanager.h"
#include "netattributes.h"
#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/deathracechallenge/bestate_deathracechallenge.h"
#include "challenge/sk8challengesystem.h"
#include "Localizer/localizer.hpp"

enum
{
    // Localizer label hashes (only ID_RACE_DNF's label is in the binary).
    kDeathRaceLocIdRaceDNF = 0xFD77EBDD,                   ///< "ID_RACE_DNF": did not finish.
    kDeathRaceLocIdGatesAndPenalty = 0xB0EFD81C,  ///< Gates cell with a time penalty: penalty, gates missed.
    kDeathRaceLocIdSplitTime = 0x2D19F5E2,        ///< Race HUD split time behind the leader: time text.
    kDeathRaceLocIdNoSplitTime = 0x9323CFB0,      ///< Race HUD when there is no split time.
    kDeathRaceLocIdGatesMissed = 0x0D7BE47C,      ///< Race HUD lap field: gates missed, gates allowed.

    kDeathRacePackedTextSize = 32                          ///< Buffer size passed when reading a packed text.
};

namespace Sk8 {
namespace BE {

#line 14
// 0x838914F0
DeathRaceMissionBackEnd::DeathRaceMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_DeathRace)
{
    mActiveDeathRaceMission = 0;

    mPlayerPosition = 0;

    mNumberOfSkaters = 1;

    mDrawLeaderSeperationLine = false;

    mNumLeaderboardColumns = 4;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;
    mLeaderboardColumns[2] = eLeaderboardColumn_Gates;
    mLeaderboardColumns[4] = eLeaderboardColumn_Time; // binary: column 4, column 3 stays unknown (SetLeaderboardType fixes it)

    mSplitTimeUpdateCount = 0;
    mLapTimeUpdateCount = 0;
    mShowLapTime = false;
}

// 0x83891620
DeathRaceMissionBackEnd::~DeathRaceMissionBackEnd()
{

}

// 0x83891680
void DeathRaceMissionBackEnd::Init()
{
}

// 0x83891688
void DeathRaceMissionBackEnd::Purge()
{
}

// 0x83891690
void DeathRaceMissionBackEnd::SetActiveDeathRaceMission(int index)
{
    mActiveDeathRaceMission = index;
}

// 0x838916A8
const int DeathRaceMissionBackEnd::GetActiveDeathRaceMission()
{
    return mActiveDeathRaceMission;
}

// 0x838916B8
void DeathRaceMissionBackEnd::GrabDataFromDatabase()
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();

    mTotalLaps = cs.GetNumLaps();
    mTotalGates = cs.GetNumWayPoints();
    mNumberOfSkaters = cs.GetNumSkaters();

    PlayersBackEnd *playerBackEnd = static_cast<PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    // Start ranks in player order, without split times.
    if (cs.GetNumSkaters() > 0)
    {
        for (int i = 0; i < cs.GetNumSkaters(); i++)
        {
            playerBackEnd->SetPlayerRank(i, i + 1);
            playerBackEnd->SetPlayerSplitTime(i, 0.0f);
        }
    }
}

// 0x83891798
void DeathRaceMissionBackEnd::GrabUpdatingDataFromDatabase()
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();

    const BackEndState_DeathRaceChallenge *bestate_deathrace = static_cast<const BackEndState_DeathRaceChallenge *>(SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_MissionDeathRaceChallenge));

    // Ranks follow the race every update; the split times only every kUpdateCycles updates, so
    // they stay readable on the race HUD.




    mSplitTimeUpdateCount++;

    PlayersBackEnd *playerBackEnd = static_cast<PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    if (cs.GetNumSkaters() > 0)
    {
        for (int i = 0; i < cs.GetNumSkaters(); i++)
        {
            Challenge::SkaterInfo &skaterInfo = cs.GetSkaterInfo(i);
            playerBackEnd->SetPlayerRank(i, skaterInfo.GetRanking() + 1);

            if (bestate_deathrace->GetDeathRaceState() == FE::eSk8HUDDeathRaceState_Countdown)
            {
                // No split times before the start.
                playerBackEnd->SetPlayerSplitTime(i, 0.0f);
            }
            else if (mSplitTimeUpdateCount >= kUpdateCycles)
            {
                playerBackEnd->SetPlayerSplitTime(i, skaterInfo.GetSplitTime());
            }
        }
    }

    if (mSplitTimeUpdateCount >= kUpdateCycles)
        mSplitTimeUpdateCount = 0;

    // A new lap shows the last lap's time on the race HUD for a while.
    int currentLap = cs.GetSkaterInfo(cs.GetLocalPlayerID()).GetLapsCompleted();

    if (mPlayerCurrentLap != currentLap)
    {
        mShowLapTime = true;
        mLapTimeUpdateCount = 0;
    }

    mPlayerCurrentLap = currentLap;
    mExpiringTime = cs.GetExpiringTime();
}
// 0x83891938
int DeathRaceMissionBackEnd::GetLeaderboardPlayerIndex(int row) const
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    int index = cs.GetPlayerIDByRank(row);
    return index;
}
// 0x83891988
const char *DeathRaceMissionBackEnd::GetLeaderboardCellText(int row, int column)
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    // Rows are race ranks; packed strings start with a format byte, the text follows it.
    if (mLeaderboardColumns[column] == eLeaderboardColumn_Position)
    {
        rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%d.", row + 1);
    }
    else if (mLeaderboardColumns[column] == eLeaderboardColumn_Name)
    {
        int index = cs.GetSkaterInfoByRank(row).GetPlayerIndex();
        const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

        rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%s", playerBackEnd->GetPlayerLongName(index));
    }
    else if (mLeaderboardColumns[column] == eLeaderboardColumn_Gates)
    {
        unsigned int loc_id = kDeathRaceLocIdGatesAndPenalty;

        int missedGates = cs.GetSkaterInfoByRank(row).GetWayPointMissed();
        int penTime = (int)cs.GetSkaterInfoByRank(row).GetPenaltyTime();

        if (penTime > 0)
        {
            EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, penTime, missedGates);
            return mScratchBuffer + 1;
        }
        else
        {
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, missedGates, false);
            return mScratchBuffer;
        }
    }
    else if (mLeaderboardColumns[column] == eLeaderboardColumn_Time)
    {
        // Only racers who finished have a time.
        if (cs.GetSkaterInfoByRank(row).GetIsFinished() && !cs.GetSkaterInfoByRank(row).GetIsDNF() && !cs.GetSkaterInfoByRank(row).GetIsDQF() && !cs.GetSkaterInfoByRank(row).GetIsDisconnected())
        {
            LocalizeTime(mScratchBuffer, cs.GetSkaterInfoByRank(row).GetChallengeTime());
        }
        else
        {
            unsigned int hash = EA::Localizer::LocalizerManager::StringHash("ID_RACE_DNF");
            EA::Localizer::LocalizerManager::GetPackedString(mScratchBuffer, kDeathRacePackedTextSize, hash, true);
        }
    }
    else
    {
        BaseMissionBackEnd::GetLeaderboardCellText(row, column); // fills mScratchBuffer; its result is dropped (binary)
    }

    return mScratchBuffer;
}
// 0x83891C20
void DeathRaceMissionBackEnd::SetLeaderboardType(eLeaderboardType leaderboardType)
{
    mLeaderboardType = leaderboardType;

    // The leaderboard shows the racers by finishing time.
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    PlayersBackEnd *playerBackEnd = static_cast<PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    if (cs.GetNumSkaters() > 0)
    {
        for (int i = 0; i < cs.GetNumSkaters(); i++)
        {
            Challenge::SkaterInfo &skaterInfo = cs.GetSkaterInfo(i);
            playerBackEnd->SetPlayerRank(i, skaterInfo.GetRanking() + 1);
            playerBackEnd->SetPlayerSplitTime(i, skaterInfo.GetChallengeTime());
        }
    }

    switch (leaderboardType)
    {
    case eLeaderboardType_Final:
        {
            mNumLeaderboardColumns = 3;
            mLeaderboardColumns[0] = eLeaderboardColumn_Position;
            mLeaderboardColumns[1] = eLeaderboardColumn_Name;
            if (cs.GetIsGatesMissingDisabled())
            {
                mLeaderboardColumns[2] = eLeaderboardColumn_Time;
            }
            else
            {
                mLeaderboardColumns[2] = eLeaderboardColumn_Gates;
                mLeaderboardColumns[3] = eLeaderboardColumn_Time;
                mNumLeaderboardColumns = 4;
            }

            break;
        }
    case eLeaderboardType_Online:
        {
            mNumLeaderboardColumns = 4;
            mLeaderboardColumns[0] = eLeaderboardColumn_Position;
            mLeaderboardColumns[1] = eLeaderboardColumn_Name;
            mLeaderboardColumns[2] = eLeaderboardColumn_Gates;
            mLeaderboardColumns[3] = eLeaderboardColumn_Time;
            if (MissionBackEndManager::IsOnlineMission() && Net::GetAttributeValueBool(Net::Attribute_IsRanked))
            {
                mLeaderboardColumns[mNumLeaderboardColumns++] = eLeaderboardColumn_ProgressionPoints;
            }

            break;
        }
    default:
        XCORE_ASSERT(false);
        break;
    }
}
// 0x83891E30
const char *DeathRaceMissionBackEnd::GetRaceHUDCurrentPlayerValue()
{
    int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();

    // After a new lap the last lap's time shows for kUpdateCycles updates, then the race time.
    if (mShowLapTime)
    {
        LocalizeTime(mScratchBuffer, cs.GetSkaterInfo(index).GetLastLapTime());
        mLapTimeUpdateCount++;


        if (mLapTimeUpdateCount >= kUpdateCycles)
        {
            mShowLapTime = false;
            mLapTimeUpdateCount = 0;
        }
    }
    else
    {
        LocalizeTime(mScratchBuffer, cs.GetChallengeTime());
    }
    return mScratchBuffer;
}
// 0x83891F00
const char *DeathRaceMissionBackEnd::GetRaceHUDPlayerValue(int playerIndex)
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    Challenge::SkaterInfo &skaterInfo = cs.GetSkaterInfo(playerIndex);
    // Finished racers show their time, the others their split time; packed strings start with a
    // format byte, so the text follows it.
    if (!skaterInfo.GetIsDNF() && !skaterInfo.GetIsDQF() && !skaterInfo.GetIsDisconnected())
    {
        if (skaterInfo.GetIsFinished())
        {
            LocalizeTime(mScratchBuffer, skaterInfo.GetChallengeTime());
            return mScratchBuffer;
        }
        else
        {

            float splitTime = playerBackEnd->GetPlayerSplitTime(playerIndex);
            if (splitTime != 0.0f)
            {
                char timeBuf[32];
                LocalizeTime(timeBuf, splitTime);
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, kDeathRaceLocIdSplitTime, timeBuf);
                return mScratchBuffer + 1;
            }
            else
            {

                unsigned int loc_id = kDeathRaceLocIdNoSplitTime;
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
                return mScratchBuffer + 1;
            }
        }
    }
    else
    {
        EA::Localizer::LocalizerManager::GetPackedString(mScratchBuffer, kDeathRacePackedTextSize, kDeathRaceLocIdRaceDNF, true);
        return mScratchBuffer;
    }
}
// 0x83892080
const char *DeathRaceMissionBackEnd::GetRaceHUDLapField()
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

    // The lap field shows the gates missed out of those allowed (one more than the maximum).
    if (!cs.GetIsGatesMissingDisabled())
    {
        int gatesMissed = cs.GetSkaterInfo(index).GetWayPointMissed();
        int maxGates = cs.GetMaxAllowedGateMissing() + 1;

        if (gatesMissed > maxGates)
            gatesMissed = maxGates;

        unsigned int loc_id = kDeathRaceLocIdGatesMissed;

        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, gatesMissed, maxGates);

        return mScratchBuffer + 1;
    }

    return "";
}

// 0x83892148
void DeathRaceMissionBackEnd::LocalizeTime(char *localizedTimeStr, float time)
{
    if (time < 0.0f)
    {
        time = 0.0f;
    }

    int hours = (int)(time / 3600.0f);
    int minutes = (int)(time / 60.0f - hours * 60);
    int seconds = (int)(time - hours * 60 * 60 - minutes * 60);
    int milliseconds = (int)((time - (int)time) * 100.0f);

    EA::Localizer::LocalizerManager::FormatTime(localizedTimeStr, hours, minutes, seconds, milliseconds, false, 0);
}

} // namespace BE
} // namespace Sk8
