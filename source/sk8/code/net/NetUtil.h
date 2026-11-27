// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net utilities: the Plasma (Fesl) services, the online game and its players, telemetry.
/// (The inline functions sit on their original lines: LogEvent's XCORE_PRINT reports line 367,
/// as in the binary.)

#ifndef NET_NETUTIL_H
#define NET_NETUTIL_H

#if defined _MSC_VER
    #pragma once
#endif
#include "main/modules/gamemodule.h"   // Sk8::SK8App
#include "main/flow/flowman.h"
#include "main/sk8appman.h"
#include "fesl/gamebrowser/gamebrowsergame.h"
#include <stdarg.h>
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/connection.h"
#include "fesl/gamemanager/gamemanager.h"
#include "fesl/gamemanager/gamemanagergame.h"
#include "fesl/gamemanager/gamemanagerplayer.h"
#include "fesl/hubsingle.h"
#include "fesl/servicehub.h"
#include "fesl/telemetrymanager.h"
#include "fesl/theatertypes.h"                 // Fesl::GamePlayerType
#include "fesl/threads.h"
#include "netattributes.h"
#include "netfourcc.h"
#include "xcore/impl/print.h"

namespace rw { namespace core { namespace stdc {

// Defined in rwstdc (rwstringprint.cpp); no rwstdc header of this tree declares it.
int Vsnprintf(char *destPtr, unsigned int destBufferSize, const char *format, char *argptr);

} } } // namespace rw::core::stdc

namespace Sk8 {
namespace Net {

class FourCC;
class NetworkImpl;
class OutputEvent_GameList;



// 0x827EE888
/// The connection state (ServiceState has the Fesl::ConnectionStatus values).
inline ServiceState GetServiceState()
{
    return (ServiceState)Fesl::HubSingle::ConnInstance()->GetStatus();
}


// 0x827EE8C8
inline bool IsConnected()
{
    return Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY;
}

// 0x82C1D0B8
/// The Plasma services, NULL while not connected.
inline Fesl::GameBrowser *GetGameBrowser()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetGameBrowser() : NULL;
}


// 0x829B1B98
inline Fesl::GameManager *GetGameManager()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetGameManager() : NULL;
}


// 0x827EE918
inline Fesl::PlasmaUserManager *GetUserManager()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetPlasmaUserManager() : NULL;
}


// 0x82CBCAD0
inline Fesl::Communicator *GetCommunicator()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetCommunicator() : NULL;
}


// 0x82CBCB48
inline Fesl::AssociationManager *GetAssociationManager()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetAssociationManager() : NULL;
}


// 0x82CBCBC0
inline Fesl::RankingService *GetRankingService()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetRankingService() : NULL;
}


// 0x82CBCC38
inline Fesl::RecordService *GetRecordService()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetRecordService() : NULL;
}


// 0x82CBCCB0
inline Fesl::AccountService *GetAccountService()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetAccountService() : NULL;
}


// 0x82CBCD28
inline Fesl::BlobService *GetBlobService()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetBlobService() : NULL;
}


// 0x82CBCDA0
inline Fesl::GameSummaryService *GetGameSummaryService()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetGameSummaryService() : NULL;
}


// 0x82CBCE18
inline Fesl::HTTPFileService *GetHTTPFileService()
{
    return IsConnected() ? Fesl::HubSingle::Instance()->GetHTTPFileService() : NULL;
}

// 0x82CBCE90
/// (No connection check for these two.)
inline Fesl::AchievementManager *GetAchievementManager()
{
    return Fesl::HubSingle::Instance()->GetAchievementManager();
}


// 0x82C1D130
inline Fesl::TelemetryManager *GetTelemetryManager()
{
    return Fesl::HubSingle::Instance()->GetTelemetryManager();
}









// 0x829B1C10
/// The online game this machine is in, or NULL.
inline Fesl::GameManagerGame *GetGame()
{
    Fesl::GameManager *gameManager = GetGameManager();
    return gameManager != NULL ? gameManager->GetGame() : NULL;
}


// 0x829B1CA8
inline Fesl::GameManagerPlayer *GetPlayer(__int64 id)
{
    Fesl::GameManagerGame *game = GetGame();
    return game != NULL ? game->GetPlayerByUser(id) : NULL;
}


// 0x827EE990
inline Fesl::PlasmaUser *GetLocalUser()
{
    Fesl::PlasmaUserManager *userManager = GetUserManager();
    return userManager != NULL ? userManager->GetLocalUser() : NULL;
}

// 0x827EEA28
/// The local user's id, -1 when there is none.
inline __int64 GetLocalPeerID()
{
    Fesl::PlasmaUser *localUser = GetLocalUser();
    return localUser != NULL ? localUser->GetUserId() : -1;
}

// 0x82BE94F0
/// The user id of the game's first participant (observers are skipped), -1 when there is none.
inline __int64 GetGameHostPeerID()
{
    Fesl::GameManagerGame *game = GetGame();
    const unsigned int playerCount = (game != NULL) ? game->GetPlayerCount() : 0;
    for (unsigned int playerIndex = 0; playerIndex < playerCount; ++playerIndex)
    {
        if (game->GetPlayerByIndex(playerIndex)->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_PARTICIPANT)
        {
            return game->GetPlayerByIndex(playerIndex)->GetUserId();
        }
    }
    return -1;
}


// 0x82BE95E0
inline bool IsHost()
{
    return GetLocalPeerID() == GetGameHostPeerID();
}


