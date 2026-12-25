// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::OwnTheSpotMissionBackEnd: the Own The Spot mission back end (spot zone, first-time and failure
/// state, the current spot key and boundary state, party play wins and the race HUD values).

#include "be_ownthespotmission.h"

#include "be_missionmanager.h"
#include "netattributes.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "challenge/sk8challengesystem.h"
#include "Localizer/localizer.hpp"

enum { kOwnTheSpotLocIdRoundOfRounds = 0xFB0771AE }; ///< Race HUD lap field: round, number of rounds (label unknown).

namespace Sk8 {
namespace BE {

// 0x83890AE0
OwnTheSpotMissionBackEnd::OwnTheSpotMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_OwnTheSpot)
{
    mSpotOverlayState = eOwnTheSpotState_None;
    mSpotChallengeFailedState = eSpotMissionFailed_Unknown;

    mbInSpotChallengeZone = false;
    mbSpotChallengeFirstTime = true;



    AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
    AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
    AddEndMissionOption(eSk8BEEndMissionOptions_OnlineScores);
    AddEndMissionOption(eSk8BEEndMissionOptions_Retry);

    mNumLeaderboardColumns = 3;
    mLeaderboardType = eLeaderboardType_Final;
    mLeaderboardColumns[0] = eLeaderboardColumn_Position;
    mLeaderboardColumns[1] = eLeaderboardColumn_Name;
    mLeaderboardColumns[2] = eLeaderboardColumn_Score;

    mCurrentOTS = 0;
    mCurrentBoundaryState = 0;
    mSessionMarkerOverride = false;
}

// 0x83890BE0
OwnTheSpotMissionBackEnd::~OwnTheSpotMissionBackEnd()
{
}

// 0x83890C18
void OwnTheSpotMissionBackEnd::Init()
{
}

// 0x83890C20
void OwnTheSpotMissionBackEnd::Purge()
{
}

// 0x83890C28
void OwnTheSpotMissionBackEnd::SetFailedResult(OwnTheSpotMissionBackEnd::eSpotMissionFailed state)
{
    mSpotChallengeFailedState = state;
}

// 0x83890C40
OwnTheSpotMissionBackEnd::eSpotMissionFailed OwnTheSpotMissionBackEnd::GetFailedResult()
{
    return mSpotChallengeFailedState;
}
/// The localizer label of the failure reason.
// 0x83890C50
const char *OwnTheSpotMissionBackEnd::GetFailedText()
{
    OwnTheSpotMissionBackEnd::eSpotMissionFailed state = GetFailedResult();

    const char *pText = "#Unknown State";

    switch (state)
    {
        case eSpotMissionFailed_MissedTheSpot:
        {
            pText = "ID_MISSION_SPOT_CHALLENGE_FAILED_MISSED_SPOT";
        }
        break;

        case eSpotMissionFailed_DidntBeatABD:
        {
            pText = "ID_MISSION_SPOT_CHALLENGE_FAILED_NO_ABD";
        }
        break;

        case eSpotMissionFailed_WipedOut:
        {
            pText = "ID_MISSION_SPOT_CHALLENGE_FAILED_WIPED_OUT";
        }
        break;

        case eSpotMissionFailed_WrongTrick:
        {
            // A wrong trick reuses the wiped out text.
            pText = "ID_MISSION_SPOT_CHALLENGE_FAILED_WIPED_OUT";
        }
        break;

        default:
            break;
    }

    return pText;
}

/// Reloads the objectives of the active spot challenge, keeping the score goal already set.
// 0x83890D18
void OwnTheSpotMissionBackEnd::GrabDataFromDatabase()
{
    Reset();

    unsigned __int64 owntheSpotKey = MissionBackEndManager::GetActiveMissionKey();
    ChallengeRuntime::cActivity *pSpotActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(owntheSpotKey);
    XCORE_ASSERT(pSpotActivity);

    // PrepareObjectives resets the goal; the ABD score set before (SetObjectiveValues) is put back.
    int storedscore = GetObjective(0).GetObjectiveMaxValue();


    PrepareObjectives(pSpotActivity);


    GetObjective(0).SetObjectiveMaxValue(storedscore);
}


// 0x83890DE8
bool OwnTheSpotMissionBackEnd::GetIsTurnBased()
{
    GameBackEnd *gameBE = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
    return gameBE->GetGameMode() == CommonBackEnd::GM_PartyPlay || gameBE->GetIsNetworkGame();
}

// 0x83890E58
void OwnTheSpotMissionBackEnd::SetInZone(bool bInZone)
{
    mbInSpotChallengeZone = bInZone;
}

// 0x83890E70
bool OwnTheSpotMissionBackEnd::GetInZone()
{
    return mbInSpotChallengeZone;
}

// 0x83890E80
void OwnTheSpotMissionBackEnd::SetFirstTime(bool bDone)
{
    mbSpotChallengeFirstTime = bDone;
}

// 0x83890E98
bool OwnTheSpotMissionBackEnd::GetFirstTime()
{
    return mbSpotChallengeFirstTime;
}

// 0x83890EA8
void OwnTheSpotMissionBackEnd::SetObjectiveValues(int intGoalABD)
{
    SetOTSObjective(intGoalABD);
}

// 0x83890ED8
void OwnTheSpotMissionBackEnd::Reset()
{
    GetObjective(0).SetObjectiveCurrentValue(0);
}
// 0x83890F10
void OwnTheSpotMissionBackEnd::SetWinState(bool bEnable)
{
    mbWinState = bEnable;

    ResetMissionOptions();
    if (bEnable)
    {
        AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
        AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
        AddEndMissionOption(eSk8BEEndMissionOptions_OnlineScores);
        AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
    }
    else
    {
        AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
        AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
        AddEndMissionOption(eSk8BEEndMissionOptions_Quit);
    }
}

// 0x83890FB0
const char *OwnTheSpotMissionBackEnd::GetRaceHUDCurrentPlayerValue()
{
    EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, GetCurrentScore(), false);
    return mScratchBuffer;
}
// 0x83890FF8
const char *OwnTheSpotMissionBackEnd::GetRaceHUDPlayerValue(int playerIndex)
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
    EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerScore(playerIndex), false);

    return mScratchBuffer;
}
// 0x83891050
void OwnTheSpotMissionBackEnd::OnLeaderboardRefresh()
{
    if (MissionBackEndManager::IsPartyPlayMission())
    {
        SetLeaderboardType(eLeaderboardType_PartyPlayFinal);


        PlayersBackEnd *playerBackEnd = static_cast<PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
        int index = playerBackEnd->GetPlayerIndexByRank(1);
        int index2 = playerBackEnd->GetPlayerIndexByRank(2);

        // Only a clear winner scores (no point on a tie).
        if (playerBackEnd->GetPlayerScore(index) > playerBackEnd->GetPlayerScore(index2))
            playerBackEnd->SetPlayerPoints(index, playerBackEnd->GetPlayerPoints(index) + 1);

        for (int i = 0; i < playerBackEnd->GetNumPlayers(); i++)
        {
            for (int j = 0; j < playerBackEnd->GetNumPlayers(); j++)
            {
                if (i == j)
                    continue;

                // Fewer points but a better rank: swap the two ranks.
                if (playerBackEnd->GetPlayerPoints(i) < playerBackEnd->GetPlayerPoints(j) && playerBackEnd->GetPlayerRank(i) < playerBackEnd->GetPlayerRank(j))
                {
                    int temp = playerBackEnd->GetPlayerRank(i);
                    playerBackEnd->SetPlayerRank(i, playerBackEnd->GetPlayerRank(j));
                    playerBackEnd->SetPlayerRank(j, temp);
                }
            }


            playerBackEnd->SetPlayerScore(i, 0);
        }
    }
}
/// Party play flips the round board to the wins board on a button press.
// 0x83891218
bool OwnTheSpotMissionBackEnd::GetLeaderboardDoRefreshOnButtonPress()
{
    if (MissionBackEndManager::IsPartyPlayMission() && mLeaderboardType != eLeaderboardType_PartyPlayFinal)
    {
        return true;
    }
    return false;
}
// 0x83891268
void OwnTheSpotMissionBackEnd::SetLeaderboardType(eLeaderboardType leaderboardType)
{
    mLeaderboardType = leaderboardType;
    mNumLeaderboardColumns = 3;

    if (mLeaderboardType == eLeaderboardType_Final)
    {
        mLeaderboardColumns[0] = eLeaderboardColumn_Position;
        mLeaderboardColumns[1] = eLeaderboardColumn_Name;
        mLeaderboardColumns[2] = eLeaderboardColumn_Score;
        if (MissionBackEndManager::IsOnlineMission() && Net::GetAttributeValueBool(Net::Attribute_IsRanked))
        {
            mLeaderboardColumns[mNumLeaderboardColumns++] = eLeaderboardColumn_ProgressionPoints;
        }
    }
    else
    {
        mLeaderboardColumns[0] = eLeaderboardColumn_Position;
        mLeaderboardColumns[1] = eLeaderboardColumn_Name;
        mLeaderboardColumns[2] = eLeaderboardColumn_Wins;
    }
}
// 0x83891358
const char *OwnTheSpotMissionBackEnd::GetRaceHUDLapField()
{
    Challenge::cChallengeStatus &cs = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus();

    if (MissionBackEndManager::IsOnlineMission() || MissionBackEndManager::IsPartyPlayMission())
    {
        unsigned int loc_id = kOwnTheSpotLocIdRoundOfRounds;
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id, cs.GetCurrentRound(), cs.GetNumRounds()); SK8_ONLINE(if (const char *endless = Sk8Online::EndlessRoundText(cs.GetCurrentRound())) return endless;)

        // Skips the first character of the formatted text.
        return mScratchBuffer + 1;
    }
    else
    {
        return "";
    }
}
// 0x83891408
unsigned __int64 OwnTheSpotMissionBackEnd::GetCurrentOTS()
{
    return mCurrentOTS;
}
// 0x83891418
void OwnTheSpotMissionBackEnd::SetCurrentOTS(unsigned __int64 newKey)
{
    mCurrentOTS = newKey;
}
// 0x83891430
int OwnTheSpotMissionBackEnd::GetBoundaryState()
{
    return mCurrentBoundaryState;
}
// 0x83891440
void OwnTheSpotMissionBackEnd::SetBoundaryState(int intNewState)
{
    mCurrentBoundaryState = intNewState;
}
// 0x83891458
bool OwnTheSpotMissionBackEnd::IsSessionMarkerOverrideSet()
{
    return mSessionMarkerOverride;
}
// 0x83891468
void OwnTheSpotMissionBackEnd::SetSessionMarkerOverride(bool boolValue)
{
    mSessionMarkerOverride = boolValue;
}
// 0x83891480
const char *OwnTheSpotMissionBackEnd::GetTitle()
{
    unsigned __int64 owntheSpotKey = MissionBackEndManager::GetActiveMissionKey();
    ChallengeRuntime::cActivity *pSpotActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(owntheSpotKey);
    return pSpotActivity->Title();
}

} // namespace BE
} // namespace Sk8
