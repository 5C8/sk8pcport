// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::LeaderBoardCmdTranslator: Apt command translator of the mission leaderboard overlay (title, column
/// headers, rows, messages, Xbox Live gamer card / player review / voice status, post-event timer).

#include "leaderboardcmdtranslator.h"

#include "aptvaluefactory.h"
#include "netattributes.h"
#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_leaderboard.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "be/missions/be_besttrickmission.h"
#include "be/missions/be_deathracemission.h"
#include "be/missions/be_missionmanager.h"
#include "Localizer/localizer.hpp"
#include "net/xbox2/netutil.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

enum
{
    kPositionNameLocId = 0x0F0B4CAE,    ///< String ID (hash) of the "position + name" leaderboard format.
    kTimerTextPublicLocId = 0x2A8B6F15, ///< String ID (hash) of the post-event timer text in public sessions and between rounds.
    kTimerTextPrivateLocId = 0xFBA8FA98 ///< String ID (hash) of the post-event timer text in private sessions.
};

AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetNumberOfPlayers;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetLeaderBoardTitle;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetLeaderBoardTitleDetails;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetRowHeader;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetBottomState;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetMessage;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetNumColumns;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetOptionsEnum;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetRowData;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_FormatPositionName;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_ShowGamerCard;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_ShowPlayerReview;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetVoipStatus;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetTimerText;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_LeaveEvent;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetPlayerIndex;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_CheckForRefresh;
AptNativeFunction *LeaderBoardCmdTranslator::psMethod_GetIsDoRefresh;

// 0x837F20E8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void LeaderBoardCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetNumberOfPlayers);
    APT_REGISTER_METHOD(GetLeaderBoardTitle);
    APT_REGISTER_METHOD(GetLeaderBoardTitleDetails);
    APT_REGISTER_METHOD(GetRowHeader);
    APT_REGISTER_METHOD(GetOptionsEnum);
    APT_REGISTER_METHOD(GetRowData);
    APT_REGISTER_METHOD(GetBottomState);
    APT_REGISTER_METHOD(GetMessage);
    APT_REGISTER_METHOD(GetNumColumns);
    APT_REGISTER_METHOD(FormatPositionName);
    APT_REGISTER_METHOD(ShowGamerCard);
    APT_REGISTER_METHOD(ShowPlayerReview);
    APT_REGISTER_METHOD(GetVoipStatus);
    APT_REGISTER_METHOD(GetTimerText);
    APT_REGISTER_METHOD(LeaveEvent);
    APT_REGISTER_METHOD(GetPlayerIndex);
    APT_REGISTER_METHOD(CheckForRefresh);
    APT_REGISTER_METHOD(GetIsDoRefresh);
}

