// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net utilities: friends and associations, the game browser filters, challenge type
/// conversions, URL remapping, Own The Spot stats, the current district and the online pause.

#include "NetUtil.h"

#include "net.h"
#include "nethttpfile.h"
#include "netranking.h"
#include "netversion.h"
#include "assets/gameassetmanager.h"
#include "be/be_game.h"
#include "be/be_online.h"
#include "challenge/locationmanager.h"
#include "debug/manager.h"
#include "fesl/associationmanager/associationlist.h"
#include "fesl/associationmanager/associationmanager.h"
#include "fesl/attributemap.h"
#include "fesl/communicator/commlist.h"
#include "fesl/communicator/communicator.h"
#include "fesl/communicator/commuser.h"
#include "fesl/owner.h"
#include "entity/actor.h"
#include "generated/attribsys/classes/challenges.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "scaffold/attrib/attribsysutils.h"
#include "sim/sim.h"
#include "util/WorldPainter/layerman.h"

#include <string.h>

namespace Sk8 {
namespace Net {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > PauseManSingleton;
typedef SingletonHolder<Network, DynamicMemorySingletonTypeTraits<Network> > TheNetwork;

/// Network::SendMessage destination of the game requests: the game host.
enum { kSendToGameHost = -2 };

NetworkImpl *gNetworkImpl;

// (Each function body starts on its line of the original file (#line), so the asserts and prints
// report the binary's lines.)

/**
  \brief The number of associates in the first association list.
  \return      The count, 0 while not connected or without a list.
*/
// 0x82CC0E40
int GetNumberOfAssociatedPlayers()
#line 38
{
    Fesl::AssociationManager *associationManager = GetAssociationManager();
    if (associationManager != NULL && associationManager->GetAssociationListCount() != 0)
    {
        Fesl::AssociationList *list = associationManager->GetAssociationListByIndex(0);
        if (list != NULL)
            return list->GetCount();
    }
    return 0;
}

/**
  \brief The user id of one associate of the first association list.
  \param i  Index in the list.
  \return   The id, -1 while not connected or without a list.
*/
// 0x82CC0F30
__int64 GetAssociatedPlayerByIndex(int i)
#line 48
{
    Fesl::AssociationManager *associationManager = GetAssociationManager();
    if (associationManager != NULL && associationManager->GetAssociationListCount() != 0)
    {
        Fesl::AssociationList *list = associationManager->GetAssociationListByIndex(0);
        if (list != NULL)
            return list->GetByIndex(i)->GetId();
    }
    return -1;
}

/**
  \brief Fills the friend data of a Plasma user found by id.
  \param data    The data to fill.
  \param userId  The user's id.
*/
// 0x82CCE180
void PopulateNetFriendData(NetUserData &data, __int64 userId)
#line 57
{
    if (GetUserManager() != NULL)
        PopulateNetFriendData(data, GetUserManager()->GetById(userId));
}

/**
  \brief Whether an online game is loaded: the game module is in game (or cleared), the stream
         focus is loaded and the skater is.
*/
// 0x82CD7660
bool IsGameLoaded()
#line 68
{
    AppModule *activeModule = SK8App->GetActiveModule();
    const BE::GameBackEnd *gameBackEnd = static_cast<const BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    if (activeModule != NULL && activeModule->GetType() == GameModule::MODULE_TYPE
        && static_cast<GameModule *>(activeModule)->IsGameLoaded()
        && GameAssetManagerSingleton::Get().IsStreamFocusLoaded()
        && gameBackEnd->IsCharacterLoaded())
    {
        return true;
    }
    return false;
}

/**
  \brief Whether a game browser game runs this game version; games without a version attribute
         pass.
*/
// 0x82CCE238
bool IsGameSameVersion(Fesl::GameBrowserGame *game)
#line 85
{
    bool isSameVersion = true;
    const char *versionAttribute = game->GetAttribute(GetAttributeName(Attribute_GameVersion));
    if (versionAttribute != NULL && versionAttribute[0] != '\0')
        isSameVersion = IsGameSameVersion(versionAttribute);
    return isSameVersion;
}

/**
  \brief Whether a game version attribute names this game version.
  \param versionAttribute  The attribute; the part before a '#' (at most 63 characters) must
                           occur in the version string.
*/
// 0x82CC1028
bool IsGameSameVersion(const char *versionAttribute)
#line 102
{
    const char *gameVersion = GetGameVersionString();

    char tmp[64];
    rw::core::stdc::StringnCopy(tmp, versionAttribute, sizeof(tmp));
    tmp[sizeof(tmp) - 1] = '\0';

    char *separator = strchr(tmp, '#');
    if (separator != NULL)
        *separator = '\0';

#line 116
    XCORE_PRINT("Plasma", "Checking version %s against %s\n", tmp, gameVersion);
    return strstr(gameVersion, tmp) != NULL;
}

} // namespace Net
} // namespace Sk8

