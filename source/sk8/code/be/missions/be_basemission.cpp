// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::BaseMissionBackEnd: the data every mission back end gives the front end (title,
/// objectives, time, cash, leaderboard, race HUD, end-of-mission and sign-up options).

#include "be_basemission.h"

#include "be_filmmission.h"
#include "be_missionmanager.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "challenge/sk8challengesystem.h"
#include "Localizer/localizer.hpp"
#include "rw/math/vpu/detail/scalar_operation_inline.h"

// Array sizes as the binary's assert strings spell them (BaseMissionBackEnd::mObjectiveInfo,
// mLeaderboardColumns).
#define MAX_OBJECTIVES 3
#define MAX_LEADERBOARD_COLUMNS 5

enum
{
    kBaseMissionLocIdRaceDNF = 0xFD77EBDD,             ///< Localizer label hash of "ID_RACE_DNF" (score cell of an online player who did not finish).
    kBaseMissionLocIdRoundPoints = 0xB95CB67F ///< Localizer label hash of the round points cell format (label not found in the binary).
};

namespace Sk8 {
namespace BE {

/// Text labels of the sign-up options, by eSk8BESignUpMissionOptions.
const char *gSignUpObjectives[5] = { "ID_COMMON_ACCEPT_CAPS", "ID_COMMON_DECLINE", "ID_COMMON_SKIP_LESSON", "ID_COMMON_WATCH_IT_CAPS", "ID_PAUSEMENU_EXITTUTORIAL" };
/// Text labels of the end-of-mission options, by eSk8BEEndMissionOptions.
sEndMissionObjective gEndMissionObjectives[8] = { { "ID_COMMON_CONTINUE_CAPS" }, { "ID_COMMON_RETRY_CAPS" }, { "ID_MEDIA_VIEW_PHOTO_CAPS" }, { "ID_REPLAY_EDITREPLAY" }, { "ID_COMMON_SAVE_REPLAY_CAPS" }, { "ID_ONLINE_SCORES_CAPS" }, { "ID_DEMO_PHOTOCHALLENGE_VIEWPHOTO" }, { "ID_COMMON_QUIT_CAPS" } };

#line 14
// 0x8388DDD8
BaseMissionBackEnd::BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes challengetype)
    : mMissionType(challengetype)
{
    mNumEndMissionOptions = 0;
    mNumSignUpOptions = 0;
    Reset();

    // Every mission can be accepted or declined.
    AddSignUpOption(eSk8BESignUpMissionOptions_Accept);
    AddSignUpOption(eSk8BESignUpMissionOptions_Decline);
}

// 0x8388DE70
void BaseMissionBackEnd::Reset()
{
    mCurrentTime = 0.0f;
    mTotalTime = 0.5f;
    mEventCash = 0;
    mSponsorCash = 0;
    mbEndResult = false;
    mObjectiveCount = 0;
    mActivePlayerIndex = 0;
    mNumLeaderboardColumns = 1;
    mbWinState = false;
    mMaxRounds = 0;
    mCurrentRound = 0;
    mLeaderboardType = eLeaderboardType_Round;

    for (int i = 0; i < MAX_LEADERBOARD_COLUMNS; i++)
    {
        mLeaderboardColumns[i] = eLeaderboardColumn_Unknown;
    }
}

// 0x8388DF58
Sk8::Challenge::eChallengeTypes BaseMissionBackEnd::GetMissionType()
{
    return mMissionType;
}

// 0x8388DF68
void BaseMissionBackEnd::SetCurrentTime(float time)
{
    mCurrentTime = time;
}

// 0x8388DF80
float BaseMissionBackEnd::GetTickCount()
{
    return mCurrentTime;
}

// 0x8388DF90
void BaseMissionBackEnd::SetTotalTime(float currenttime)
{
    mTotalTime = currenttime;
}

// 0x8388DFA8
float BaseMissionBackEnd::GetTotalTime()
{
    XCORE_ASSERT(mTotalTime >= 0.2f);
    return mTotalTime;
}

// 0x8388E008
void BaseMissionBackEnd::SetEventCash(int cash)
{
    mEventCash = cash;
}

// 0x8388E020
int BaseMissionBackEnd::GetEventCash()
{
    return mEventCash;
}

// 0x8388E030
void BaseMissionBackEnd::SetSponsorCash(int cash)
{
    mSponsorCash = cash;
}

// 0x8388E048
int BaseMissionBackEnd::GetSponsorCash()
{
    return mSponsorCash;
}

// 0x8388E058
void BaseMissionBackEnd::SetCurrentScore(int score)
{

    int index = GetPointRequirementObjectiveIndex();
    if (index >= 0)
    {
        GetObjective(index).SetObjectiveCurrentValue(score);
    }
}

// 0x8388E0B8
int BaseMissionBackEnd::GetCurrentScore()
{

    int index = GetPointRequirementObjectiveIndex();
    return index >= 0 ? GetObjective(index).GetObjectiveCurrentValue() : 0;
}

// 0x8388E118
int BaseMissionBackEnd::GetScoreToBeat()
{

    int index = GetPointRequirementObjectiveIndex();
    return index >= 0 ? GetObjective(index).GetObjectiveMaxValue() : 0;
}

// 0x8388E178
void BaseMissionBackEnd::SetScoreToBeat(int score)
{

    int index = GetPointRequirementObjectiveIndex();
    if (index >= 0)
    {
        GetObjective(index).SetObjectiveMaxValue(score);
    }
}

// 0x8388E1D8
void BaseMissionBackEnd::SetEndResult(bool win)
{
    mbEndResult = win;
}

// 0x8388E1F0
bool BaseMissionBackEnd::GetEndResult()
{
    return mbEndResult;
}

// 0x8388E200
void BaseMissionBackEnd::SetMaxRounds(int maxRounds)
{
    mMaxRounds = maxRounds;
}

// 0x8388E218
int BaseMissionBackEnd::GetMaxRounds() const
{
    return mMaxRounds;
}

// 0x8388E228
void BaseMissionBackEnd::SetCurrentRound(int currentRound)
{
    mCurrentRound = currentRound;
}

// 0x8388E240
int BaseMissionBackEnd::GetCurrentRound() const
{
    return mCurrentRound;
}

// 0x8388E250
void BaseMissionBackEnd::SetActivePlayerIndex(int index)
{
    mActivePlayerIndex = index;
}

// 0x8388E268
int BaseMissionBackEnd::GetActivePlayerIndex()
{
    return mActivePlayerIndex;
}

// 0x8388E278
void BaseMissionBackEnd::GrabCommonData()
{
    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();
    XCORE_ASSERT(key);

    // Only checks that the active mission is in the challenge database.
    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
    XCORE_ASSERT(pActivity);
}

// 0x8388E328
ChallengeObjectiveItem &BaseMissionBackEnd::GetObjective(int index)
{
    XCORE_ASSERT(index>=0 && index<MAX_OBJECTIVES);
    return mObjectiveInfo[index];
}

// 0x8388E398
const char *BaseMissionBackEnd::GetTitle()
{
    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();

    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);

