// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MissionCmdTranslator: the "Mission" Apt command translator, which gives the challenge screens and
/// race HUDs the active mission's texts, objectives, players, positions, timers and icons.

#include "missioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "netattributes.h"
#include "be/be_game.h"
#include "be/be_online.h"
#include "be/be_players.h"
#include "be/missions/be_followmemission.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_spotracemission.h"
#include "challenge/sk8challengesystem.h"
#include "fe/localize/languagemanager.h"
#include "net/NetUtil.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"

namespace Sk8 {
namespace FE {

/// The simulation singleton (owner of the challenge system and the skater manager).
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

enum
{
    /// Player slots of the players back end (PlayersBackEnd::mPlayers), observers included.
    kNumPlayerSlots = 7
};

/// Localized string labels (hashes) GetTimerHUDText formats the seconds of an under-a-minute timer with; their
/// text lives in the language data, not in the binary.
enum
{
    kLabel_TimerSecondsUnderTen = 0xFCD52836,
    kLabel_TimerSeconds = 0x0B896F95
};

AptNativeFunction *MissionCmdTranslator::psMethod_GetChallengeTypeName;
AptNativeFunction *MissionCmdTranslator::psMethod_GetChallengeType;
AptNativeFunction *MissionCmdTranslator::psMethod_GetChallengeTypeNameFromType;
AptNativeFunction *MissionCmdTranslator::psMethod_GetTitle;
AptNativeFunction *MissionCmdTranslator::psMethod_GetDescription;
AptNativeFunction *MissionCmdTranslator::psMethod_GetLocation;
AptNativeFunction *MissionCmdTranslator::psMethod_GetCurrentScore;
AptNativeFunction *MissionCmdTranslator::psMethod_GetCurrentTime;
AptNativeFunction *MissionCmdTranslator::psMethod_GetIsTurnBased;
AptNativeFunction *MissionCmdTranslator::psMethod_GetNumberOfMissions;
AptNativeFunction *MissionCmdTranslator::psMethod_GetEventCash;
AptNativeFunction *MissionCmdTranslator::psMethod_GetSponsorCash;
AptNativeFunction *MissionCmdTranslator::psMethod_GetObjectiveTitle;
AptNativeFunction *MissionCmdTranslator::psMethod_GetObjectiveResult;
AptNativeFunction *MissionCmdTranslator::psMethod_GetObjectiveStatus;
AptNativeFunction *MissionCmdTranslator::psMethod_GetObjectiveType;
AptNativeFunction *MissionCmdTranslator::psMethod_GetObjectiveCount;
AptNativeFunction *MissionCmdTranslator::psMethod_GetNumEndMissionOptions;
AptNativeFunction *MissionCmdTranslator::psMethod_GetEndMissionOptionText;
AptNativeFunction *MissionCmdTranslator::psMethod_GetNumSignUpOptions;
AptNativeFunction *MissionCmdTranslator::psMethod_GetSignUpOption;
AptNativeFunction *MissionCmdTranslator::psMethod_GetSignupMissionType;
AptNativeFunction *MissionCmdTranslator::psMethod_GetSignupMissionPath;
AptNativeFunction *MissionCmdTranslator::psMethod_GetPlayersData;
AptNativeFunction *MissionCmdTranslator::psMethod_GetNumberOfPlayers;
AptNativeFunction *MissionCmdTranslator::psMethod_GetLocalPlayerIndex;
AptNativeFunction *MissionCmdTranslator::psMethod_GetCurrentPlayerPosition;
AptNativeFunction *MissionCmdTranslator::psMethod_GetActivePlayerIndex;
AptNativeFunction *MissionCmdTranslator::psMethod_GetOnlineFreeskatePositions;
AptNativeFunction *MissionCmdTranslator::psMethod_GetIsOnlineMission;
AptNativeFunction *MissionCmdTranslator::psMethod_GetIsLocalPlayerObserver;
AptNativeFunction *MissionCmdTranslator::psMethod_GetIsPartyPlayMission;
AptNativeFunction *MissionCmdTranslator::psMethod_GetIsRankedMission;
AptNativeFunction *MissionCmdTranslator::psMethod_GetRaceHUDTitle;
AptNativeFunction *MissionCmdTranslator::psMethod_GetRaceHUDStyle;
AptNativeFunction *MissionCmdTranslator::psMethod_GetRaceHUDCurrentPlayerValue;
AptNativeFunction *MissionCmdTranslator::psMethod_GetRaceHUDLapField;
AptNativeFunction *MissionCmdTranslator::psMethod_GetTimerHUDText;
AptNativeFunction *MissionCmdTranslator::psMethod_GetDistanceHUDText;
AptNativeFunction *MissionCmdTranslator::psMethod_GetSpotRaceObjective;
AptNativeFunction *MissionCmdTranslator::psMethod_GetOldSpotRaceObjective;
AptNativeFunction *MissionCmdTranslator::psMethod_UpdateRaceHUDMissionData;
AptNativeFunction *MissionCmdTranslator::psMethod_GetWinState;
AptNativeFunction *MissionCmdTranslator::psMethod_GetIconString;
AptNativeFunction *MissionCmdTranslator::psMethod_GetChallengeIconString;
AptNativeFunction *MissionCmdTranslator::psMethod_GetViewingPlayerName;
AptNativeFunction *MissionCmdTranslator::psMethod_GetTeleportOverlayTitle;
AptNativeFunction *MissionCmdTranslator::psMethod_GetTeleportOverlayIconString;
AptNativeFunction *MissionCmdTranslator::psMethod_GetIsMissionInactive;

// 0x837C4718
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void MissionCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetNumberOfMissions);