// A net_lib file static (PDB S_LDATA STRING_FALSE, .data 0x8446DA24), used only by IsGameAcceptObervers.
static const char *STRING_FALSE = "false";

namespace Sk8 {
namespace Net {

/**
  \brief Whether the play-now browser may join a game as an observer: same protocol and game
         version, open for joining, with participants, a free observer slot, and not private.
*/
// 0x82CCE2B0
bool IsGameAcceptObervers(Fesl::GameBrowserGame *game)
#line 127
{
    if (rw::core::stdc::StringCompare(game->GetGameProtocolVersion(), GetProtocolVersion()) == 0)
    {
        if (game->GetJoinMode() == Fesl::THEATER_JOIN_OPEN
            && game->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_PARTICIPANT) != 0
            && game->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_OBSERVER) < game->GetPlayerTypeCapacity(Fesl::GAME_PLAYER_TYPE_OBSERVER))
        {
            if (!IsGameSameVersion(game))
            {
#line 136
                XCORE_PRINT("Plasma", "Filered game %s because of version\n", game->GetName());
                return false;
            }

            char buffer[64];
            game->GetAttributes()->GetString(GetAttributeName(Attribute_IsPrivate), buffer, sizeof(buffer));
            if (rw::core::stdc::StringCompare(buffer, STRING_FALSE) == 0)
            {
#line 144
                XCORE_PRINT("Plasma", "game found!!! \n");
                return true;
            }

#line 149
            XCORE_PRINT("Plasma", "Filered game because it's a private game\n");
            return false;
        }
    }
    else
    {
#line 155
        XCORE_PRINT("Plasma", "Filered game %s because of ProtocolVersion, against %s\n", game->GetGameProtocolVersion(), GetProtocolVersion());
    }
    return false;
}

/**
  \brief The observable game with the highest skill (race + trick skill attributes).
  \return The game's index in the list, -1 when none accepts observers.
*/
// 0x82CCE578
int FindTopRankedGame(const OutputEvent_GameList &gameList)
#line 164
{
    int bestIndex = -1;
    int bestSkill = -1;
    const int gameCount = gameList.mGameList.size();

    for (int gameIndex = 0; gameIndex < gameCount; ++gameIndex)
    {
        Fesl::GameBrowserGame *game = gameList.mGameList[gameIndex];
        if (IsGameAcceptObervers(game))
        {
            const int trickSkill = game->GetAttributes()->GetInt(GetAttributeName(Attribute_SkillTrick), 0);
            const int raceSkill = game->GetAttributes()->GetInt(GetAttributeName(Attribute_SkillRace), 0);
            if (trickSkill + raceSkill > bestSkill)
            {
                bestSkill = trickSkill + raceSkill;
                bestIndex = gameIndex;
            }
        }
    }

    return bestIndex;
}

/**
  \brief Fills the friend data of a game player: its user's data, and whether it participates or
         observes.
*/
// 0x82CCE6F0
void PopulateNetFriendData(NetUserData &data, Fesl::GameManagerPlayer *player)
#line 192
{
    PopulateNetFriendData(data, player->GetUser());
    if (player->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_OBSERVER)
        data.userInGameStatus = UIGS_Observer;
    else
        data.userInGameStatus = UIGS_Participant;
}