    if (pActivity)
        return pActivity->Title();
    else
        return "#Bad Title";
}


// 0x8388E420
const char *BaseMissionBackEnd::GetDescription()
{
    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();

    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);

    if (pActivity)
        return pActivity->Description();
    else
        return "#Bad Description";
}


// 0x8388E4A8
const char *BaseMissionBackEnd::GetLocation()
{
    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();

    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);

    if (pActivity)
        return pActivity->LocationID();
    else
        return "#Bad Location";
}
/// Makes objective \a index a text-only (tutorial) objective showing \a halID, formatted with
/// \a points when there are any.
// 0x8388E530
void BaseMissionBackEnd::SetObjectiveHALString(int index, const char *halID, int points, bool clearComplete)
{
    GetObjective(index).Reset();

    if (points > 0)
    {
        unsigned int testHash = EA::Localizer::LocalizerManager::StringHash(halID);
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, points);
        GetObjective(index).SetHALString(eastl::string(mScratchBuffer));
    }
    else
    {
        GetObjective(index).SetHALString(eastl::string(halID));
    }
    GetObjective(index).SetObjectiveComplete(!clearComplete);
    GetObjective(index).SetObjectiveType(eObjective_Tutorial);
    mObjectiveCount = index + 1;
}


// 0x8388E670
int BaseMissionBackEnd::GetNumEndMissionOptions()
{
    return mNumEndMissionOptions;
}

// 0x8388E680
void BaseMissionBackEnd::ResetMissionOptions()
{
    mNumEndMissionOptions = 0;
}

// 0x8388E698
eSk8BEEndMissionOptions BaseMissionBackEnd::GetEndMissionOption(int index)
{
    XCORE_ASSERT(index>=0 && index<mNumEndMissionOptions);
    return mEndMissionOptions[index];
}