    APT_REGISTER_METHOD(GetEventCash);
    APT_REGISTER_METHOD(GetSponsorCash);

    APT_REGISTER_METHOD(GetChallengeTypeName);
    APT_REGISTER_METHOD(GetChallengeType);
    APT_REGISTER_METHOD(GetChallengeTypeNameFromType);
    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetDescription);
    APT_REGISTER_METHOD(GetLocation);
    APT_REGISTER_METHOD(GetCurrentScore);
    APT_REGISTER_METHOD(GetCurrentTime);

    APT_REGISTER_METHOD(GetIsTurnBased);

    APT_REGISTER_METHOD(GetObjectiveTitle);
    APT_REGISTER_METHOD(GetObjectiveResult);
    APT_REGISTER_METHOD(GetObjectiveStatus);
    APT_REGISTER_METHOD(GetObjectiveCount);
    APT_REGISTER_METHOD(GetObjectiveType);

    APT_REGISTER_METHOD(GetNumberOfPlayers);
    APT_REGISTER_METHOD(GetCurrentPlayerPosition);
    APT_REGISTER_METHOD(GetActivePlayerIndex);
    APT_REGISTER_METHOD(GetOnlineFreeskatePositions);

    APT_REGISTER_METHOD(GetLocalPlayerIndex);
    APT_REGISTER_METHOD(GetPlayersData);

    APT_REGISTER_METHOD(GetIsOnlineMission);
    APT_REGISTER_METHOD(GetIsLocalPlayerObserver);
    APT_REGISTER_METHOD(GetIsRankedMission);
    APT_REGISTER_METHOD(GetIsPartyPlayMission);

    APT_REGISTER_METHOD(GetNumEndMissionOptions);
    APT_REGISTER_METHOD(GetEndMissionOptionText);

    APT_REGISTER_METHOD(GetNumSignUpOptions);
    APT_REGISTER_METHOD(GetSignUpOption);
    APT_REGISTER_METHOD(GetSignupMissionType);
    APT_REGISTER_METHOD(GetSignupMissionPath);


    APT_REGISTER_METHOD(GetRaceHUDTitle);
    APT_REGISTER_METHOD(GetRaceHUDStyle);
    APT_REGISTER_METHOD(GetRaceHUDCurrentPlayerValue);
    APT_REGISTER_METHOD(GetRaceHUDLapField);

    APT_REGISTER_METHOD(GetTimerHUDText);
    APT_REGISTER_METHOD(GetDistanceHUDText);

    APT_REGISTER_METHOD(GetSpotRaceObjective);
    APT_REGISTER_METHOD(GetOldSpotRaceObjective);

    APT_REGISTER_METHOD(UpdateRaceHUDMissionData);

    APT_REGISTER_METHOD(GetWinState);
    APT_REGISTER_METHOD(GetIconString);

    APT_REGISTER_METHOD(GetChallengeIconString);


    APT_REGISTER_METHOD(GetViewingPlayerName);

    APT_REGISTER_METHOD(GetTeleportOverlayTitle);
    APT_REGISTER_METHOD(GetTeleportOverlayIconString);
    APT_REGISTER_METHOD(GetIsMissionInactive);
}

// 0x837C5130
/**
  \brief The display name of the active mission's challenge type.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string ("#Not in a challenge!" without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetChallengeTypeName(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateString("#Not in a challenge!");
    }

    Challenge::eChallengeTypes challengeType = BE::MissionBackEndManager::GetActiveMissionType();

    return AptValueFactory::CreateString(Challenge::gChallengeTemplate[challengeType].mTitle);
}

// 0x837C5198
/**
  \brief The active mission's challenge type.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Challenge::eChallengeTypes value as an integer.
*/
AptValue *MissionCmdTranslator::sMethod_GetChallengeType(AptValue *pThis, int nParams)
{
    Challenge::eChallengeTypes challengeType = BE::MissionBackEndManager::GetActiveMissionType();

    return AptValueFactory::CreateInteger(challengeType);
}