/**
  \brief Fills the friend data of a Plasma user: name, id, title and online state, joinability,
         online status and the platform (Xbox Live) data.
  \param data   The data to fill.
  \param aUser  The user; nothing is filled when NULL.
*/
// 0x82CC1108
void PopulateNetFriendData(NetUserData &data, Fesl::PlasmaUser *aUser)
#line 207
{
    if (aUser == NULL)
        return;

    rw::core::stdc::StringnCopy(data.name, aUser->GetUsername(), sizeof(data.name));
    data.userId = aUser->GetUserId();
    data.isPlayingSkate = aUser->IsPlayingSameTitle();
#line 215
    XCORE_PRINT("Plasma", "INFO: user GetPresenceStatus()=%d\n", aUser->GetPresenceStatus());
    if (aUser->GetPresenceStatus() != Fesl::MESSENGER_PRESENCE_UNKNOWN && aUser->GetPresenceStatus() != Fesl::MESSENGER_PRESENCE_OFFLINE)
        data.isOnline = true;
    else
        data.isOnline = false;
    data.isJoinable = aUser->IsJoinable();
    data.richPresence[0] = '\0';

    switch (aUser->GetPresenceStatus())
    {
        case Fesl::MESSENGER_PRESENCE_AWAY:
            data.userOnlineStatus = UOS_Away;
            break;
        case Fesl::MESSENGER_PRESENCE_DND:
            data.userOnlineStatus = UOS_Busy;
            break;
        default:
            data.userOnlineStatus = UOS_Unknown;
            break;
    }

    data.platformData.userId = data.userId;
    aUser->GetXuid(&data.platformData.xuid);
    data.platformData.isValid = true;
}

/**
  \brief The challenge type of the game for an online challenge type.
  \return The type, eChallengeTypes_Unknown for one without a game challenge.
*/
// 0x82CC12F8
Sk8::Challenge::eChallengeTypes GetSk8ChallengeType(ChallengeType type)
#line 258
{
    switch (type)
    {
        case Challenge_SKATE:            return Sk8::Challenge::eChallengeTypes_SKATE;
        case Challenge_BestTrick:        return Sk8::Challenge::eChallengeTypes_BestTrick;
        case Challenge_OwnTheSpot:       return Sk8::Challenge::eChallengeTypes_OwnTheSpot;
        case Challenge_Lap:              return Sk8::Challenge::eChallengeTypes_Lap;
        case Challenge_Gate:             return Sk8::Challenge::eChallengeTypes_Gate;
        case Challenge_Jam:              return Sk8::Challenge::eChallengeTypes_Jam;
        case Challenge_SpotRace:         return Sk8::Challenge::eChallengeTypes_SpotRace;
        case Challenge_DeathRace:        return Sk8::Challenge::eChallengeTypes_DeathRace;
        case Challenge_LastManStanding:  return Sk8::Challenge::eChallengeTypes_LastManStanding;
        case Challenge_OnlineFreeSkate:  return Sk8::Challenge::eChallengeTypes_OnlineFreeSkate;
        default:                         return Sk8::Challenge::eChallengeTypes_Unknown;
    }
}

/**
  \brief The online challenge type for a challenge type of the game.
  \return The type, Challenge_Count for one that is not played online.
*/
// 0x82CC13C0
ChallengeType GetNetChallengeType(Sk8::Challenge::eChallengeTypes type)
#line 273
{
    switch (type)
    {
        case Sk8::Challenge::eChallengeTypes_SKATE:            return Challenge_SKATE;
        case Sk8::Challenge::eChallengeTypes_BestTrick:        return Challenge_BestTrick;
        case Sk8::Challenge::eChallengeTypes_OwnTheSpot:       return Challenge_OwnTheSpot;
        case Sk8::Challenge::eChallengeTypes_Lap:              return Challenge_Lap;
        case Sk8::Challenge::eChallengeTypes_Gate:             return Challenge_Gate;
        case Sk8::Challenge::eChallengeTypes_Jam:              return Challenge_Jam;
        case Sk8::Challenge::eChallengeTypes_SpotRace:         return Challenge_SpotRace;
        case Sk8::Challenge::eChallengeTypes_DeathRace:        return Challenge_DeathRace;
        case Sk8::Challenge::eChallengeTypes_LastManStanding:  return Challenge_LastManStanding;
        case Sk8::Challenge::eChallengeTypes_OnlineFreeSkate:  return Challenge_OnlineFreeSkate;
        default:                                               return Challenge_Count;
    }
}