// 0x8388E710
const char *BaseMissionBackEnd::GetEndMissionOptionText(int index)
{
    XCORE_ASSERT(index >=0 && index<mNumEndMissionOptions);
    return gEndMissionObjectives[mEndMissionOptions[index]].mText;
}

// 0x8388E798
void BaseMissionBackEnd::AddEndMissionOption(eSk8BEEndMissionOptions missionoption)
{
    XCORE_ASSERT(mNumEndMissionOptions<eSk8BEEndMissionOptions_Max);
    mEndMissionOptions[mNumEndMissionOptions] = missionoption;
    mNumEndMissionOptions++;
}

// 0x8388E818
int BaseMissionBackEnd::GetNumSignUpOptions()
{
    return mNumSignUpOptions;
}

// 0x8388E828
const char *BaseMissionBackEnd::GetSignUpOptionText(int index)
{
    XCORE_ASSERT(index >=0 && index<mNumSignUpOptions);
    return gSignUpObjectives[mSignUpOptions[index]];
}
// 0x8388E8B0
eSk8BESignUpMissionOptions BaseMissionBackEnd::GetSignUpOption(int index)
{
    XCORE_ASSERT(index >=0 && index<mNumSignUpOptions);
    return mSignUpOptions[index];
}

// 0x8388E928
void BaseMissionBackEnd::AddSignUpOption(eSk8BESignUpMissionOptions missionsignup)
{
    XCORE_ASSERT(mNumSignUpOptions >=0 && mNumSignUpOptions< Sk8::BE::eSk8BESignUpMissionOptions_Max);
    mSignUpOptions[mNumSignUpOptions] = missionsignup;
    mNumSignUpOptions++;
}

// 0x8388E9B8
void BaseMissionBackEnd::ResetSignUpOptions()
{
    mNumSignUpOptions = 0;
}

// 0x8388E9D0
void BaseMissionBackEnd::PrepareObjectives(ChallengeRuntime::cActivity *pActivity)
{
    XCORE_ASSERT(pActivity);
    mObjectiveCount = MissionBackEndManager::GetObjectiveHelper()->FillInObjectives(pActivity, mObjectiveInfo);
}

// 0x8388EA50
void BaseMissionBackEnd::SetObjectiveComplete(int index, bool isComplete)
{
    XCORE_ASSERT(index <= MAX_OBJECTIVES);
    GetObjective(index).SetObjectiveComplete(isComplete);
}

// 0x8388EAC0
void BaseMissionBackEnd::MarkAllTrickObjectives(bool isComplete)
{
    for (unsigned int i = 0; i < MAX_OBJECTIVES; i++)
    {
        if (GetObjective(i).GetObjectiveType() == eObjective_GeneralTrickObjective)
        {
            GetObjective(i).SetObjectiveComplete(isComplete);
        }
        else if (GetObjective(i).GetObjectiveType() == eObjective_GeneralTrickObjectiveSingle)
        {
            GetObjective(i).SetObjectiveComplete(isComplete);
        }
    }
}

// 0x8388EB78
void BaseMissionBackEnd::IncrementTrickType(Sk8::Score::ETrickType tricktype)
{
    for (int i = 0; i < mObjectiveCount; i++)
    {
        if (GetObjective(i).GetObjectiveType() == eObjective_TrickType)
        {
            if (GetObjective(i).GetObjectiveTrickType(0) == tricktype)
            {
                GetObjective(i).AddObjectiveCurrentValue(1);
                break;
            }
        }
    }
}

// 0x8388EC20
const char *BaseMissionBackEnd::GetLeaderboardSubTitle()
{
    GameBackEnd *gameBE = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));

    // Online and party play leaderboards show where the challenge is, the others its title.
    if (gameBE->GetGameMode() == CommonBackEnd::GM_OnlineChallenge || gameBE->GetGameMode() == CommonBackEnd::GM_PartyPlay || gameBE->GetGameMode() == CommonBackEnd::GM_OnlineFreeSkate)
    {
        unsigned int loc_id = EA::Localizer::LocalizerManager::StringHash(GetLocation());
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
        return mScratchBuffer;
    }
    else
    {
        unsigned int loc_id = EA::Localizer::LocalizerManager::StringHash(GetTitle());
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, loc_id);
        return mScratchBuffer;
    }
}