// 0x837C51D0
/**
  \brief The display name of a challenge type.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the Challenge::eChallengeTypes value.
  \return         The name as a string.
*/
AptValue *MissionCmdTranslator::sMethod_GetChallengeTypeNameFromType(AptValue *pThis, int nParams)
{
    Challenge::eChallengeTypes challengeType = static_cast<Challenge::eChallengeTypes>(GetIntParam(0));

    return AptValueFactory::CreateString(Challenge::gChallengeTemplate[challengeType].mTitle);
}

// 0x837C5220
/**
  \brief The active mission's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string (placeholder texts without a mission or a title).
*/
AptValue *MissionCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateString("#NO MISSION");
    }

    const char *pTitle = BE::MissionBackEndManager::GetActiveMission()->GetTitle();

    if (pTitle == NULL)
    {
        return AptValueFactory::CreateString("#Missing Title...");
    }

    return AptValueFactory::CreateString(pTitle);
}

// 0x837C52B0
/**
  \brief The active mission's description.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The description as a string ("#NO MISSION" without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetDescription(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateString("#NO MISSION");
    }

    const char *pTitle = BE::MissionBackEndManager::GetActiveMission()->GetDescription();
    return AptValueFactory::CreateString(pTitle);
}

// 0x837C5320
/**
  \brief The active mission's location name.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The location as a string (a debug placeholder without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetLocation(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateString("#BAD LOCATION!!11!");
    }

    const char *pLocation = BE::MissionBackEndManager::GetActiveMission()->GetLocation();
    return AptValueFactory::CreateString(pLocation);
}

// 0x837C5390
/**
  \brief The active mission's current score.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The score as an integer (0 without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetCurrentScore(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateInteger(0);
    }

    int MissionScore = BE::MissionBackEndManager::GetActiveMission()->GetCurrentScore();
    return AptValueFactory::CreateInteger(MissionScore);
}

// 0x837C53E8
/**
  \brief The active mission's running time.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time as a float (0 without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetCurrentTime(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateFloat(0.0f);
    }

    float time = BE::MissionBackEndManager::GetActiveMission()->GetTickCount();
    return AptValueFactory::CreateFloat(time);
}

// 0x837C5448
/**
  \brief Whether the active mission is turn based.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean (false without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetIsTurnBased(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateBoolean(false);
    }

    bool isTurnBased = BE::MissionBackEndManager::GetActiveMission()->GetIsTurnBased();
    return AptValueFactory::CreateBoolean(isTurnBased);
}

// 0x837C54B8
/**
  \brief The number of missions; not implemented in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MissionCmdTranslator::sMethod_GetNumberOfMissions(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C54E0
/**
  \brief The cash the active mission's event pays.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The amount as an integer.
*/
AptValue *MissionCmdTranslator::sMethod_GetEventCash(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(BE::MissionBackEndManager::GetActiveMission()->GetEventCash());
}

// 0x837C5510
/**
  \brief The cash the active mission's sponsor pays.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The amount as an integer.
*/
AptValue *MissionCmdTranslator::sMethod_GetSponsorCash(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(BE::MissionBackEndManager::GetActiveMission()->GetSponsorCash());
}

// 0x837C5540
/**
  \brief The title of one of the active mission's objectives.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the objective index.
  \return         The title as a string ("#" without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetObjectiveTitle(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateString("#");
    }

    int objectiveIndex = GetIntParam(0);
    const char *pTitle = BE::MissionBackEndManager::GetActiveMission()->GetObjective(objectiveIndex).GetObjectiveTitle();

    return AptValueFactory::CreateString(pTitle);
}

// 0x837C55B8
/**
  \brief The result text of one of the active mission's objectives.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the objective index.
  \return         The result as a string ("#" without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetObjectiveResult(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateString("#");
    }

    int objectiveIndex = GetIntParam(0);
    const char *pTitle = BE::MissionBackEndManager::GetActiveMission()->GetObjective(objectiveIndex).GetObjectiveResult();

    return AptValueFactory::CreateString(pTitle);
}

// 0x837C5630
/**
  \brief Whether one of the active mission's objectives is met.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the objective index.
  \return         The status as a boolean (false without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetObjectiveStatus(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateBoolean(false);
    }

    int objectiveIndex = GetIntParam(0);

    bool bResult = BE::MissionBackEndManager::GetActiveMission()->GetObjective(objectiveIndex).GetObjectiveStatus();
    return AptValueFactory::CreateBoolean(bResult);
}

// 0x837C56A8
/**
  \brief The result style of one of the active mission's objectives.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the objective index.
  \return         The style flag as a boolean (false without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetObjectiveType(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateBoolean(false);
    }

    int objectiveIndex = GetIntParam(0);

    bool bResult = BE::MissionBackEndManager::GetActiveMission()->GetObjective(objectiveIndex).GetObjectiveResultStyle();
    return AptValueFactory::CreateBoolean(bResult);
}

// 0x837C5720
/**
  \brief The number of objectives of the active mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer (0 without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetObjectiveCount(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateInteger(0);
    }

    int objectiveCount = BE::MissionBackEndManager::GetActiveMission()->GetObjectiveCount();
    return AptValueFactory::CreateInteger(objectiveCount);
}

// 0x837C5778
/**
  \brief The number of options the end-of-mission screen offers.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer (0 without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetNumEndMissionOptions(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateInteger(0);
    }

    int numEndMissionOptions = BE::MissionBackEndManager::GetActiveMission()->GetNumEndMissionOptions();
    return AptValueFactory::CreateInteger(numEndMissionOptions);
}

// 0x837C57D0
/**
  \brief The text of one of the end-of-mission screen's options.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the option index.
  \return         The text as a string.
*/
AptValue *MissionCmdTranslator::sMethod_GetEndMissionOptionText(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    const char *pOption = BE::MissionBackEndManager::GetActiveMission()->GetEndMissionOptionText(index);
    return AptValueFactory::CreateString(pOption);
}