/**
  \brief The position of the streamer location of the game's challenge (its challenge key
         attribute).
  \return The position, zero when the challenge does not exist.
*/
// 0x82CD7790
rw::math::vpu::Vector3 GetStreamerPosition()
#line 288
{
    unsigned __int64 challengeKey = ~0ull;
    AttribSysUtils::StringToKey(GetAttributeValue(Attribute_ChallengeKey), challengeKey);

    rw::math::vpu::Vector3 position = rw::math::vpu::GetVector3_Zero();
    Attrib::Gen::challenges challenge(challengeKey, 0);
    if (challenge.IsValid())
    {
        cLocationManager &locationManager = SimulationSingleton::Get().GetLocationManager();
        position = locationManager.GetStreamerLocation(challenge.Location().LocationName).GetW();
    }
    else
    {
#line 302
        XCORE_ASSERT_MSG(false, "Failed to find streamer location for challenge (invalid challenge!)\n");
    }
    return position;
}

/// Shows an online error dialog (OnlineBackEnd::ShowErrorDialog).
// 0x82CC14C0
void ShowOnlineError(Sk8::BE::eOnlineErrorCode errCode)
#line 311
{
    static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->ShowErrorDialog(errCode);
}

/**
  \brief Rewrites an http URL to the host and port the config remaps its host to.
  \param urlSrc    The URL ("http://host/path").
  \param urlDest   Receives "http://newHost:newPort/path", or urlSrc when the host is not remapped.
  \param maxSize   Size of urlDest.
*/
// 0x82CE1050
void FixupUrl(const char *urlSrc, char *urlDest, unsigned int maxSize)
#line 319
{
    const char *kHttp = "http://";
    XCORE_ASSERT(strncmp( urlSrc, kHttp, strlen(kHttp) ) == 0);

    // The host runs from after "http://" to the first '/' of the path.
    const char *hostStart = urlSrc + strlen(kHttp);
    const char *path = strchr(hostStart, '/');

    char host[256];
    rw::core::stdc::StringnCopy(host, hostStart, sizeof(host));
    host[path - hostStart] = '\0';

    int newPort = 80;
    char newHost[256];
    if (gNetworkImpl->GetConfig().RemapServer(host, newHost, sizeof(host), newPort))
        rw::core::stdc::Snprintf(urlDest, maxSize, "http://%s:%d%s", newHost, newPort, path != NULL ? path : "");
    else
        rw::core::stdc::StringnCopy(urlDest, urlSrc, maxSize);

#line 342
    XCORE_PRINT("Plasma", "FixupUrl: %s to %s \n", urlSrc, urlDest);
}

/// The upload slots of a content type (from the config; 1 for the other types).
// 0x82CCE790
int GetMaxSlotCount(ContentType type)
#line 348
{
    const ContentSettings &contentSettings = gNetworkImpl->GetConfig().GetContentSettings();
    switch (type)
    {
        case CT_ScreenShot:
            return contentSettings.mScreenSlots;
        case CT_Replay:
            return contentSettings.mReplaySlots;
        case CT_Video:
            return contentSettings.mVideoSlots;
        default:
            return 1;
    }
}