// 0x8388ECF8
const char *BaseMissionBackEnd::GetLeaderboardColumnHeader(int index)
{
    XCORE_ASSERT(index >= 0 && index < MAX_LEADERBOARD_COLUMNS);

    switch (mLeaderboardColumns[index])
    {
    case eLeaderboardColumn_Position:
        return "#";

    case eLeaderboardColumn_Name:
        if (MissionBackEndManager::IsOnlineMission())
            return "ID_LEADERBOARD_GAMERTAG_LOWER";
        else
            return "ID_LEADERBOARD_NAME_HEADER";

    case eLeaderboardColumn_Score:
        return "ID_LEADERBOARD_SCORE_HEADER";
    case eLeaderboardColumn_Status:
        return "ID_LEADERBOARD_STATUS_HEADER";
    case eLeaderboardColumn_Gates:
        return "ID_LEADERBOARD_GATESMISSED_HEADER";
    case eLeaderboardColumn_Time:
        return "ID_LEADERBOARD_TIME_HEADER";
    case eLeaderboardColumn_Letters:
        return "ID_LEADERBOARD_LETTERS_HEADER";
    case eLeaderboardColumn_Points:
        return "ID_LEADERBOARD_POINTS_HEADER";
    case eLeaderboardColumn_Penalty:
        return "#";
    case eLeaderboardColumn_Wins:
        return "ID_LEADERBOARD_WINS_HEADER";
    case eLeaderboardColumn_ProgressionPoints:
        return "ID_LEADERBOARD_HEADER_PROG_POINTS";

    default:




        XCORE_ASSERT(false);
    }

    return NULL;
}

// 0x8388EE80
const char *BaseMissionBackEnd::GetLeaderboardCellText(int row, int column)
{
    XCORE_ASSERT(row >= 0);
    XCORE_ASSERT(column >= 0 && column < MAX_LEADERBOARD_COLUMNS);

    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));
    int index = playerBackEnd->GetPlayerIndexByRank(row + 1);

    switch (mLeaderboardColumns[column])
    {
    case eLeaderboardColumn_Position:
        rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%d.", row + 1);
        break;

    case eLeaderboardColumn_Name:
        rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "%s", playerBackEnd->GetPlayerLongName(index));
        break;

    case eLeaderboardColumn_Score:
        // An online player without a score did not finish. Packed strings start with a format
        // byte: the text follows it.
        if (MissionBackEndManager::IsOnlineMission() && playerBackEnd->GetPlayerScore(index) == 0)
        {
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, kBaseMissionLocIdRaceDNF, playerBackEnd->GetPlayerPoints(index));
            return mScratchBuffer + 1;
        }
        EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerScore(index), false);

        break;

    case eLeaderboardColumn_Time:
        LocalizeTime(mScratchBuffer, playerBackEnd->GetPlayerSplitTime(index));
        break;

    case eLeaderboardColumn_Points:
        if (mLeaderboardType == eLeaderboardType_Round)
        {
            unsigned int locId = kBaseMissionLocIdRoundPoints;
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, locId, playerBackEnd->GetPlayerPoints(index));
            return mScratchBuffer + 1;
        }
        else
        {
            EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerPoints(index), false);
        }
        break;

    case eLeaderboardColumn_Wins:
        EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerPoints(index), false);
        break;

    case eLeaderboardColumn_ProgressionPoints:
        EA::Localizer::LocalizerManager::FormatNumber(mScratchBuffer, playerBackEnd->GetPlayerProgressionPoints(index), false);
        break;

    case eLeaderboardColumn_Status:
    case eLeaderboardColumn_Gates:
    case eLeaderboardColumn_Letters:
    case eLeaderboardColumn_Penalty:
        // The binary passes an extra (unused) 0 argument.
        rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "TODO", 0);
        break;

    default:
        rw::core::stdc::Snprintf(mScratchBuffer, sizeof(mScratchBuffer), "Unknown", 0);
        break;
    }

    return mScratchBuffer;
}



// 0x8388F178
int BaseMissionBackEnd::GetLeaderboardPlayerIndex(int row) const
{
    const PlayersBackEnd *playerBackEnd = static_cast<const PlayersBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PLAYERS));

    int index = playerBackEnd->GetPlayerIndexByRank(row + 1);

    return index;
}