// 0x837C5828
/**
  \brief The number of options the mission sign-up screen offers.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer (2 when no mission type is set).
*/
AptValue *MissionCmdTranslator::sMethod_GetNumSignUpOptions(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_Unknown)
    {
        return AptValueFactory::CreateInteger(2);
    }

    int numSignupOptions = BE::MissionBackEndManager::GetActiveMission()->GetNumSignUpOptions();
    return AptValueFactory::CreateInteger(numSignupOptions);
}

// 0x837C5878
/**
  \brief The text of one of the mission sign-up screen's options.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the option index.
  \return         The text as a string ("#NONE" when no mission type is set).
*/
AptValue *MissionCmdTranslator::sMethod_GetSignUpOption(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_Unknown)
    {
        return AptValueFactory::CreateString("#NONE");
    }

    int index = GetIntParam(0);
    const char *pOption = BE::MissionBackEndManager::GetActiveMission()->GetSignUpOptionText(index);
    return AptValueFactory::CreateString(pOption);
}

// 0x837C58E8
/**
  \brief The challenge type of the mission the player is signing up for.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Challenge::eChallengeTypes value as an integer (0 without a sign-up mission).
*/
#line 325
AptValue *MissionCmdTranslator::sMethod_GetSignupMissionType(AptValue *pThis, int nParams)
{
    unsigned __int64 key = BE::MissionBackEndManager::GetSignupMissionKey();

    if (key == 0)
    {
        return AptValueFactory::CreateInteger(0);
    }

    ChallengeRuntime::cActivity *pActivity = SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
    XCORE_ASSERT(pActivity);
    return AptValueFactory::CreateInteger(pActivity->ChallengeType());
}

// 0x837C59A0
/**
  \brief The path (hero or anti-hero) of the mission the player is signing up for.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         "hero", "antihero" or "none".
*/
AptValue *MissionCmdTranslator::sMethod_GetSignupMissionPath(AptValue *pThis, int nParams)
{
    unsigned __int64 key = BE::MissionBackEndManager::GetSignupMissionKey();

    if (key == 0)
    {
        return AptValueFactory::CreateString("none");
    }

    BE::MissionPathType chalpath = BE::MissionBackEndManager::GetMissionPathType(key);

    if (chalpath == BE::eMissionType_Hero)
    {
        return AptValueFactory::CreateString("hero");
    }
    else if (chalpath == BE::eMissionType_AntiHero)
    {
        return AptValueFactory::CreateString("antihero");
    }

    return AptValueFactory::CreateString("none");
}