/**
  \brief The district the local skater is in (the WorldPainter districts layer at its position).
  \return The district, PD_NotAvailable while the world is not loaded.
*/
// 0x82CD78E0
PresenceDistrict GetCurrentDistrict()
#line 367
{
    // WorldPainter district keys (Attrib::StringToKey of the palette names).
    const unsigned __int64 kDistrictFinancial = 0xAED1D446015163DAull;     // "district_financial"
    const unsigned __int64 kDistrictUrbanRes = 0x4909317811E08CC5ull;      // "district_urbanres"
    const unsigned __int64 kDistrictOldTown = 0x2F0EF20009AD80ADull;       // "district_oldtown"
    const unsigned __int64 kDistrictSuburbs = 0x74A358CA39273F27ull;       // "district_suburbs"
    const unsigned __int64 kDistrictXGames = 0xFD6A3E6BFCFEFA6Aull;        // "district_xgames"
    const unsigned __int64 kDistrictPlanB = 0x4923413B578BD562ull;         // "district_planb"

    if (!SimulationSingleton::IsValid() || !SimulationSingleton::Get().IsInitialized())
        return PD_NotAvailable;
    if (!GameAssetManagerSingleton::Get().IsStreamFocusLoaded())
        return PD_NotAvailable;

    WorldPainter::LayerMan &worldPainter = SimulationSingleton::Get().GetWorldPainter();
    rw::math::vpu::Vector3 focus = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    const Actor *localSkater = SimulationSingleton::Get().GetSkaterManager().GetLocal();
    if (localSkater != NULL)
        focus = localSkater->GetPosition();

    switch (worldPainter.GetAttribData(WorldPainter::eDistricts, rw::math::vpu::Vector2(focus.GetX(), focus.GetZ()), NULL))
    {
        case kDistrictUrbanRes:
            return PD_Urban;
        case kDistrictOldTown:
            return PD_OldTown;
        case kDistrictSuburbs:
            return PD_Suburbs;
        case kDistrictXGames:
            return PD_XGames;
        case kDistrictPlanB:
            return PD_PlanB;
        case kDistrictFinancial:
            return PD_Financial;
        default:
            return PD_Financial;
    }
}

/**
  \brief Whether a user is on the local user's friend list.
  \param userId  The user's id.
*/
// 0x82CC14E0
bool IsUserAFriend(__int64 userId)
#line 401
{
    bool isFriend = false;
    Fesl::Communicator *communicator = GetCommunicator();
    if (communicator != NULL)
    {
        Fesl::CommFriendList *friendList = communicator->GetFriendList();
        int friendCount = 0;
        if (friendList != NULL)
            friendCount = friendList->GetCount();
        for (int friendIndex = 0; friendIndex < friendCount; ++friendIndex)
        {
            Fesl::CommFriend *commFriend = friendList->GetByIndex(friendIndex);
            if (commFriend != NULL && commFriend->GetUserId() == userId)
            {
                isFriend = true;
                break;
            }
        }
    }
    return isFriend;
}

/**
  \brief The ranking stat key of an Own The Spot spot: "OTS_" and the spot key in hex.
  \param key     The spot's key.
  \param keyOut  Receives the stat key.
*/
// 0x82CC1608
void GetOwnTheSpotStatKey(const unsigned __int64 &key, char (&keyOut)[64])
#line 429
{
    _snprintf(keyOut, sizeof(keyOut), "OTS_%08X%08X", (unsigned int)(key >> 32), (unsigned int)key);
}

/**
  \brief Posts a score of an Own The Spot spot to its ranking stat (kept when higher).
  \param key    The spot's key.
  \param score  The score.
*/
// 0x82CFC4C0
void UpdateOwnTheSpotBestScore(const unsigned __int64 &key, float score)
#line 440
{
    if (IsConnected())
    {
        char statKey[64];
        GetOwnTheSpotStatKey(key, statKey);

        Ptr<Transaction_SetStat> transaction(new ("SetStat") Transaction_SetStat(statKey, score, Fesl::STAT_UPDATE_HIGH_VALUE));
        TheNetwork::Get().StartTransaction(transaction, NULL);
    }
}

