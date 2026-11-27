// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::SpotRaceMissionBackEnd: the spot race mission back end (racer ranks, split and race times for the
/// leaderboard and race HUD, waypoints, and the trick or score objective of the current spot).

#include "be_spotracemission.h"

#include "be_missionmanager.h"
#include "netattributes.h"
#include "be/be_players.h"
#include "challenge/online/challengeonlinemanager.h"
#include "challenge/sk8challengesystem.h"
#include "Localizer/localizer.hpp"

enum
{
    // Localizer label hashes (only ID_RACE_DNF's label is in the binary).
    kSpotRaceLocIdRaceDNF = 0xFD77EBDD,     ///< "ID_RACE_DNF": did not finish.
    kSpotRaceLocIdSplitTime = 0x2D19F5E2,   ///< Race HUD split time behind the leader: time text.
    kSpotRaceLocIdNoSplitTime = 0x9323CFB0, ///< Race HUD when there is no split time.
    kSpotRaceLocIdWayPoints = 0x95E1E19A,   ///< Race HUD lap field: next waypoint, waypoints to pass.
    kSpotRaceLocIdAnyTrick = 0xFAE5932B,    ///< Objective title when no trick type is set.

    kSpotRacePackedTextSize = 32,           ///< Buffer size passed when reading a packed text.
    kSpotRaceSplitTimeUpdates = 4           ///< Split times are refreshed on every 4th update.
};

namespace Sk8 {
namespace BE {

#line 9
// 0x83897BF8
SpotRaceMissionBackEnd::SpotRaceMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_SpotRace)
{
    mSplitTimeUpdateCount = 0;
    mNumLeaderboardColumns = 3;
    mTrickType = Score::eTrickTypeNone;
    mScoreToBeat = 0;
    mOldTrickType = Score::eTrickTypeNone;
    mOldScoreToBeat = 0;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;
    mLeaderboardColumns[2] = eLeaderboardColumn_Time;
}



// 0x83897CA8
SpotRaceMissionBackEnd::~SpotRaceMissionBackEnd()
{
}
// 0x83897CE0
void SpotRaceMissionBackEnd::GrabDataFromDatabase()
{
}
/// Copies the racers' ranks (and, every few updates, their split times) to the players back end.
// 0x83897CE8
void SpotRaceMissionBackEnd::GrabUpdatingDataFromDatabase()
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();

    // Split times are only copied on every kSpotRaceSplitTimeUpdates-th update.
    mSplitTimeUpdateCount++;

    PlayersBackEnd *playerBackEnd = static_cast<PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    if (cs.GetNumSkaters() > 0)
    {
        for (int i = 0; i < cs.GetNumSkaters(); i++)
        {
            Challenge::SkaterInfo &skaterInfo = cs.GetSkaterInfo(i);
            playerBackEnd->SetPlayerRank(i, skaterInfo.GetRanking() + 1);

            if (mSplitTimeUpdateCount >= kSpotRaceSplitTimeUpdates)
            {
                playerBackEnd->SetPlayerSplitTime(i, skaterInfo.GetSplitTime());
            }
        }
    }

    if (mSplitTimeUpdateCount >= kSpotRaceSplitTimeUpdates)
        mSplitTimeUpdateCount = 0;
}