// 0x837C5A40
/**
  \brief The race HUD's row for one player: position, name, value, finished, player index, VOIP status and
         disconnected flag.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the position (1-based) or player number, param 1 whether param 0 is a
                  position in the ranking (true) or a player number (false).
  \return         An array of 7 values (blanks for that position without an active mission).
*/
#line 365
AptValue *MissionCmdTranslator::sMethod_GetPlayersData(AptValue *pThis, int nParams)
{
    int pos = GetIntParam(0);
    bool sortByPosition = GetBoolParam(1);

    if (BE::MissionBackEndManager::IsMissionInactive() || (!sortByPosition && pos <= 0))
    {
        AptValue *retval = NULL;
        const int detailsItems = 7;
        AptValue *detailsArray[detailsItems];
        detailsArray[0] = AptValueFactory::CreateInteger(pos + 1);
        detailsArray[1] = AptValueFactory::CreateString("");
        detailsArray[2] = AptValueFactory::CreateString("");
        detailsArray[3] = AptValueFactory::CreateBoolean(false);
        detailsArray[4] = AptValueFactory::CreateInteger(0);
        detailsArray[5] = AptValueFactory::CreateInteger(0);
        detailsArray[6] = AptValueFactory::CreateBoolean(false);
        retval = AptValueFactory::CreateArray(detailsItems, detailsArray);
        return retval;
    }

    BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();

    AptValue *retval = NULL;
    const int detailsItems = 7;
    AptValue *detailsArray[detailsItems];

    BE::PlayersBackEnd *playerBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);

    // A position is looked up in the ranking; a player number is 1-based.
    int index;
    if (sortByPosition)
    {
        index = playerBackEnd->GetPlayerIndexByRank(pos);
    }
    else
    {
        index = pos - 1;
    }

    XCORE_ASSERT(index >= 0 && index < Net::MAX_GAME_PLAYERS);

    detailsArray[0] = AptValueFactory::CreateInteger(pos);
    detailsArray[1] = AptValueFactory::CreateString(playerBackEnd->GetPlayerName(index));

    const char *buf = missionBE->GetRaceHUDPlayerValue(index);
    if (buf != NULL)
        detailsArray[2] = AptValueFactory::CreateString(buf);
    else
        detailsArray[2] = AptValueFactory::CreateString("");

    detailsArray[3] = AptValueFactory::CreateBoolean(playerBackEnd->GetPlayerIsFinished(index));
    detailsArray[4] = AptValueFactory::CreateInteger(index);

    // Only network players (with a peer) have a voice chat status.
    int voipStatus = BE::eONLINE_VOIP_DISABLED;
    __int64 peerID = playerBackEnd->GetPlayerPeerID(index);
    if (peerID != -1)
    {
        BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
        voipStatus = onlineBackEnd->GetVOIPStatus(peerID);
    }
    detailsArray[5] = AptValueFactory::CreateInteger(voipStatus);

    detailsArray[6] = AptValueFactory::CreateBoolean(playerBackEnd->GetPlayerIsDisconnected(index));

    retval = AptValueFactory::CreateArray(detailsItems, detailsArray);

    return retval;
}

// 0x837C5CB0
/**
  \brief The number of players in the mission, without the disconnected ones of an online freeskate.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 437
AptValue *MissionCmdTranslator::sMethod_GetNumberOfPlayers(AptValue *pThis, int nParams)
{
    int count = 0;

    BE::PlayersBackEnd *playerBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);
    count = playerBackEnd->GetNumPlayers();

    // Players who left an online freeskate keep their slots; leave them out of the count.
    int numDiscs = 0;
    if (BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_OnlineFreeSkate)
    {
        for (int i = 0; i < kNumPlayerSlots; ++i)
        {
            if (playerBackEnd->GetPlayerType(i) != BE::PT_None && playerBackEnd->GetPlayerIsDisconnected(i))
            {
                ++numDiscs;
            }
        }
    }

    count -= numDiscs;
    XCORE_ASSERT(count >= 0);

    return AptValueFactory::CreateInteger(count);
}

// 0x837C5DA8
/**
  \brief The index of the local player: the active player of a party play mission, else the online local player.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer (-1 without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetLocalPlayerIndex(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateInteger(-1);
    }

    BE::GameBackEnd *gameBE = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    int index = 0;
    if (gameBE->GetGameMode() == BE::CommonBackEnd::GM_PartyPlay)
    {
        BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();
        index = missionBE->GetActivePlayerIndex();
    }
    else
    {
        index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
    }

    return AptValueFactory::CreateInteger(index);
}

// 0x837C5E38
/**
  \brief The ranking position of the local player (see GetLocalPlayerIndex).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position as an integer (0 without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetCurrentPlayerPosition(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateInteger(0);
    }

    BE::GameBackEnd *gameBE = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    int index = 0;
    if (gameBE->GetGameMode() == BE::CommonBackEnd::GM_PartyPlay)
    {
        BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();
        index = missionBE->GetActivePlayerIndex();
    }
    else
    {
        index = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
    }

    BE::PlayersBackEnd *playerBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);
    int pos = playerBackEnd->GetPlayerRank(index);

    return AptValueFactory::CreateInteger(pos);
}

// 0x837C5EE0
/**
  \brief The index of the player whose turn it is in the active mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer (0 without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetActivePlayerIndex(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateInteger(0);
    }

    return AptValueFactory::CreateInteger(BE::MissionBackEndManager::GetActiveMission()->GetActivePlayerIndex());
}

// 0x837C5F30
/**
  \brief The player numbers of the connected human players of an online freeskate.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of 6 player numbers (1-based), padded with -1.
*/
AptValue *MissionCmdTranslator::sMethod_GetOnlineFreeskatePositions(AptValue *pThis, int nParams)
{
    AptValue *retval = NULL;
    const int detailsItems = 6;
    AptValue *detailsArray[detailsItems];

    int j = 0;

    BE::PlayersBackEnd *playerBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);
    for (int i = 0; i < detailsItems; ++i)
    {
        if (playerBackEnd->GetPlayerType(i) == BE::PT_Human && !playerBackEnd->GetPlayerIsDisconnected(i))
        {
            detailsArray[j++] = AptValueFactory::CreateInteger(i + 1);
        }
    }

    for (int i = j; i < detailsItems; ++i)
    {
        detailsArray[j++] = AptValueFactory::CreateInteger(-1);
    }

    retval = AptValueFactory::CreateArray(detailsItems, detailsArray);
    return retval;
}