/// Whether the main front end state is active.
// 0x82CC1640
bool IsInMainMenu()
#line 454
{
    return SK8App->GetFlowMan().IsActive(Flow::STATE_MainFE);
}

/// Whether the game is an online race.
// 0x82CC1680
bool IsInOnlineRace()
#line 462
{
    const BE::CommonBackEnd::GameInfo &gameInfo = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo();
    return gameInfo.isNetworkGame && gameInfo.isOnlineRace;
}

/**
  \brief Pushes a rich presence handle onto the presence stack.
  \param debugName  Name of the handle.
*/
// 0x82CFB390
Ptr<IPresenceHandle> PushPresence(const char *debugName)
#line 470
{
    return gNetworkImpl->PushPresence(debugName);
}

/**
  \brief Pauses an online game: stops ignoring the sim, challenge and data system restore pauses
         and asks the game host to pause.
*/
// 0x82D035D8
void PauseGame()
#line 477
{
    if (IsInOnlineGame())
    {
#line 480
        XCORE_PRINT("Plasma", "Net::PauseGame()\n");
        PauseManSingleton::Instance().ClearIgnore(kPAUSE_FLAG_SIM);
        PauseManSingleton::Instance().ClearIgnore(kPAUSE_FLAG_CHALLENGE);
        PauseManSingleton::Instance().ClearIgnore(kPAUSE_FLAG_DATASYSRESTORE);

        AutoPtr<Message_GameRequest> ptr;
        ptr->mRequest = Request_Pause;
        ptr->mValue = 1;
        TheNetwork::Get().SendMessage(ptr, kSendToGameHost, false);
    }
}

/**
  \brief Resumes an online game: ignores the sim, challenge and data system restore pauses again
         and asks the game host to resume.
*/
// 0x82D03858
void ResumeGame()
#line 496
{
    if (IsInOnlineGame())
    {
#line 499
        XCORE_PRINT("Plasma", "Net::ResumeGame()\n");
        PauseManSingleton::Instance().SetIgnore(kPAUSE_FLAG_SIM);
        PauseManSingleton::Instance().SetIgnore(kPAUSE_FLAG_CHALLENGE);
        PauseManSingleton::Instance().SetIgnore(kPAUSE_FLAG_DATASYSRESTORE);

        AutoPtr<Message_GameRequest> ptr;
        ptr->mRequest = Request_Pause;
        ptr->mValue = 0;
        TheNetwork::Get().SendMessage(ptr, kSendToGameHost, false);
    }
}

/// Marks the boot flow (sign-in, connection) as completed.
// 0x82CC16C0
void SetBootFlowCompleted(bool isCompleted)
#line 516
{
    gNetworkImpl->SetBootFlowCompleted(isCompleted);
}

/**
  \brief Asks a player of the game to leave it; only the host can.
  \param peerId  The player's user id.
  \return        Whether the request was sent (local player hosts and the player is in the game).
*/
// 0x82D03AD8
bool KickPlayer(__int64 peerId)
#line 523
{
    if (IsLocalPlayerHost() && GetPlayer(peerId) != NULL)
    {
        AutoPtr<Message_GameRequest> ptr;
        ptr->mRequest = Request_KickPlayer;
        ptr->mValue = 4;    // the binary's value (what the host reads from it is not known)
        TheNetwork::Get().SendMessage(ptr, peerId, false);
        return true;
    }
    return false;
}

} // namespace Net
} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (net_lib.cpp).
namespace xcore {

class Allocator;

} // namespace xcore

/// Maximum lag time and stats update period, in seconds. Unreferenced: no code in the binary
/// reads their .rdata copies (0x82127BE0, 0x82127E38).
static const float kMaxLagTime = 1.0f;
static const float kStatsUpdateTime = 1.0f;

namespace {

/// The client type name, "client" (0x8446DA1C; the binary's symbol is a const pointer in an
/// anonymous namespace). No code or data in the binary refers to it.
const char *const kClientType = "client";

/// The net library's allocator (0x84570840, zero). No code or data in the binary refers
/// to it.
xcore::Allocator *gNetAllocator;

} // namespace