// 0x8388F1C0
const char *BaseMissionBackEnd::GetLeaderboardMessage()
{
    if (mLeaderboardType == eLeaderboardType_Round || mLeaderboardType == eLeaderboardType_Overall)
    {
        if (mCurrentRound < mMaxRounds)
            return "ID_LEADERBOARD_ADVANCED_NEXT_ROUND";
    }
    else if (mLeaderboardType == eLeaderboardType_Final)
    {
        if (MissionBackEndManager::IsPartyPlayMission())
            return "#";
        else if (mCurrentRound < mMaxRounds)
            return "ID_LEADERBOARD_ADVANCED_NEXT_ROUND";
        else if (MissionBackEndManager::GetPlayerOverallRank(0) >= 1)
            return "ID_LEADERBOARD_LOST_CHALLENGE";
    }

    return "#";
}


// 0x8388F2A8
eSk8HUDLeaderboardBottomScreen BaseMissionBackEnd::GetLeaderboardBottomState()
{
    if (MissionBackEndManager::IsPartyPlayMission() || MissionBackEndManager::IsOnlineMission())
    {
        return eSk8HUDLeaderboardBottomState_Message;
    }

    // The winner of the last round sees the cash won, the others a message.
    if (mLeaderboardType == eLeaderboardType_Final)
    {
        return (eSk8HUDLeaderboardBottomScreen)(MissionBackEndManager::GetPlayerOverallRank(0) != 1);
    }

    return eSk8HUDLeaderboardBottomState_Message;
}
// 0x8388F320
eSk8HUDLeaderboardOptions BaseMissionBackEnd::GetLeaderboardOptions()
{
    if (mLeaderboardType == eLeaderboardType_Final)
    {
        if (MissionBackEndManager::IsPartyPlayMission())
        {
            return eSk8HUDLeaderboardOptions_Proceed;
        }
        else
        {
            // Continue/Retry for the winner, Retry/Quit for the others.
            return (eSk8HUDLeaderboardOptions)((MissionBackEndManager::GetPlayerOverallRank(0) != 1) + eSk8HUDLeaderboardOptions_ContinueRetry);
        }
    }
    else if (mLeaderboardType == eLeaderboardType_PartyPlayFinal)
    {
        return eSk8HUDLeaderboardOptions_PartyPlayFinal;
    }
    return eSk8HUDLeaderboardOptions_Proceed;
}

// 0x8388F3B0
void BaseMissionBackEnd::LocalizeTime(char *localizedTimeStr, float time)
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

// 0x8388F540
void BaseMissionBackEnd::GetTimeFromFloat(float time, int &hours, int &minutes, int &seconds, int &milliseconds, bool roundUp) const
{
    if (time < 0.0f)
    {
        time = 0.0f;
    }

    if (roundUp)
    {
        int intTime = (int)rw::math::vpu::Ceil(time);
        hours = intTime / 3600;
        minutes = intTime / 60 - hours * 60;
        seconds = intTime - hours * 60 * 60 - minutes * 60;
        milliseconds = 0;
    }
    else
    {
        hours = (int)(time / 3600.0f);
        minutes = (int)(time / 60.0f - hours * 60);
        seconds = (int)(time - hours * 60 * 60 - minutes * 60);
        milliseconds = (int)((time - (int)time) * 100.0f);
    }
}


// 0x8388F790
const char *BaseMissionBackEnd::GetRaceHUDTitle()
{
    // Online and party play races are titled by challenge type, the others by their own title.
    // Packed strings start with a format byte: the text follows it.

    GameBackEnd *gameBE = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
    if (gameBE->GetGameMode() == CommonBackEnd::GM_OnlineChallenge || gameBE->GetGameMode() == CommonBackEnd::GM_OnlineFreeSkate)
    {
        unsigned int hash = EA::Localizer::LocalizerManager::StringHash(GetOnlineChallengeName(mMissionType));
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, hash);

        return mScratchBuffer + 1;
    }
    else if (gameBE->GetGameMode() == CommonBackEnd::GM_PartyPlay)
    {
        unsigned int hash = EA::Localizer::LocalizerManager::StringHash(GetOnlineChallengeName(mMissionType));
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, hash);

        return mScratchBuffer + 1;
    }
    else
    {
        unsigned int hash = EA::Localizer::LocalizerManager::StringHash(GetTitle());
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, hash);

        return mScratchBuffer + 1;
    }
}

// 0x8388F890
void BaseMissionBackEnd::SetObjectiveCount(int count)
{
    mObjectiveCount = count;
}

// 0x8388F8A8
int BaseMissionBackEnd::GetObjectiveCount()
{
    return mObjectiveCount;
}