// 0x837C6058
/**
  \brief Whether the game is a network game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *MissionCmdTranslator::sMethod_GetIsOnlineMission(AptValue *pThis, int nParams)
{
    bool bIsOnline = false;

    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    bIsOnline = gameBackEnd->GetIsNetworkGame();

    return AptValueFactory::CreateBoolean(bIsOnline);
}

// 0x837C60A8
/**
  \brief Whether the local player only watches the online game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *MissionCmdTranslator::sMethod_GetIsLocalPlayerObserver(AptValue *pThis, int nParams)
{
    bool bIsObserver = Net::IsLocalPlayerObserver();
    return AptValueFactory::CreateBoolean(bIsObserver);
}

// 0x837C60E0
/**
  \brief Whether the game is a party play game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *MissionCmdTranslator::sMethod_GetIsPartyPlayMission(AptValue *pThis, int nParams)
{
    BE::GameBackEnd *gameBE = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    return AptValueFactory::CreateBoolean(gameBE->GetGameMode() == BE::CommonBackEnd::GM_PartyPlay);
}

// 0x837C6128
/**
  \brief Whether the active mission is a ranked online mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *MissionCmdTranslator::sMethod_GetIsRankedMission(AptValue *pThis, int nParams)
{
    bool ranked = BE::MissionBackEndManager::IsOnlineMission() && Net::GetAttributeValueBool(Net::Attribute_IsRanked);
    return AptValueFactory::CreateBoolean(ranked);
}

// 0x837C6198
/**
  \brief The race HUD's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string (empty without an active mission).
*/
#line 577
AptValue *MissionCmdTranslator::sMethod_GetRaceHUDTitle(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
        return AptValueFactory::CreateString("");

    BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();
    XCORE_ASSERT(missionBE);

    return AptValueFactory::CreateString(missionBE->GetRaceHUDTitle());
}

// 0x837C6228
/**
  \brief The race HUD's style.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The style as an integer (0 without an active mission).
*/
#line 589
AptValue *MissionCmdTranslator::sMethod_GetRaceHUDStyle(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
        return AptValueFactory::CreateInteger(0);

    BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();
    XCORE_ASSERT(missionBE);

    return AptValueFactory::CreateInteger(missionBE->GetRaceHUDStyle());
}

// 0x837C62B8
/**
  \brief The race HUD's value for the current player.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The value as a string (empty without an active mission or a value).
*/
#line 601
AptValue *MissionCmdTranslator::sMethod_GetRaceHUDCurrentPlayerValue(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
        return AptValueFactory::CreateString("");

    BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();
    XCORE_ASSERT(missionBE);

    const char *buf = missionBE->GetRaceHUDCurrentPlayerValue();

    if (buf != NULL)
        return AptValueFactory::CreateString(buf);
    else
        return AptValueFactory::CreateString("");
}

// 0x837C6370
/**
  \brief The race HUD's lap field.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The field as a string (empty without an active mission or a field).
*/
#line 618
AptValue *MissionCmdTranslator::sMethod_GetRaceHUDLapField(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
        return AptValueFactory::CreateString("");

    BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();
    XCORE_ASSERT(missionBE);

    const char *buf = missionBE->GetRaceHUDLapField();

    if (buf != NULL)
        return AptValueFactory::CreateString(buf);
    else
        return AptValueFactory::CreateString("");
}