// 0x837F24B0
/**
  \brief The number of skaters on the leaderboard: the death race skaters, otherwise 1.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetNumberOfPlayers(AptValue *pThis, int nParams)
{
    Sk8::Challenge::eChallengeTypes challengeType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();




    Sk8::BE::DeathRaceMissionBackEnd *raceBE = Sk8::BE::MissionBackEndManager::GetDeathRaceMission();
    int numPlayers;
    switch (challengeType)
    {
    case Sk8::Challenge::eChallengeTypes_DeathRace:
        raceBE->GrabDataFromDatabase();
        numPlayers = raceBE->GetNumberOfSkaters();
        break;

    default:
        numPlayers = 1;
        break;
    }

    return AptValueFactory::CreateInteger(numPlayers);
}

// 0x837F2538
/**
  \brief The leaderboard title: the online challenge name in online and party play, else the challenge template title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetLeaderBoardTitle(AptValue *pThis, int nParams)
{
    Sk8::Challenge::eChallengeTypes challengeType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();
    if (Sk8::BE::MissionBackEndManager::IsOnlineMission() || Sk8::BE::MissionBackEndManager::IsPartyPlayMission())
    {
        return AptValueFactory::CreateString(Sk8::GetOnlineChallengeName(challengeType));
    }
    else
    {
        return AptValueFactory::CreateString(Sk8::Challenge::gChallengeTemplate[challengeType].mTitle);
    }
}

// 0x837F25B8
/**
  \brief The leaderboard's subtitle from the active mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The subtitle as a string, or a debug placeholder when the mission has none.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetLeaderBoardTitleDetails(AptValue *pThis, int nParams)
{
    const char *subTitle = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetLeaderboardSubTitle();

    if (subTitle == NULL)
    {
        return AptValueFactory::CreateString("#Missing Title...");
    }
    return AptValueFactory::CreateString(subTitle);
}

// 0x837F2628
/**
  \brief The leaderboard's column headers.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of the header strings.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetRowHeader(AptValue *pThis, int nParams)
{
    Sk8::BE::BaseMissionBackEnd *baseMission = Sk8::BE::MissionBackEndManager::GetActiveMission();

    AptValue *retval = NULL;
    int numCol = baseMission->GetLeaderboardNumColumns();

    AptValue **detailsArray = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[numCol];

    for (int i = 0; i < numCol; i++)
    {
        detailsArray[i] = AptValueFactory::CreateString(baseMission->GetLeaderboardColumnHeader(i));
    }

    retval = AptValueFactory::CreateArray(numCol, detailsArray);
    delete[] detailsArray;

    return retval;
}

// 0x837F2758
/**
  \brief The state of the leaderboard's bottom bar.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The state as an integer.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetBottomState(AptValue *pThis, int nParams)
{
    Sk8::BE::BaseMissionBackEnd *baseMission = Sk8::BE::MissionBackEndManager::GetActiveMission();
    return AptValueFactory::CreateInteger(baseMission->GetLeaderboardBottomState());
}

// 0x837F27A0
/**
  \brief The leaderboard's message line.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The message as a string; "#" when there is none.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetMessage(AptValue *pThis, int nParams)
{
    Sk8::BE::BaseMissionBackEnd *baseMission = Sk8::BE::MissionBackEndManager::GetActiveMission();
    const char *buf = baseMission->GetLeaderboardMessage();
    if (buf != NULL)
    {
        return AptValueFactory::CreateString(buf);
    }
    else
    {
        return AptValueFactory::CreateString("#");
    }
}

// 0x837F2810
/**
  \brief The number of leaderboard columns.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetNumColumns(AptValue *pThis, int nParams)
{
    Sk8::BE::BaseMissionBackEnd *baseMission = Sk8::BE::MissionBackEndManager::GetActiveMission();
    return AptValueFactory::CreateInteger(baseMission->GetLeaderboardNumColumns());
}

// 0x837F2858
/**
  \brief The options the leaderboard offers (bottom bar buttons).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The options value as an integer.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetOptionsEnum(AptValue *pThis, int nParams)
{
    Sk8::BE::BaseMissionBackEnd *baseMission = Sk8::BE::MissionBackEndManager::GetActiveMission();

    return AptValueFactory::CreateInteger(baseMission->GetLeaderboardOptions());
}

// 0x837F28A0
/**
  \brief The cells of one leaderboard row.
  \param pThis    Unused.
  \param nParams  One: the row (parameter 0).
  \return         An array of the cell strings.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetRowData(AptValue *pThis, int nParams)
{
    Sk8::BE::BaseMissionBackEnd *baseMission = Sk8::BE::MissionBackEndManager::GetActiveMission();

    AptValue *retval = NULL;
    int numCol = baseMission->GetLeaderboardNumColumns();
    AptValue **detailsArray = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[numCol];

    int row = GetIntParam(0);

    for (int i = 0; i < numCol; i++)
    {
        detailsArray[i] = AptValueFactory::CreateString(baseMission->GetLeaderboardCellText(row, i));
    }

    retval = AptValueFactory::CreateArray(numCol, detailsArray);
    delete[] detailsArray;
    return retval;
}

// 0x837F29E0
/**
  \brief Formats a leaderboard position and a player name with the localized format string.
  \param pThis    Unused.
  \param nParams  Two: the position (parameter 0) and the name (parameter 1).
  \return         The formatted text as a string.
*/
#line 175
AptValue *LeaderBoardCmdTranslator::sMethod_FormatPositionName(AptValue *pThis, int nParams)
{
    int pos = GetIntParam(0);
    char localizedString[512];





    unsigned int loc_id = kPositionNameLocId;

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(localizedString, loc_id, pos, GetStringParam(1).c_str());

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(localizedString);
}