// 0x82C1D170
inline bool IsLocalPlayerHost()
{
    return GetLocalPeerID() == GetGameHostPeerID();
}


// 0x82CBCED0
inline bool IsSamePlayer(Fesl::PlasmaUser *user1, Fesl::PlasmaUser *user2)
{
    return user1->GetUserId() == user2->GetUserId();
}



// 0x82BF2DA0
inline bool IsInOnlineGame()
{
    if (Sk8::SK8App->GetIsFlowManActive())
    {
        return Sk8::SK8App->GetFlowMan().IsActive(Flow::STATE_OnlineGame);
    }
    else
    {
        return false;
    }
}































// 0x82BE9660
/// The local player's type in the game, GAME_PLAYER_TYPE_COUNT outside a game.
inline Fesl::GamePlayerType GetLocalPlayerType()
{
    Fesl::GameManagerGame *game = GetGame();
    if (game != NULL)
    {
        return game->GetLocalPlayer()->GetPlayerType();
    }
    return Fesl::GAME_PLAYER_TYPE_COUNT;
}


// 0x82C1D1F0
inline bool IsLocalPlayerObserver()
{
    return GetLocalPlayerType() == Fesl::GAME_PLAYER_TYPE_OBSERVER;
}


// 0x83837A68
inline bool IsPlayerObserver(__int64 userId)
{
    Fesl::GameManagerPlayer *player = GetPlayer(userId);
    return player != NULL && player->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_OBSERVER;
}


// 0x82BE96D8
inline bool IsLocalPlayerParticipant()
{
    return GetLocalPlayerType() == Fesl::GAME_PLAYER_TYPE_PARTICIPANT;
}


// 0x82C1D268
inline bool IsPlayerParticipant(__int64 userId)
{
    Fesl::GameManagerPlayer *player = GetPlayer(userId);
    return player != NULL && player->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_PARTICIPANT;
}


// 0x82C331A8
inline bool IsLocalPlayerInPrivateGame()
{
    if (IsInOnlineGame())
    {
        return GetAttributeValueBool(Attribute_IsPrivate);
    }
    return false;
}


















// 0x829B1D20
inline const char *GetPeerName(__int64 id)
{
    Fesl::GameManagerPlayer *player = GetPlayer(id);
    return player != NULL ? player->GetName() : NULL;
}


// 0x82C1D300
inline const char *GetLocalUserName()
{
    Fesl::PlasmaUser *localUser = GetLocalUser();
    return localUser != NULL ? localUser->GetUsername() : "";
}

// 0x82C33230
/// Sends a telemetry event (under the Plasma thread lock) and prints it on the Plasma channel.
inline void LogEvent(const FourCC &module, const FourCC &group, const char *event)
{
    Fesl::Threads::Instance()->Enter();
    XCORE_PRINT("Plasma", "Telemetry Event: %s/%s %s\n", module.c_str(), group.c_str(), event);
    Fesl::HubSingle::Instance()->GetTelemetryManager()->LogEvent(module, group, event);
    Fesl::Threads::Instance()->Leave();
}

// 0x82C33318
/// LogEvent with a printf-style event, cut to 15 characters.
inline void LogEventF(const FourCC &module, const FourCC &group, const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    char event[16];
    rw::core::stdc::Vsnprintf(event, sizeof(event), fmt, arguments);
    event[sizeof(event) - 1] = '\0';
    va_end(arguments);
    LogEvent(module, group, event);
}


// 0x838E7340
inline __int64 GetServerTimeInSeconds()
{
    return IsConnected() ? Fesl::HubSingle::ConnInstance()->GetServerTimeUTC()->ConvertToSeconds() : 0;
}

int GetNumberOfAssociatedPlayers();

__int64 GetAssociatedPlayerByIndex(int i);

void PopulateNetFriendData(NetUserData &data, __int64 userId);

bool IsGameLoaded();

bool IsGameSameVersion(Fesl::GameBrowserGame *game);

bool IsGameSameVersion(const char *versionAttribute);

bool IsGameAcceptObervers(Fesl::GameBrowserGame *game);

int FindTopRankedGame(const OutputEvent_GameList &gameList);

void PopulateNetFriendData(NetUserData &data, Fesl::GameManagerPlayer *player);

void PopulateNetFriendData(NetUserData &data, Fesl::PlasmaUser *aUser);

Sk8::Challenge::eChallengeTypes GetSk8ChallengeType(ChallengeType type);

ChallengeType GetNetChallengeType(Sk8::Challenge::eChallengeTypes type);

rw::math::vpu::Vector3 GetStreamerPosition();

void ShowOnlineError(Sk8::BE::eOnlineErrorCode errCode);

void FixupUrl(const char *urlSrc, char *urlDest, unsigned int maxSize);

int GetMaxSlotCount(ContentType type);

PresenceDistrict GetCurrentDistrict();

bool IsUserAFriend(__int64 userId);

void GetOwnTheSpotStatKey(const unsigned __int64 &key, char (&keyOut)[64]);

void UpdateOwnTheSpotBestScore(const unsigned __int64 &key, float score);

bool IsInMainMenu();

bool IsInOnlineRace();

Ptr<IPresenceHandle> PushPresence(const char *debugName);

void PauseGame();

void ResumeGame();

void SetBootFlowCompleted(bool isCompleted);

bool KickPlayer(__int64 peerId);

extern NetworkImpl *gNetworkImpl;

} // namespace Net
} // namespace Sk8

#endif // NET_NETUTIL_H