// 0x837C6428
/**
  \brief The timer HUD's text and its whole seconds. Death and spot races count down the challenge's expiring
         time (an online race whose time has expired shows the challenge time instead); other missions count
         their running time.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of the formatted time and the seconds rounded up (-1 when there is no countdown).
*/
AptValue *MissionCmdTranslator::sMethod_GetTimerHUDText(AptValue *pThis, int nParams)
{
    AptValue *values[2];
    char buf[16];
    int hours;
    int minutes;
    int seconds;

    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        values[0] = AptValueFactory::CreateString("#");
        values[1] = AptValueFactory::CreateInteger(-1);
        return AptValueFactory::CreateArray(2, values);
    }

    int milliseconds = 0;
    BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();
    float time = 0.0f;
    Challenge::eChallengeTypes challengeType = BE::MissionBackEndManager::GetActiveMissionType();

    if (challengeType == Challenge::eChallengeTypes_DeathRace || challengeType == Challenge::eChallengeTypes_SpotRace)
    {
        Challenge::cChallengeStatus &cs = SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus();

        if (BE::MissionBackEndManager::IsOnlineMission() && cs.GetExpiringTime() < 0.0f)
        {
            time = cs.GetChallengeTime();
            missionBE->GetTimeFromFloat(time, hours, minutes, seconds, milliseconds, false);
            EA::Localizer::LocalizerManager::FormatTime(buf, minutes, seconds, milliseconds, true, EA::Localizer::eTIMER_FORMAT_FLAG_NONE);

            values[0] = AptValueFactory::CreateString(buf);
            values[1] = AptValueFactory::CreateInteger(-1);
            return AptValueFactory::CreateArray(2, values);
        }
        else
        {
            time = cs.GetExpiringTime();
            missionBE->GetTimeFromFloat(time, hours, minutes, seconds, milliseconds, true);
        }
    }
    else
    {
        time = missionBE->GetTickCount();
        missionBE->GetTimeFromFloat(time, hours, minutes, seconds, milliseconds, true);
    }

    EA::Localizer::LocalizerManager::FormatTime(buf, minutes, seconds, milliseconds, true,
        EA::Localizer::eTIMER_FORMAT_FLAG_SHOW_UNUSED_DIGITS | EA::Localizer::eTIMER_FORMAT_FLAG_DONT_SHOW_MS);

    if (minutes == 0)
    {
        // Under a minute: show the seconds through a localized label, from the formatted time without its
        // first character.
        char buf2[16];
        if (seconds < 10)
        {
            EA::Localizer::LocalizerManager::FormatString(buf2, kLabel_TimerSecondsUnderTen, buf + 1);
        }
        else
        {
            EA::Localizer::LocalizerManager::FormatString(buf2, kLabel_TimerSeconds, buf + 1);
        }
        values[0] = AptValueFactory::CreateString(buf2);
    }
    else
    {
        values[0] = AptValueFactory::CreateString(buf);
    }

    values[1] = AptValueFactory::CreateInteger((int)rw::math::vpu::Ceil(time));
    return AptValueFactory::CreateArray(2, values);
}

// 0x837C66A0
/**
  \brief The distance HUD of a follow-me mission: the distance text, the whole distance and the fraction of the
         maximum distance.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of the formatted distance, the distance as an integer and the fraction as a float.
*/
AptValue *MissionCmdTranslator::sMethod_GetDistanceHUDText(AptValue *pThis, int nParams)
{
    AptValue *values[3];
    char buf[16];

    float distance = BE::MissionBackEndManager::GetFollowMeMission()->GetDistance();
    int maxDistance = BE::MissionBackEndManager::GetFollowMeMission()->GetMaxDistance();

    // A maximum of 0 passes the check and divides by zero (binary behaviour, kept).
    float percentage = 0.0f;
    if (maxDistance >= 0)
    {
        percentage = distance / maxDistance;
    }

    LanguageManager::FormatDistance(buf, distance);

    values[0] = AptValueFactory::CreateString(buf);
    values[1] = AptValueFactory::CreateInteger((int)distance);
    values[2] = AptValueFactory::CreateFloat(percentage);

    return AptValueFactory::CreateArray(3, values);
}

// 0x837C6768
/**
  \brief The spot race's current objective.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The objective title as a string (empty without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetSpotRaceObjective(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateString("");
    }

    BE::SpotRaceMissionBackEnd *spotRaceBE = BE::MissionBackEndManager::GetSpotRaceMission();

    return AptValueFactory::CreateString(spotRaceBE->GetObjectiveTitle());
}

// 0x837C67C0
/**
  \brief The spot race's previous objective.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The objective title as a string (empty without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetOldSpotRaceObjective(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateString("");
    }

    BE::SpotRaceMissionBackEnd *spotRaceBE = BE::MissionBackEndManager::GetSpotRaceMission();

    return AptValueFactory::CreateString(spotRaceBE->GetOldObjectiveTitle());
}

// 0x837C6818
/**
  \brief Makes the active mission refresh its race HUD data from the database.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MissionCmdTranslator::sMethod_UpdateRaceHUDMissionData(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateUndefined();
    }

    BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();
    missionBE->GrabUpdatingDataFromDatabase();

    return AptValueFactory::CreateUndefined();
}

// 0x837C6878
/**
  \brief Whether the active mission was won.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *MissionCmdTranslator::sMethod_GetWinState(AptValue *pThis, int nParams)
{
    bool bWin = BE::MissionBackEndManager::GetActiveMission()->GetWinState();
    return AptValueFactory::CreateBoolean(bWin);
}

// 0x837C68B0
/**
  \brief The active mission's icon.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The icon name as a string (the first challenge template's icon without an active mission).
*/
AptValue *MissionCmdTranslator::sMethod_GetIconString(AptValue *pThis, int nParams)
{
    if (BE::MissionBackEndManager::IsMissionInactive())
    {
        return AptValueFactory::CreateString(Challenge::gChallengeTemplate[0].mNoPathIcon);
    }

    BE::BaseMissionBackEnd *missionBE = BE::MissionBackEndManager::GetActiveMission();

    return AptValueFactory::CreateString(missionBE->GetIconString());
}