// 0x8388F8B8
bool BaseMissionBackEnd::GetWinState()
{
    return mbWinState;
}

// 0x8388F8C8
void BaseMissionBackEnd::SetWinState(bool bEnable)
{
    mbWinState = bEnable;

    ResetMissionOptions();
    if (mbWinState)
    {
        AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
        AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
        AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
    }
    else
    {
        AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
        AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
        AddEndMissionOption(eSk8BEEndMissionOptions_Quit);
    }
}

// 0x8388F960
const char *BaseMissionBackEnd::GetIconString()
{
    if (mMissionType == Challenge::eChallengeTypes_Unknown)
    {
        return Challenge::gChallengeTemplate[0].mNoPathIcon;
    }

    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();
    // A film mission runs inside another mission: its own key decides the path.
    if (mMissionType == Challenge::eChallengeTypes_Film)
    {
        key = MissionBackEndManager::GetFilmMission()->GetFilmMissionKey();
    }
    XCORE_ASSERT(key);

    MissionPathType missiontype = MissionBackEndManager::GetMissionPathType(key);

    switch (missiontype)
    {
    case eMissionType_NoPath:
        break;

    case eMissionType_Hero:
        return Challenge::gChallengeTemplate[mMissionType].mHeroIcon;
        break;

    case eMissionType_AntiHero:
        return Challenge::gChallengeTemplate[mMissionType].mAntiHeroIcon;
        break;
    }

    return Challenge::gChallengeTemplate[mMissionType].mNoPathIcon;
}


// 0x8388FA80
void BaseMissionBackEnd::ResetCharacterIDs()
{
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; i++)
    {
        mCharacterIDs[i] = 0;
    }
}

// 0x8388FAC8
unsigned __int64 BaseMissionBackEnd::GetCharacterID(int intIndex)
{
    XCORE_ASSERT(intIndex >=0 && intIndex<Net::MAX_GAME_PLAYERS);
    return mCharacterIDs[intIndex];
}
// 0x8388FB38
void BaseMissionBackEnd::SetCharacterID(int intIndex, unsigned __int64 newID)
{
    XCORE_ASSERT(intIndex >=0 && intIndex<Net::MAX_GAME_PLAYERS);
    mCharacterIDs[intIndex] = newID;
}
// 0x8388FBB0
bool BaseMissionBackEnd::CharacterNotInMission(unsigned __int64 checkID)
{
    bool boolReturn = true;
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; i++)
    {
        if (mCharacterIDs[i] == checkID)
            boolReturn = false;
    }

    return boolReturn;
}
// 0x8388FC18
void BaseMissionBackEnd::SwapCharacterIDs(int intSource, int intTarget)
{
    if (intSource == intTarget)
        return;

    unsigned __int64 swapKey = mCharacterIDs[intSource];
    mCharacterIDs[intSource] = mCharacterIDs[intTarget];
    mCharacterIDs[intTarget] = swapKey;
}
// 0x8388FC98
void BaseMissionBackEnd::ShuffleCharacterIDs(int intPlayerCount)
{
    for (int i = 1; i < intPlayerCount; i++)
    {
        // Fisher-Yates on the challenge system's random numbers; the first player keeps its id.
        int intRandom = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetChallengeStatus().GetRandomNumberRange(i, intPlayerCount - 1);
        SwapCharacterIDs(i, intRandom);
    }
}
// 0x8388FD38
void BaseMissionBackEnd::SetProSpotObjective(int index, int intValue, int intGoalValue)
{
    mObjectiveInfo[index].SetObjectiveTargetValue(intValue);
    mObjectiveInfo[index].SetObjectiveMaxValue(intGoalValue);
}

// 0x8388FDA0
void BaseMissionBackEnd::SetOTSObjective(int intGoalValue)
{
    mObjectiveInfo[0].SetObjectiveMaxValue(intGoalValue);
}
/// Index of the first objective that has a point requirement, or -1.
// 0x8388FDD8
int BaseMissionBackEnd::GetPointRequirementObjectiveIndex()
{
    for (int i = 0; i < MAX_OBJECTIVES; i++)
    {


        if (GetObjective(i).GetObjectiveType() == eObjective_Points || GetObjective(i).GetObjectiveType() == eObjective_BreakBones || GetObjective(i).GetObjectiveType() == eObjective_LinePoints)
        {
            return i;
        }
    }
    return -1;
}

} // namespace BE
} // namespace Sk8