// 0x837F2A88
/**
  \brief Opens the Xbox Live gamer card of a leaderboard player.
  \param pThis    Unused.
  \param nParams  One: the player index (parameter 0).
  \return         Undefined.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_ShowGamerCard(AptValue *pThis, int nParams)
{

    int idx = GetIntParam(0);

    Sk8::BE::PlayersBackEnd *playerBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    __int64 peerId = playerBackEnd->GetPlayerPeerID(idx);
    Sk8::Net::ShowGamerCard(Sk8::Net::GetXUIDByUserId(peerId));


    return AptValueFactory::CreateUndefined();
}

// 0x837F2AE8
/**
  \brief Opens the Xbox Live player review of a leaderboard player.
  \param pThis    Unused.
  \param nParams  One: the player index (parameter 0).
  \return         Undefined.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_ShowPlayerReview(AptValue *pThis, int nParams)
{

    int idx = GetIntParam(0);

    Sk8::BE::PlayersBackEnd *playerBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    __int64 peerId = playerBackEnd->GetPlayerPeerID(idx);
    Sk8::Net::ShowPlayerReview(Sk8::Net::GetXUIDByUserId(peerId));


    return AptValueFactory::CreateUndefined();
}

// 0x837F2B48
/**
  \brief The voice chat status of a leaderboard player.
  \param pThis    Unused.
  \param nParams  One: the player index (parameter 0).
  \return         The status (eOnlineVOIPStatus) as an integer; disabled for a player without a peer.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetVoipStatus(AptValue *pThis, int nParams)
{
    int idx = GetIntParam(0);
    int voipStatus = Sk8::BE::eONLINE_VOIP_DISABLED;

    Sk8::BE::PlayersBackEnd *playerBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    __int64 peerID = playerBackEnd->GetPlayerPeerID(idx);

    if (peerID != -1)
    {
        Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
        voipStatus = onlineBackEnd->GetVOIPStatus(peerID);
    }

    return AptValueFactory::CreateInteger(voipStatus);
}

// 0x837F2BD0
/**
  \brief The post-event countdown text: the public text in public sessions or while best trick rounds remain, else the private one.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetTimerText(AptValue *pThis, int nParams)
{
    char buf[64];
    unsigned int locId;

    bool isPublic = !Sk8::Net::GetAttributeValueBool(Sk8::Net::Attribute_IsPrivate);

    if (isPublic)
        locId = kTimerTextPublicLocId;
    else
        locId = kTimerTextPrivateLocId;


    if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_BestTrick && Sk8::BE::MissionBackEndManager::GetBestTrickMission()->GetCurrentRound() < Sk8::BE::MissionBackEndManager::GetBestTrickMission()->GetMaxRounds())
    {
        locId = kTimerTextPublicLocId;
    }

    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    EA::Localizer::LocalizerManager::FormatString(buf, locId, onlineBackEnd->GetPostEventDisplayTime());
    return AptValueFactory::CreateString(buf);
}

// 0x837F2CA0
/**
  \brief Opens the "leave event" confirmation popup.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_LeaveEvent(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_LeaderBoard *be_lb = static_cast<Sk8::BackEndState_LeaderBoard *>(be.GetBackEndState(eSk8HUDState_LeaderBoard));
    be_lb->OpenLeaveEventPopup();
    return AptValueFactory::CreateUndefined();
}

// 0x837F2CE8
/**
  \brief Formats a time in seconds as a localized hours:minutes:seconds.hundredths string.
  \param localizedTimeStr  Receives the text.
  \param time              The time in seconds; negative times show as 0.
*/
void LeaderBoardCmdTranslator::LocalizeTime(char *localizedTimeStr, float time)
{
    if (time < 0.0f)
    {
        time = 0.0f;
    }

    int hours = static_cast<int>(time / 3600.0f);
    int minutes = static_cast<int>(time / 60.0f - hours * 60);
    int seconds = static_cast<int>(time - hours * 60 * 60 - minutes * 60);
    int milliseconds = static_cast<int>((time - static_cast<int>(time)) * 100.0f);  // hundredths, despite the name

    EA::Localizer::LocalizerManager::FormatTime(localizedTimeStr, hours, minutes, seconds, milliseconds, false, 0);
}

// 0x837F2E78
/**
  \brief The player index shown on a leaderboard row.
  \param pThis    Unused.
  \param nParams  One: the row (parameter 0).
  \return         The index as an integer; 0 while no mission runs.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetPlayerIndex(AptValue *pThis, int nParams)
{
    int row = GetIntParam(0);

    if (Sk8::BE::MissionBackEndManager::IsMissionInactive())
        return AptValueFactory::CreateInteger(0);

    int index = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetLeaderboardPlayerIndex(row);

    return AptValueFactory::CreateInteger(index);
}

// 0x837F2EF8
/**
  \brief Lets the leaderboard state refresh its data if it needs to.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_CheckForRefresh(AptValue *pThis, int nParams)
{

    if (Sk8::BE::MissionBackEndManager::IsMissionInactive())
        return AptValueFactory::CreateUndefined();

    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_LeaderBoard *be_lb = static_cast<Sk8::BackEndState_LeaderBoard *>(be.GetBackEndState(eSk8HUDState_LeaderBoard));
    be_lb->CheckForRefresh();

    return AptValueFactory::CreateUndefined();
}

// 0x837F2F58
/**
  \brief Whether the leaderboard refreshes on a button press.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean; false while no mission runs.
*/
AptValue *LeaderBoardCmdTranslator::sMethod_GetIsDoRefresh(AptValue *pThis, int nParams)
{

    if (Sk8::BE::MissionBackEndManager::IsMissionInactive())
        return AptValueFactory::CreateBoolean(false);

    Sk8::BE::BaseMissionBackEnd *baseMission = Sk8::BE::MissionBackEndManager::GetActiveMission();
    return AptValueFactory::CreateBoolean(baseMission->GetLeaderboardDoRefreshOnButtonPress());
}

} // namespace FE
} // namespace Sk8