// 0x837C6920
/**
  \brief The icon of a challenge type for a mission path.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the Challenge::eChallengeTypes value, param 1 the path ("hero",
                  "antihero" or anything else for no path).
  \return         The icon name as a string.
*/
AptValue *MissionCmdTranslator::sMethod_GetChallengeIconString(AptValue *pThis, int nParams)
{
    Challenge::eChallengeTypes challengeType = static_cast<Challenge::eChallengeTypes>(GetIntParam(0));
    eastl::basic_string<char, eastl::allocator> challengepath(GetStringParam(1));

    const char *pPath = challengepath.c_str();

    if (pPath != NULL)
    {
        if (rw::core::stdc::StringCompare(pPath, "hero") == 0)
        {
            return AptValueFactory::CreateString(Challenge::gChallengeTemplate[challengeType].mHeroIcon);
        }
        else if (rw::core::stdc::StringCompare(pPath, "antihero") == 0)
        {
            return AptValueFactory::CreateString(Challenge::gChallengeTemplate[challengeType].mAntiHeroIcon);
        }
    }

    return AptValueFactory::CreateString(Challenge::gChallengeTemplate[challengeType].mNoPathIcon);
}

// 0x837C6A40
/**
  \brief The name of the player whose skater the local view follows.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string (empty when the skater is not a game player).
*/
AptValue *MissionCmdTranslator::sMethod_GetViewingPlayerName(AptValue *pThis, int nParams)
{
    int index = SimulationSingleton::Get().GetSkaterManager().GetLocalSimIndex();

    BE::PlayersBackEnd *playerBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);

    if (index < 0 || index >= Net::MAX_GAME_PLAYERS)
    {
        return AptValueFactory::CreateString("");
    }
    else
    {
        return AptValueFactory::CreateString(playerBackEnd->GetPlayerName(index));
    }
}

// 0x837C6AC0
/**
  \brief The title of the active mission's teleport overlay.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title (HAL string id) as a string.
*/
AptValue *MissionCmdTranslator::sMethod_GetTeleportOverlayTitle(AptValue *pThis, int nParams)
{
    Attrib::Gen::challenges activity(BE::MissionBackEndManager::GetActiveMissionKey(), 0);

    return AptValueFactory::CreateString(activity.TeleportOverlayHALID());
}

// 0x837C6B18
/**
  \brief The icon of the active mission's teleport overlay, by teleporter type.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The icon name as a string.
*/
AptValue *MissionCmdTranslator::sMethod_GetTeleportOverlayIconString(AptValue *pThis, int nParams)
{
    Attrib::Gen::challenges activity(BE::MissionBackEndManager::GetActiveMissionKey(), 0);
    eSk8HUDTeleporterType teleportType = activity.TeleportType();

    switch (teleportType)
    {
        case eSk8HUDTeleporterType_PlanBEntry:
        case eSk8HUDTeleporterType_PlanBExit:
            return AptValueFactory::CreateString("misc_planb");

        case eSk8HUDTeleporterType_XGamesEntry:
        case eSk8HUDTeleporterType_XGamesExit:
            return AptValueFactory::CreateString("chal_xgames");

        case eSk8HUDTeleporterType_ElevatorUp:
        case eSk8HUDTeleporterType_ElevatorDown:
            return AptValueFactory::CreateString("elevator");

        case eSk8HUDTeleporterType_DannyWayTaxi:
            return AptValueFactory::CreateString("Danny_Way");

        default:
            return AptValueFactory::CreateString("chal_xgames");
    }
}

// 0x837C6C58
/**
  \brief Whether no mission is active.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *MissionCmdTranslator::sMethod_GetIsMissionInactive(AptValue *pThis, int nParams)
{
    bool isInactive = BE::MissionBackEndManager::IsMissionInactive();

    return AptValueFactory::CreateBoolean(isInactive);
}

} // namespace FE
} // namespace Sk8