// 0x83897DE8
int SpotRaceMissionBackEnd::GetLeaderboardPlayerIndex(int row) const
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    int index = cs.GetPlayerIDByRank(row);
    return index;
}
// 0x83897E38
void SpotRaceMissionBackEnd::SetLeaderboardType(eLeaderboardType leaderboardType)
{
    mLeaderboardType = leaderboardType;
    mNumLeaderboardColumns = 3;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;
    mLeaderboardColumns[2] = eLeaderboardColumn_Time;
    if (MissionBackEndManager::IsOnlineMission() && Net::GetAttributeValueBool(Net::Attribute_IsRanked))
    {
        mLeaderboardColumns[mNumLeaderboardColumns++] = eLeaderboardColumn_ProgressionPoints;
    }
}
// 0x83897EF0
const char *SpotRaceMissionBackEnd::GetLeaderboardMessage()
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

    int position = cs.GetSkaterInfo(index).GetRanking();

    if (position == 0) // ranking is 0-based: the local player won
        return "ID_LEADERBOARD_ADVANCED_NEXT_ROUND";
    else
        return "ID_LEADERBOARD_LOST_RACE";
}
// 0x83897F68
const char *SpotRaceMissionBackEnd::GetLeaderboardCellText(int row, int column)
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    if (mLeaderboardColumns[column] == eLeaderboardColumn_Position)
    {
        rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%d.", row + 1);
    }
    else if (mLeaderboardColumns[column] == eLeaderboardColumn_Name)
    {
        int index = cs.GetSkaterInfoByRank(row).GetPlayerIndex();

        rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%s", playerBackEnd->GetPlayerLongName(index));
    }
    else if (mLeaderboardColumns[column] == eLeaderboardColumn_Time)
    {

        if (cs.GetSkaterInfoByRank(row).GetIsFinished() && !cs.GetSkaterInfoByRank(row).GetIsDNF() && !cs.GetSkaterInfoByRank(row).GetIsDQF() && !cs.GetSkaterInfoByRank(row).GetIsDisconnected())
        {
            LocalizeTime(mScratchBuffer, cs.GetSkaterInfoByRank(row).GetChallengeTime());
        }
        else
        {
            unsigned int hash = EA::Localizer::LocalizerManager::StringHash("ID_RACE_DNF");
            EA::Localizer::LocalizerManager::GetPackedString(mScratchBuffer, kSpotRacePackedTextSize, hash, true);
        }
    }
    else
    {
        BaseMissionBackEnd::GetLeaderboardCellText(row, column); // fills mScratchBuffer; its result is dropped (binary)
    }

    return mScratchBuffer;
}
// 0x83898140
const char *SpotRaceMissionBackEnd::GetRaceHUDCurrentPlayerValue()
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();

    LocalizeTime(mScratchBuffer, cs.GetChallengeTime());

    return mScratchBuffer;
}
// 0x83898198
const char *SpotRaceMissionBackEnd::GetRaceHUDPlayerValue(int playerIndex)
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    Challenge::SkaterInfo &skaterInfo = cs.GetSkaterInfo(playerIndex);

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
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, kSpotRaceLocIdSplitTime, timeBuf);
                return mScratchBuffer + 1;
            }
            else
            {

                unsigned int loc_id = kSpotRaceLocIdNoSplitTime;
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
                return mScratchBuffer + 1;
            }
        }
    }
    else
    {
        EA::Localizer::LocalizerManager::GetPackedString(mScratchBuffer, kSpotRacePackedTextSize, kSpotRaceLocIdRaceDNF, true);
        return mScratchBuffer;
    }
}

// 0x83898318
const char *SpotRaceMissionBackEnd::GetRaceHUDLapField()
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();
    int index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();

    unsigned int loc_id = kSpotRaceLocIdWayPoints;
    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, cs.GetSkaterInfo(index).GetNextWayPoint(), cs.GetNumWayPoints() - 1);


    return mScratchBuffer + 1;
}
// 0x838983A8
void SpotRaceMissionBackEnd::LocalizeTime(char *localizedTimeStr, float time)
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
// 0x83898538
void SpotRaceMissionBackEnd::SetObjective(Sk8::Score::ETrickType trickType, int score)
{
    mOldTrickType = mTrickType;
    mOldScoreToBeat = mScoreToBeat;

    mTrickType = trickType;
    mScoreToBeat = score;
}
// 0x83898580
const char *SpotRaceMissionBackEnd::GetObjectiveTitle()
{
    if (mScoreToBeat > 0)
    {
        unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_GET_POINTS");
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mScoreToBeat);
        return mScratchBuffer;
    }
    else if (mTrickType == Score::eTrickTypeNone)
    {
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, kSpotRaceLocIdAnyTrick);
        return mScratchBuffer;
    }
    else
    {
        unsigned int loc_id = EA::Localizer::LocalizerManager::StringHash(gTrickCategory[mTrickType].mTrickTypeHALSingle);
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, 1);
        return mScratchBuffer;
    }
}


/// The title of the previous objective (no "any trick" case here).
// 0x83898660
const char *SpotRaceMissionBackEnd::GetOldObjectiveTitle()
{
    if (mOldScoreToBeat > 0)
    {
        unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_GET_POINTS");
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mOldScoreToBeat);
        return mScratchBuffer;
    }
    else
    {
        unsigned int loc_id = EA::Localizer::LocalizerManager::StringHash(gTrickCategory[mOldTrickType].mTrickTypeHALSingle);
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, 1);
        return mScratchBuffer;
    }
}

} // namespace BE
} // namespace Sk8
