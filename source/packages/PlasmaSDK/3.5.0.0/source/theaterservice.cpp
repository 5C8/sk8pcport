// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TheaterServiceImpl: the Fesl Theater service ("thtr": lobby and game lists, create/update/remove game,
/// enter/leave requests, host transfer, queue and reservation handling, on the theater connection) and the readers
/// of its responses and notices; TheaterCreateGameParams.

#include "fesl/debug.h"
#include "fesl/hubsingle.h"
#include "fesl/namevaluepair.h"
#include "fesl/theatertypes.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/attributemapimpl.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/util.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsockx.h>
#include <xtl.h>

namespace Fesl {

const char *THEATER_SERVICE_NAME = "thtr";  // the service's name in its transaction kinds

} // namespace Fesl

// The Theater protocol version sent with Connect.
static const char *THEATER_PROTOCOL_VERSION = "2";

namespace Fesl {

// The service's transactions (TheaterServiceImpl::Init names them by their four-character codes).















































TransactionKind THEATER_TXN_CONNECT;
TransactionKind THEATER_TXN_LOGIN;
TransactionKind THEATER_TXN_GET_REGION_LIST;
TransactionKind THEATER_TXN_REGION_DATA;
TransactionKind THEATER_TXN_GET_LOBBY_LIST;
TransactionKind THEATER_TXN_LOBBY_DATA;
TransactionKind THEATER_TXN_GET_GAME_LIST;
TransactionKind THEATER_TXN_GET_GAME_DATA;
TransactionKind THEATER_TXN_GAME_DETAILS;
TransactionKind THEATER_TXN_PLAYER_DATA;
TransactionKind THEATER_TXN_CREATE_GAME;
TransactionKind THEATER_TXN_UPDATE_GAME_DATA;
TransactionKind THEATER_TXN_UPDATE_GAME_DETAILS;
TransactionKind THEATER_TXN_UPDATE_PLAYER_DATA;
TransactionKind THEATER_TXN_UPDATE_BRACKET;
TransactionKind THEATER_TXN_ENTER_GAME_REQUEST;
TransactionKind THEATER_TXN_ENTER_GAME_NOTICE;
TransactionKind THEATER_TXN_LEAVE_GAME;
TransactionKind THEATER_TXN_ENTER_GAME_HOST_REQUEST;
TransactionKind THEATER_TXN_ENTER_GAME_HOST_RESPONSE;
TransactionKind THEATER_TXN_QUEUE_INFO_NOTICE;
TransactionKind THEATER_TXN_PLAYER_ENTERED;
TransactionKind THEATER_TXN_PLAYER_EXITED;
TransactionKind THEATER_TXN_REMOVE_GAME;
TransactionKind THEATER_TXN_PING;
TransactionKind THEATER_TXN_SEND_HOST_MESSAGE;
TransactionKind THEATER_TXN_RECV_HOST_MESSAGE;
TransactionKind THEATER_TXN_KICK_PLAYER;
TransactionKind THEATER_TXN_GAME_REMOVED;
TransactionKind THEATER_TXN_KICK_GAME;
TransactionKind THEATER_TXN_REPORT_ABUSE;
TransactionKind THEATER_TXN_DISCONNECT;
TransactionKind THEATER_TXN_RESERVATION;
TransactionKind THEATER_TXN_KEEP;
TransactionKind THEATER_TXN_HGAM;
TransactionKind THEATER_TXN_GAME_RESET;
TransactionKind THEATER_TXN_GAME_RECLAIM;
TransactionKind THEATER_TXN_GET_PLAYER_COUNT;
TransactionKind THEATER_TXN_HOST_LOST;
TransactionKind THEATER_TXN_HOST_ACKNOWLEDGE;
TransactionKind THEATER_TXN_HOST_TRANSFER_REQUEST;
TransactionKind THEATER_TXN_HOST_TRANSFER_START_NOTICE;
TransactionKind THEATER_TXN_HOST_TRANSFER_RESPONSE;
TransactionKind THEATER_TXN_HOST_TRANSFER_FINISH_NOTICE;
TransactionKind THEATER_TXN_RESERVATION_NOTIFY;
TransactionKind THEATER_TXN_RESERVATION_CANCELLED;
TransactionKind THEATER_TXN_QUEUE_ENTER;
TransactionKind THEATER_TXN_QUEUE_LEAVE;
TransactionKind THEATER_TXN_DEQUEUE_PLAYER;
TransactionKind THEATER_TXN_QUEUE_KICK;
TransactionKind THEATER_TXN_QUEUE_UPDATE;
const TransactionKind *gTheaterServiceTxnKinds[52] = {
    &THEATER_TXN_CONNECT, &THEATER_TXN_LOGIN, &THEATER_TXN_GET_REGION_LIST, &THEATER_TXN_REGION_DATA,
    &THEATER_TXN_GET_LOBBY_LIST, &THEATER_TXN_LOBBY_DATA, &THEATER_TXN_GET_GAME_LIST, &THEATER_TXN_GET_GAME_DATA,
    &THEATER_TXN_GAME_DETAILS, &THEATER_TXN_PLAYER_DATA, &THEATER_TXN_CREATE_GAME, &THEATER_TXN_UPDATE_GAME_DATA,
    &THEATER_TXN_UPDATE_GAME_DETAILS, &THEATER_TXN_UPDATE_PLAYER_DATA, &THEATER_TXN_UPDATE_BRACKET,
    &THEATER_TXN_ENTER_GAME_REQUEST, &THEATER_TXN_ENTER_GAME_NOTICE, &THEATER_TXN_LEAVE_GAME,
    &THEATER_TXN_ENTER_GAME_HOST_REQUEST, &THEATER_TXN_ENTER_GAME_HOST_RESPONSE, &THEATER_TXN_QUEUE_INFO_NOTICE,
    &THEATER_TXN_PLAYER_ENTERED, &THEATER_TXN_PLAYER_EXITED, &THEATER_TXN_REMOVE_GAME, &THEATER_TXN_PING,
    &THEATER_TXN_SEND_HOST_MESSAGE, &THEATER_TXN_RECV_HOST_MESSAGE, &THEATER_TXN_KICK_PLAYER,
    &THEATER_TXN_GAME_REMOVED, &THEATER_TXN_KICK_GAME, &THEATER_TXN_REPORT_ABUSE, &THEATER_TXN_DISCONNECT,
    &THEATER_TXN_RESERVATION, &THEATER_TXN_KEEP, &THEATER_TXN_HGAM, &THEATER_TXN_GAME_RESET,
    &THEATER_TXN_GAME_RECLAIM, &THEATER_TXN_GET_PLAYER_COUNT, &THEATER_TXN_HOST_LOST, &THEATER_TXN_HOST_ACKNOWLEDGE,
    &THEATER_TXN_HOST_TRANSFER_REQUEST, &THEATER_TXN_HOST_TRANSFER_START_NOTICE, &THEATER_TXN_HOST_TRANSFER_RESPONSE,
    &THEATER_TXN_HOST_TRANSFER_FINISH_NOTICE, &THEATER_TXN_RESERVATION_NOTIFY, &THEATER_TXN_RESERVATION_CANCELLED,
    &THEATER_TXN_QUEUE_ENTER, &THEATER_TXN_QUEUE_LEAVE, &THEATER_TXN_DEQUEUE_PLAYER, &THEATER_TXN_QUEUE_KICK,
    &THEATER_TXN_QUEUE_UPDATE
};  // NULL-terminated

/// The Theater service (12 bytes; every member is private, it is used through the interface): encodes the Theater
/// requests into transactions on the theater connection; each request is a four-character transaction kind whose
/// fields are its parameters.
class TheaterServiceImpl : private TheaterService, private ServiceImpl
{
    friend Service *CreateTheaterService(ServiceHubImpl *shi);
    static bool mInitialized;















































    // 0x83270770
    TheaterServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x832707E0
    void Init()
    {
        if (!mInitialized)
        {
            THEATER_TXN_CONNECT.Init(THEATER_SERVICE_NAME, 'CONN');
            THEATER_TXN_LOGIN.Init(THEATER_SERVICE_NAME, 'USER');
            THEATER_TXN_GET_REGION_LIST.Init(THEATER_SERVICE_NAME, 'RLST');
            THEATER_TXN_REGION_DATA.Init(THEATER_SERVICE_NAME, 'RDAT');
            THEATER_TXN_GET_LOBBY_LIST.Init(THEATER_SERVICE_NAME, 'LLST');
            THEATER_TXN_LOBBY_DATA.Init(THEATER_SERVICE_NAME, 'LDAT');
            THEATER_TXN_GET_GAME_LIST.Init(THEATER_SERVICE_NAME, 'GLST');
            THEATER_TXN_GET_GAME_DATA.Init(THEATER_SERVICE_NAME, 'GDAT');
            THEATER_TXN_GAME_DETAILS.Init(THEATER_SERVICE_NAME, 'GDET');
            THEATER_TXN_PLAYER_DATA.Init(THEATER_SERVICE_NAME, 'PDAT');
            THEATER_TXN_CREATE_GAME.Init(THEATER_SERVICE_NAME, 'CGAM');
            THEATER_TXN_UPDATE_GAME_DATA.Init(THEATER_SERVICE_NAME, 'UGAM');
            THEATER_TXN_UPDATE_GAME_DETAILS.Init(THEATER_SERVICE_NAME, 'UGDE');
            THEATER_TXN_UPDATE_PLAYER_DATA.Init(THEATER_SERVICE_NAME, 'UPLA');
            THEATER_TXN_UPDATE_BRACKET.Init(THEATER_SERVICE_NAME, 'UBRA');
            THEATER_TXN_ENTER_GAME_REQUEST.Init(THEATER_SERVICE_NAME, 'EGAM');
            THEATER_TXN_ENTER_GAME_NOTICE.Init(THEATER_SERVICE_NAME, 'EGEG');
            THEATER_TXN_LEAVE_GAME.Init(THEATER_SERVICE_NAME, 'ECNL');
            THEATER_TXN_ENTER_GAME_HOST_REQUEST.Init(THEATER_SERVICE_NAME, 'EGRQ');
            THEATER_TXN_ENTER_GAME_HOST_RESPONSE.Init(THEATER_SERVICE_NAME, 'EGRS');
            THEATER_TXN_QUEUE_INFO_NOTICE.Init(THEATER_SERVICE_NAME, 'QLEN');
            THEATER_TXN_PLAYER_ENTERED.Init(THEATER_SERVICE_NAME, 'PENT');
            THEATER_TXN_PLAYER_EXITED.Init(THEATER_SERVICE_NAME, 'PLVT');
            THEATER_TXN_REMOVE_GAME.Init(THEATER_SERVICE_NAME, 'RGAM');
            THEATER_TXN_PING.Init(THEATER_SERVICE_NAME, 'PING');
            THEATER_TXN_SEND_HOST_MESSAGE.Init(THEATER_SERVICE_NAME, 'HOMG');
            THEATER_TXN_RECV_HOST_MESSAGE.Init(THEATER_SERVICE_NAME, 'HMRQ');
            THEATER_TXN_KICK_PLAYER.Init(THEATER_SERVICE_NAME, 'KICK');
            THEATER_TXN_GAME_REMOVED.Init(THEATER_SERVICE_NAME, 'GREM');
            THEATER_TXN_KICK_GAME.Init(THEATER_SERVICE_NAME, 'KGAM');
            THEATER_TXN_REPORT_ABUSE.Init(THEATER_SERVICE_NAME, 'ABUS');
            THEATER_TXN_DISCONNECT.Init(THEATER_SERVICE_NAME, 'DISC');
            THEATER_TXN_RESERVATION.Init(THEATER_SERVICE_NAME, 'RESV');
            THEATER_TXN_KEEP.Init(THEATER_SERVICE_NAME, 'KEEP');
            THEATER_TXN_HGAM.Init(THEATER_SERVICE_NAME, 'HGAM');
            THEATER_TXN_GAME_RESET.Init(THEATER_SERVICE_NAME, 'GRST');
            THEATER_TXN_GAME_RECLAIM.Init(THEATER_SERVICE_NAME, 'RCLM');
            THEATER_TXN_GET_PLAYER_COUNT.Init(THEATER_SERVICE_NAME, 'PCNT');
            THEATER_TXN_HOST_LOST.Init(THEATER_SERVICE_NAME, 'HLST');
            THEATER_TXN_HOST_ACKNOWLEDGE.Init(THEATER_SERVICE_NAME, 'HACK');
            THEATER_TXN_HOST_TRANSFER_REQUEST.Init(THEATER_SERVICE_NAME, 'HXFR');
            THEATER_TXN_HOST_TRANSFER_START_NOTICE.Init(THEATER_SERVICE_NAME, 'HTSN');
            THEATER_TXN_HOST_TRANSFER_RESPONSE.Init(THEATER_SERVICE_NAME, 'HTRS');
            THEATER_TXN_HOST_TRANSFER_FINISH_NOTICE.Init(THEATER_SERVICE_NAME, 'HTFN');
            THEATER_TXN_RESERVATION_NOTIFY.Init(THEATER_SERVICE_NAME, 'RSRQ');
            THEATER_TXN_RESERVATION_CANCELLED.Init(THEATER_SERVICE_NAME, 'RSCL');
            THEATER_TXN_QUEUE_ENTER.Init(THEATER_SERVICE_NAME, 'QENT');
            THEATER_TXN_QUEUE_LEAVE.Init(THEATER_SERVICE_NAME, 'QLVT');
            THEATER_TXN_DEQUEUE_PLAYER.Init(THEATER_SERVICE_NAME, 'DQEG');
            THEATER_TXN_QUEUE_KICK.Init(THEATER_SERVICE_NAME, 'QKCK');
            THEATER_TXN_QUEUE_UPDATE.Init(THEATER_SERVICE_NAME, 'UQUE');

            mInitialized = true;
        }

    }
    // Starts a transaction of the given kind; Theater transactions go out once the connection is up.
    // 0x83270F70
    void InitTxn(Transaction *ft, const int txnKind)
    {
        ft->Clear();
        ft->SetKind(txnKind);
        ft->SetAllowedServiceState(kFeslConnConnected);
    }


    // 0x83270E88
    virtual void Connect(Transaction *ft, const char *productName, const char *productVer, const char *productPlat, const char *locale, const char *sdkVersion)
    {
        InitTxn(ft, 'CONN');
        ft->AddString("PROT", THEATER_PROTOCOL_VERSION);
        ft->AddString("PROD", productName);
        ft->AddString("VERS", productVer);
        if ((productPlat != NULL) && (strlen(productPlat) != 0))
            ft->AddString("PLAT", productPlat);

        ft->AddString("LOCALE", locale);
        ft->AddString("SDKVERSION", sdkVersion);
    }

    // 0x83270FB8
    virtual void Login(Transaction *ft, const char *cid, const char *macaddr, const char *sku, const char *lkey, const char *name)
    {
        InitTxn(ft, 'USER');
        ft->AddString("CID", cid);
        ft->AddString("MAC", macaddr);
        ft->AddString("SKU", sku);
        ft->AddString("LKEY", lkey);
        ft->AddString("NAME", name);
    }
    // 0x83271068
    virtual void GetRegionList(Transaction *ft)
    {
        InitTxn(ft, 'RLST');
    }




    // 0x832710A0
    virtual void GetLobbyList(Transaction *ft, bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, unsigned int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, const char *favPlayerUIDs, const char *favGameUIDs)
    {
        InitTxn(ft, 'LLST');
        ft->AddBool("FILTER-FAV-ONLY", favoritesOnly);
        ft->AddBool("FILTER-NOT-FULL", notFull);
        ft->AddBool("FILTER-NOT-PRIVATE", notPrivate);
        ft->AddBool("FILTER-NOT-CLOSED", notClosed);
        ft->AddInt("FILTER-MIN-SIZE", minPlayers);
        if (attributes != NULL)
            attributes->WriteToTxnAsMap(ft, "FILTER-ATTR-U-", "");
        ft->AddString("FAV-PLAYER", favPlayers);
        ft->AddString("FAV-GAME", favGames);

        ft->AddString("FAV-PLAYER-UID", favPlayerUIDs);
        ft->AddString("FAV-GAME-UID", favGameUIDs);
    }




    // 0x832711E0
    virtual void GetGameList(Transaction *ft, int lobbyId, TheaterGameType gameType, bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, unsigned int minPlayers, const AttributeMap *attributes, const char *favPlayers, const char *favGames, int startingGameId, int count, const char *favPlayerUIDs, const char *favGameUIDs)
    {
        InitTxn(ft, 'GLST');
        ft->AddInt("LID", lobbyId);
        EncodeGameTypeInTransaction(ft, gameType);
        ft->AddBool("FILTER-FAV-ONLY", favoritesOnly);
        ft->AddBool("FILTER-NOT-FULL", notFull);
        ft->AddBool("FILTER-NOT-PRIVATE", notPrivate);
        ft->AddBool("FILTER-NOT-CLOSED", notClosed);
        ft->AddInt("FILTER-MIN-SIZE", minPlayers);
        if (attributes != NULL)
            attributes->WriteToTxnAsMap(ft, "FILTER-ATTR-U-", "");
        ft->AddString("FAV-PLAYER", favPlayers);
        ft->AddString("FAV-GAME", favGames);
        if (startingGameId > 0)
        {
            ft->AddInt("GID", startingGameId);
        }
        ft->AddInt("COUNT", count);

        ft->AddString("FAV-PLAYER-UID", favPlayerUIDs);
        ft->AddString("FAV-GAME-UID", favGameUIDs);
    }
    // 0x83271378
    virtual void GetGameData(Transaction *ft, int lobbyId, int gameId)
    {
        InitTxn(ft, 'GDAT');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
    }

    // 0x832713E0
    virtual void GetGameData(Transaction *ft, const char *userName, TheaterGameType type)
    {
        InitTxn(ft, 'GDAT');
        ft->AddString("USER", userName);
        EncodeGameTypeInTransaction(ft, type);
    }
    // 0x83271448
    virtual void GetGameData(Transaction *ft, __int64 userId, TheaterGameType type)
    {
        InitTxn(ft, 'GDAT');
        ft->AddInt64("UID", userId);
        EncodeGameTypeInTransaction(ft, type);
    }
    // 0x832714B0
    virtual void GetGameData(Transaction *ft, const unsigned __int64 &xuid, TheaterGameType type)
    {
        InitTxn(ft, 'GDAT');

        // Xbox 360: the host's XUID.
        ft->AddInt64("XUID", xuid);
        EncodeGameTypeInTransaction(ft, type);



    }
    // Writes the join mode: "O" open, "W" wait, "C" closed.
    // 0x83271B18
    void EncodeTheaterJoinMode(Transaction *ft, TheaterJoinMode joinMode)
    {
        switch (joinMode)
        {
            case THEATER_JOIN_OPEN:
            {
                ft->AddString("JOIN", "O");
                break;
            }
            case THEATER_JOIN_WAIT:
            {
                ft->AddString("JOIN", "W");
                break;
            }
            case THEATER_JOIN_CLOSED:
            {
                ft->AddString("JOIN", "C");
                break;
            }
            default:
                FESL_ASSERT(false && "Unknown TheaterJoinMode");
                break;
        }
    }

    // 0x83271518
    virtual void CreateGame(Transaction *ft, const TheaterCreateGameParams *params, int externalPort)
    {
        AllocNamePusher tempMemPusher("TheaterServiceImpl::CreateGame");

        InitTxn(ft, 'CGAM');

        ft->AddInt("LID", params->GetLobbyRef());
        ft->AddBool("RESERVE-HOST", params->GetReserveHostStatus());
        ft->AddString("NAME", params->GetGameName());
        ft->AddInt("PORT", externalPort);

        switch (ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetXb360DedicatedServerType())
        {
            case GameManagerParameters::XB360_DEDICATED_SERVER_TYPE_SG:
                // A secure gateway server: its port and service id.
                ft->AddInt("SG-PORT", params->GetSgPort());
                ft->AddString("SID", params->GetServiceId());

                break;

            case GameManagerParameters::XB360_DEDICATED_SERVER_TYPE_XLSP:
                ft->AddInt("XLSP-PORT", params->GetXLSPPort());
                ft->AddString("XLSP-NAME", params->GetXLSPName());
                break;

            default:
                break;
        }

        // Host migration: in ascending ("A") or descending ("D") order.


        ft->AddString("HTTYPE", (params->GetHostMigrationOrder() == GAMEMANAGER_HOST_MIGRATION_ORDER_ASCEND) ? "A" : "D");
        EncodeGameTypeInTransaction(ft, params->GetGameType());
        ft->AddInt("QLEN", params->GetQueueLength());

        ft->AddBool("DISABLE-AUTO-DEQUEUE", params->IsCustomQueuingEnabled());

        ft->AddBool("HXFR", params->IsHostMigrationEnabled());

        // The internal address, for players behind the same NAT.
        unsigned int addr = ServiceHubImpl::Instance()->GetLocalIPAddress();
        if (addr != 0)
        {
            char buf[64];




            sprintf(buf, "%hu.%hu.%hu.%hu", (unsigned char)(addr >> 24), (unsigned char)(addr >> 16), (unsigned char)(addr >> 8), (unsigned char)addr);

            ft->AddInt("INT-PORT", params->GetPort());
            ft->AddString("INT-IP", buf);
        }

        // The capacities: participants are the game's players, observers go in game attributes.



        int participantCapacity = params->GetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT);
        ft->AddInt("MAX-PLAYERS", participantCapacity);
        int observerCapacity = params->GetPlayerTypeCapacity(GAME_PLAYER_TYPE_OBSERVER);
        ft->AddInt("B-maxObservers", observerCapacity);

        // No observers yet.

        ft->AddInt("B-numObservers", 0);

        if (params->GetPasswordUsed())
            ft->AddBool("PASSWORD", true);

        // A persistent game: its id and the secret to reclaim it.
        if (params->GetPersistentId() != NULL)
        {
            ft->AddString("UGID", params->GetPersistentId()->GetGuid());
            ft->AddString("SECRET", params->GetSecret());
        }

        params->GetAttributes()->WriteToTxnAsMap(ft, "B-U-", "");

        ft->AddString("B-version", params->GetGameProtocolVersion());

        unsigned int reserveCount = params->GetReserveCount();
        const __int64 *reserveIDs = params->GetReserveIds();

        if ((reserveIDs != NULL) && (reserveCount != 0))
        {
            // The reserved players as "<user id>-<index>" joined by ';' (35 characters each at most).


            unsigned int size = reserveCount * 35;
            char *value = (char *)AllocatorImpl::InternalInstance()->Alloc(size, ALLOCATION_TYPE_DEFAULT);
            value[0] = '\0';
            for (unsigned int i = 0; i < reserveCount; i++)
            {
                char buf[32];





                sprintf(buf, "%I64d", reserveIDs[i]);
                strcat(value, buf);
                strcat(value, "-");
                sprintf(buf, "%d", i);
                strcat(value, buf);
                if (i < reserveCount - 1)
                {
                    strcat(value, ";");
                }
            }
            ft->AddString("RESERVE-IDS", value);
            ft->AddInt("RESERVE-TIMEOUT", params->GetReserveTimeout());
            AllocatorImpl::InternalInstance()->Free(value, ALLOCATION_TYPE_DEFAULT);
        }

        EncodeTheaterJoinMode(ft, params->GetTheaterJoinMode());

        if (params->GetResetTicket() != NULL)
        {
            ft->AddString("RT", params->GetResetTicket());
        }

        // Xbox 360: the game's session id.
        ft->AddInt64("XB360SESS", *(const __int64 *)params->GetXb360SessionId());

    }


    // 0x83271C30
    virtual void UpdateGameData(Transaction *ft, int lobbyId, int gameId, TheaterJoinMode joinMode, unsigned int *const playerTypeCapacity, unsigned int *const playerTypeCount)
    {
        InitTxn(ft, 'UGAM');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        EncodeTheaterJoinMode(ft, joinMode);

        // The participants are the game's players.

        ft->AddInt("MAX-PLAYERS", playerTypeCapacity[GAME_PLAYER_TYPE_PARTICIPANT]);

        // The observers go in game attributes.
        ft->AddInt("B-maxObservers", playerTypeCapacity[GAME_PLAYER_TYPE_OBSERVER]);
        ft->AddInt("B-numObservers", playerTypeCount[GAME_PLAYER_TYPE_OBSERVER]);


    }



    // 0x83271D00
    virtual void UpdateGameData(Transaction *ft, int lobbyId, int gameId, const char *gameName, const AttributeMap *attribs, TheaterJoinMode joinMode, const char *resetTicket)
    {
        InitTxn(ft, 'UGAM');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        ft->AddString("NAME", gameName);

        if (attribs != NULL)
        {
            attribs->WriteToTxnAsMap(ft, "B-U-", "");
        }

        EncodeTheaterJoinMode(ft, joinMode);

        if (resetTicket != NULL)
        {
            ft->AddString("RT", resetTicket);
        }
    }

    // 0x83271DF8
    virtual void UpdateGameDetails(Transaction *ft, int lobbyId, int gameId, const AttributeMap *attributes)
    {
        InitTxn(ft, 'UGDE');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        attributes->WriteToTxnAsMap(ft, "D-", "");
    }

    // 0x83271E90
    virtual void UpdatePlayerData(Transaction *ft, int lobbyId, int gameId, int playerID, const AttributeMap *attributes, int hostMigrationOrder)
    {
        InitTxn(ft, 'UPLA');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        ft->AddInt("PID", playerID);
        ft->AddInt("HMO", hostMigrationOrder);
        attributes->WriteToTxnAsMap(ft, "P-", "");
    }
    // 0x83271F58
    virtual void UpdateBracket(Transaction *ft, int lobbyId, int gameId, bool start)
    {
        InitTxn(ft, 'UBRA');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        ft->AddBool("START", start);
    }
    // The fields every enter-game request has: request attributes, port, address, play group and player type.
    // internalPort is not sent on this platform.
    // 0x83271FD8
    virtual void EnterGameRequestCommon(Transaction *ft, int externalPort, int internalPort, const AttributeMap *requestParams, __int64 *const group, unsigned int groupCount, GamePlayerType playerType, __int64 playGroupRef)
    {
        InitTxn(ft, 'EGAM');


        if (requestParams != NULL)
        {
            requestParams->WriteToTxnAsMap(ft, "R-U-", "");
        }


        ft->AddInt("PORT", externalPort);

        // Xbox 360: the player's XNADDR.
        XNADDR xnaddr;
        XNetGetTitleXnAddr(&xnaddr);
        ft->AddBase64Content("R-XNADDR", &xnaddr, sizeof(xnaddr));

        // (Other platforms' code.)














        // The play group entering with the player.
        if ((group != NULL) && (groupCount > 0))
        {
            ft->AddInt("GROUP.[]", groupCount);
            for (unsigned int counter = 0; counter < groupCount; counter++)
            {
                char label[256];
                sprintf(label, "GROUP.%i", counter);
                ft->AddInt64(label, group[counter]);
            }
        }


        if (playGroupRef != 0)
        {
            ft->AddInt64("R-GROUPID", playGroupRef);
        }


        if (playerType == GAME_PLAYER_TYPE_PARTICIPANT)
            ft->AddString("PTYPE", "P");
        else if (playerType == GAME_PLAYER_TYPE_OBSERVER)
            ft->AddString("PTYPE", "O");
        else
            FESL_ASSERT(false);
    }





    // 0x83272200
    virtual void EnterGameRequest(Transaction *ft, int lobbyId, int gameId, int externalPort, int internalPort, const AttributeMap *requestParams, __int64 *const group, unsigned int groupCount, GamePlayerType playerType, __int64 playGroupRef)
    {

        EnterGameRequestCommon(ft, externalPort, internalPort, requestParams, group, groupCount, playerType, playGroupRef);

        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
    }





    // 0x832722A0
    virtual void EnterGameRequest(Transaction *ft, const char *userName, int externalPort, int internalPort, TheaterGameType type, const AttributeMap *requestParams, __int64 *const group, unsigned int groupCount, GamePlayerType playerType, __int64 playGroupRef)
    {

        EnterGameRequestCommon(ft, externalPort, internalPort, requestParams, group, groupCount, playerType, playGroupRef);
        ft->AddString("USER", userName);
        ft->AddString("R-USER", userName);
        EncodeGameTypeInTransaction(ft, type);
    }






    // 0x83272350
    virtual void EnterGameRequest(Transaction *ft, __int64 id, int externalPort, int internalPort, TheaterGameType type, const AttributeMap *requestParams, __int64 *const group, unsigned int groupCount, GamePlayerType playerType, __int64 playGroupRef)
    {

        EnterGameRequestCommon(ft, externalPort, internalPort, requestParams, group, groupCount, playerType, playGroupRef);
        ft->AddInt64("UID", id);
        ft->AddInt64("R-UID", id);
        EncodeGameTypeInTransaction(ft, type);
    }





    // 0x83272400
    virtual void EnterGameRequest(Transaction *ft, const unsigned __int64 &xuid, int externalPort, int internalPort, TheaterGameType type, const AttributeMap *requestParams, __int64 *const group, unsigned int groupCount, GamePlayerType playerType, __int64 playGroupRef)
    {

        EnterGameRequestCommon(ft, externalPort, internalPort, requestParams, group, groupCount, playerType, playGroupRef);

        ft->AddInt64("XUID", xuid);
        ft->AddInt64("R-XUID", xuid);



        EncodeGameTypeInTransaction(ft, type);
    }

    // 0x832724B8
    virtual void LeaveGame(Transaction *ft, int lobbyId, int gameId)
    {
        InitTxn(ft, 'ECNL');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
    }

    // 0x83272520
    virtual void EnterGameHostResponse(Transaction *ft, int lobbyId, int gameId, bool isAllowed, int playerId, int reason)
    {
        InitTxn(ft, 'EGRS');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        ft->AddBool("ALLOWED", isAllowed);
        ft->AddInt("PID", playerId);
        char reasonStr[28];
        sprintf(reasonStr, "%d", reason);
        if (!isAllowed)
            ft->AddString("REASON", reasonStr);

    }

    // 0x83272620
    virtual void PlayerEntered(Transaction *ft, int lobbyId, int gameId, int playerId, const NameValuePair<char const *> *const attributes, unsigned int attributeCount)
    {
        InitTxn(ft, 'PENT');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        ft->AddInt("PID", playerId);
        for (int i = 0; i < (int)attributeCount; i++)
        {
            char fname[64] = "";
            sprintf(fname, "P-%s", attributes[i].GetName());
            ft->AddString(fname, attributes[i].GetValue());
        }
    }
    // 0x83272778
    virtual void PlayerExited(Transaction *ft, int lobbyId, int gameId, int playerId)
    {
        InitTxn(ft, 'PLVT');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        ft->AddInt("PID", playerId);
    }
    // 0x832727F8
    virtual void RemoveGame(Transaction *ft, int lobbyId, int gameId)
    {
        InitTxn(ft, 'RGAM');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
    }
    // 0x83272860
    virtual void RemoveGame(Transaction *ft, TheaterGameType type)
    {
        InitTxn(ft, 'RGAM');
        EncodeGameTypeInTransaction(ft, type);
    }
    // 0x832728B0
    virtual void Ping(Transaction *ft)
    {
        InitTxn(ft, 'PING');
    }


    // 0x832728E8
    virtual void ReportAbuse(Transaction *ft, int lobbyId, int gameId, int playerId, TheaterAbuseType type, const char *reason)
    {
        InitTxn(ft, 'ABUS');
        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        if (playerId != 0)
        {
            ft->AddInt("PID", playerId);
        }
        const char *typeStr = NULL;
        switch (type)
        {
            case THEATER_ABUSE_LANGUAGE: typeStr = "Language"; break;
            case THEATER_ABUSE_HARASSMENT: typeStr = "Harassment"; break;
            case THEATER_ABUSE_CHEATING: typeStr = "Cheating"; break;
            case THEATER_ABUSE_ILLEGAL: typeStr = "Illegal"; break;
            case THEATER_ABUSE_GENERAL: typeStr = "General"; break;
            case THEATER_ABUSE_OTHER: typeStr = "Other"; break;
            default: FESL_VERIFY(false && "Bad abuse type."); break;
        }
        if (typeStr != NULL)
            ft->AddString("TYPE", typeStr);

        if ((reason != NULL) && (strlen(reason) != 0))
            ft->AddString("REASON", reason);

    }


    // 0x83272AE8
    virtual void ReservePlayers(Transaction *ft, int lobbyId, int gameId, const __int64 *const playerUIDs, unsigned int count, TheaterReserveAction action, int seconds)
    {
        InitTxn(ft, 'RESV');
        char playerStr[256];
        playerStr[0] = '\0';

        Utilities::BuildDelimitedString(playerUIDs, count, playerStr, sizeof(playerStr), ';');

        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        ft->AddString("UIDS", playerStr);
        ft->AddInt("TIMO", seconds);

        switch (action)
        {
            case THEATER_ACTION_HOLD:
            {
                ft->AddString("ACTION", "HLD");
                break;
            }
            case THEATER_ACTION_RELEASE:
            {
                ft->AddString("ACTION", "REL");
                break;
            }
            case THEATER_ACTION_RELEASE_ALL:
            {
                ft->AddString("ACTION", "RAL");
                break;
            }
            default:
                FESL_VERIFY(false && "Bad action type.");
                break;
        }

    }

    // 0x83272CA8
    virtual void GetActivePlayerCountInLobby(Transaction *ft, int lobbyId)
    {
        InitTxn(ft, 'PCNT');
        ft->AddInt("LID", lobbyId);
    }
    // 0x83272CF8
    virtual void SignalHostLost(Transaction *ft, int lobbyId, int gameId, int hostId)
    {
        InitTxn(ft, 'HLST');
        EncodeLobbyIdGameIdInTransaction(ft, lobbyId, gameId);
        ft->AddInt("HPID", hostId);

    }
    // 0x83272D68
    virtual void RespondToHostAcknowledge(Transaction *ft, int lobbyId, int gameId)
    {
        InitTxn(ft, 'HACK');
        EncodeLobbyIdGameIdInTransaction(ft, lobbyId, gameId);
    }
    // 0x83272DC0
    virtual void TransferHost(Transaction *ft, int lobbyId, int gameId, int newHostId, bool keepHostAlive)
    {
        InitTxn(ft, 'HXFR');
        EncodeLobbyIdGameIdInTransaction(ft, lobbyId, gameId);
        ft->AddInt("PID", newHostId);
        ft->AddBool("HKEEP", keepHostAlive);
    }


    // 0x83272E48
    virtual void RespondToHostTransferRequest(Transaction *ft, int lobbyId, int gameId, int internalPort, int externalPort, const XNKID *xb360SessionId)
    {
        InitTxn(ft, 'HTRS');
        EncodeLobbyIdGameIdInTransaction(ft, lobbyId, gameId);
        ft->AddInt("PORT", externalPort);

        // Xbox 360: the new host's session id.
        if (xb360SessionId != NULL)
        {
            ft->AddInt64("XB360SESS", *(const __int64 *)xb360SessionId);
        }

        // The internal address, for players behind the same NAT.
        unsigned int addr = ServiceHubImpl::Instance()->GetLocalIPAddress();

        if (addr != 0)
        {
            char buf[64];




            sprintf(buf, "%hu.%hu.%hu.%hu", (unsigned char)(addr >> 24), (unsigned char)(addr >> 16), (unsigned char)(addr >> 8), (unsigned char)addr);

            ft->AddInt("INT-PORT", internalPort);
            ft->AddString("INT-IP", buf);
        }


    }


    // 0x83272F98
    virtual void QueueKick(Transaction *ft, int lobbyId, int gameId, int playerId, int reason)
    {
        InitTxn(ft, 'QKCK');

        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        ft->AddInt("PID", playerId);

        char reasonStr[16];
        sprintf(reasonStr, "%d", reason);
        ft->AddString("REASON", reasonStr);
    }


    // 0x83273070
    virtual void DequeuePlayerForEntry(Transaction *ft, int lobbyId, int gameId, int playerId)
    {
        InitTxn(ft, 'DQEG');

        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);
        ft->AddInt("PID", playerId);
    }

    // Sends the queue order: the player ids joined by ','.
    // 0x832730F0
    virtual void QueueUpdate(Transaction *ft, int lobbyId, int gameId, const int *const playerIds, unsigned int numPlayers)
    {
        InitTxn(ft, 'UQUE');

        ft->AddInt("LID", lobbyId);
        ft->AddInt("GID", gameId);

        char qpos[512];


        qpos[0] = '\0';

        for (unsigned int i = 0; i < numPlayers; i++)
        {
            char c[16];
            if (i == 0)
            {
                sprintf(c, "%d", playerIds[i]);
            }
            else
            {
                sprintf(c, ",%d", playerIds[i]);
            }
            strcat(qpos, c);
        }

        if (numPlayers > 0)
        {
            ft->AddString("QUEUE", qpos);
        }
    }


    // 0x83273240
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetTheaterConnTransactor();
    }

    // 0x832732B8
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        int txnKind;

        if ((txnKind = ft->GetKind()) == -1)
        {
            return NULL;
        }

        for (const TransactionKind **ftkpp = gTheaterServiceTxnKinds; *ftkpp != NULL; ftkpp++)
        {
            int curKind = (*ftkpp)->GetTransactionKind();
            if (curKind == txnKind)
            {
                return *ftkpp;
            }
        }

        return NULL;
    }
    // 0x83273378
    void EncodeLobbyIdGameIdInTransaction(Transaction *txn, int lid, int gid)
    {
        txn->AddInt("LID", lid);
        txn->AddInt("GID", gid);
    }
    // 0x832733D0
    void EncodeGameTypeInTransaction(Transaction *txn, TheaterGameType type)
    {
        switch (type)
        {
            case THEATER_GAME_TYPE_GAME:
                txn->AddString("TYPE", "G");
                break;
            case THEATER_GAME_TYPE_PLAYGROUP:
                txn->AddString("TYPE", "P");
                break;
            default:
                FESL_VERIFY(false && "Bad Game Type.");
                break;
        }
    }
};

bool TheaterServiceImpl::mInitialized;  // whether the transaction kinds are initialized (Init, once for all instances)

/// Reader of a GameReclaim notice (the lobby and game ids only).
class TheaterGameReclaimResult : public TheaterGameResult
{
public:
    TheaterGameReclaimResult(Transaction *ft);
};
/// Makes the Theater service.
// 0x8323C098
Service *CreateTheaterService(ServiceHubImpl *shi)
{
    return static_cast<TheaterService *>(new TheaterServiceImpl(shi));
}

// 0x8323C108
TheaterService::~TheaterService()
{
}
// 0x8323C140
TheaterCreateGameResult::TheaterCreateGameResult(Transaction *ft) : TheaterGameResult(ft)
{
    mMaxPlayers = ft->GetInt("MAX-PLAYERS", 0);
    ft->GetString("SECRET", mSecret, sizeof(mSecret));

    char guid[37];
    ft->GetString("UGID", guid, sizeof(guid));
    mPersistentId.SetGuid(guid);

    char joinStr[10];
    ft->GetString("JOIN", joinStr, sizeof(joinStr));
    switch (joinStr[0])
    {
        case 'O':
        {
            mJoinMode = THEATER_JOIN_OPEN;
            break;
        }
        case 'W':
        {
            mJoinMode = THEATER_JOIN_WAIT;
            break;
        }
        case 'C':
        {
            mJoinMode = THEATER_JOIN_CLOSED;
            break;
        }
        default:
        {
            mJoinMode = THEATER_JOIN_OPEN;
            break;
        }
    }


    ft->GetString("EKEY", mEKEY, sizeof(mEKEY));
}

// 0x8323C2C0
TheaterGameResult::TheaterGameResult(Transaction *ft)
{
    mTransaction = ft;
    mLobbyId = ft->GetInt("LID", 0);
    mGameId = ft->GetInt("GID", 0);
}
/// versions, platform (an Xbox host's address is its XUID) and join mode; game attributes are "B-U-" keys.
// 0x8323C338
TheaterGetGameDataResult::TheaterGetGameDataResult(Transaction *ft) : TheaterGameResult(ft)
{
    mTransaction = ft;
    mAttributeMap.Set(ft, "B-U-", "");

    mTransaction->GetString("N", mName, sizeof(mName));

    mGameType = THEATER_GAME_TYPE_GAME;
    char gameType[32];
    if (mTransaction->GetString("TYPE", gameType, sizeof(gameType)))
    {
        if (strcmp(gameType, "P") == 0)
        {
            mGameType = THEATER_GAME_TYPE_PLAYGROUP;
        }
    }


    mTransaction->GetString("I", mAddr, sizeof(mAddr));
    mPort = mTransaction->GetInt("P", 0);
    mIsPasswordRequired = mTransaction->GetBool("PW", false);

    // Capacities and counts: "MP"/"AP" are the participants, the observers are game attributes.


    mPlayerTypeCapacity[GAME_PLAYER_TYPE_PARTICIPANT] = mTransaction->GetUInt("MP", 0);
    mPlayerTypeCount[GAME_PLAYER_TYPE_PARTICIPANT] = mTransaction->GetUInt("AP", 0);

    mPlayerTypeCapacity[GAME_PLAYER_TYPE_OBSERVER] = mTransaction->GetUInt("B-maxObservers", 0);
    mPlayerTypeCount[GAME_PLAYER_TYPE_OBSERVER] = mTransaction->GetUInt("B-numObservers", 0);

    mJoiningPlayers = mTransaction->GetUInt("JP", 0);
    mQueuedPlayers = mTransaction->GetUInt("QP", 0);
    mTransaction->GetString("HN", mHostPlayerName, sizeof(mHostPlayerName));
    mHostPlayerUserId = mTransaction->GetInt64("HU", 0);
    mTransaction->GetString("V", mVersion, sizeof(mVersion));
    mTransaction->GetString("B-version", mGameProtocolVersion, sizeof(mGameProtocolVersion));
    mIsFavorite = mTransaction->GetBool("F", false);
    mFavPlayerCount = mTransaction->GetInt("NF", 0);

    ft->GetString("PL", mPlatform, sizeof(mPlatform));
    if (strcmp(mPlatform, "XBOX") == 0)
    {
        Utilities::StringCopy(mXuid, sizeof(mXuid), mAddr);
    }
    else
    {
        mXuid[0] = '\0';
    }

    char joinStr[10];
    ft->GetString("J", joinStr, sizeof(joinStr));
    switch (joinStr[0])
    {
        case 'O':
        {
            mJoinMode = THEATER_JOIN_OPEN;
            break;
        }
        case 'W':
        {
            mJoinMode = THEATER_JOIN_WAIT;
            break;
        }
        case 'C':
        {
            mJoinMode = THEATER_JOIN_CLOSED;
            break;
        }
        default:
        {
            mJoinMode = THEATER_JOIN_OPEN;
            break;
        }
    }
}

/// The host's XUID (an Xbox host), else NULL.
// 0x8323C720
const char *TheaterGetGameDataResult::GetXuid() const
{
    if (mXuid[0] == '\0') return NULL;
    return mXuid;
}

// 0x8323C768
TheaterGameDetailsResult::TheaterGameDetailsResult(Transaction *ft) : TheaterGameResult(ft)
{
    mTransaction = ft;

    char guid[37];
    ft->GetString("UGID", guid, sizeof(guid));
    mPersistentId.SetGuid(guid);
    mDetailedAttributeMap.Set(ft, "D-", "");
}
// 0x8323C848
TheaterPlayerDataResult::TheaterPlayerDataResult(Transaction *ft) : TheaterGameResult(ft)
{
    mTransaction = ft;
    mPlayerId = mTransaction->GetInt("PID", 0);
    mTransaction->GetString("NAME", mName, sizeof(mName));
    mUserId = mTransaction->GetInt64("UID", 0);
    mPlayerAttributeMap.Set(ft, "P-", "");
}
// 0x8323C920
TheaterEnterGameResult::TheaterEnterGameResult(Transaction *ft) : TheaterGameResult(ft)
{
    // Why the entry was refused: a letter, or the title's own reason as a number.
    char reason[256];
    reason[0] = '\0';
    ft->GetString("REASON", reason, sizeof(reason));
    switch (reason[0])
    {
        case 'f':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_FULL;
            break;
        }
        case 'r':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_RESERVED;
            break;
        }
        case 'c':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_CLOSED;
            break;
        }
        case 't':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_TIMEOUT;
            break;
        }
        case 'w':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_WAIT;
            break;
        }
        case 'q':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_QUEUE_FULL;
            break;
        }
        case 'h':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_QUEUE_HOST_DENIED;
            break;
        }
        default:
        {
            sscanf(reason, "%d", &mReason);
            break;
        }
    }

    mQueuePos = ft->GetInt("QPOS", 0);
    mQueueLen = ft->GetInt("QLEN", 0);
}
/// its play group and the player type.
// 0x8323CB08
TheaterEnterGameHostRequestResult::TheaterEnterGameHostRequestResult(Transaction *ft) : TheaterGameResult(ft)
{
    mTransaction = ft;
    ft->GetString("NAME", mName, sizeof(mName));
    mUserId = ft->GetInt64("UID", 0);

    mPlayerId = ft->GetInt("PID", 0);
    ft->GetString("TICKET", mTicket, sizeof(mTicket));

    mAddress = NULL;

    // Xbox 360: the player's XNADDR and port.
    XNADDR xnaddr;
    int port = ft->GetInt("PORT", 0);
    if (ft->GetBase64Content("R-XNADDR", &xnaddr, sizeof(xnaddr)))
    {
        mAddress = CreateXnaddrAddress(&xnaddr, (unsigned short)port, NULL);
    }

    // (Other platforms' code.)

















    mXUID = ft->GetUInt64("XUID", 0);





    mRequestAttributes.Set(ft, "R-U-", "");

    // The user who asked to enter.
    mEntryXUID = ft->GetUInt64("R-XUID", 0);
    mEntryUserId = ft->GetInt64("R-UID", 0);
    mEntryUsername[0] = '\0';
    ft->GetString("R-USER", mEntryUsername, sizeof(mEntryUsername));

    mGroupSize = ft->GetInt("GROUP.[]", 0);

    mPlayGroupRef = ft->GetInt64("R-GROUPID", 0);

    // "P" participant, "O" observer.
    char playerTypeString[2];
    ft->GetString("PTYPE", playerTypeString, sizeof(playerTypeString));
    switch (playerTypeString[0])
    {
        case 'P':
            mPlayerType = GAME_PLAYER_TYPE_PARTICIPANT;
            break;

        case 'O':
            mPlayerType = GAME_PLAYER_TYPE_OBSERVER;
            break;

        default:
            FESL_ASSERT(false && "Unknown PTYPE value; using Participant.");
            mPlayerType = GAME_PLAYER_TYPE_PARTICIPANT;
            break;
    }
}
// 0x8323CDF0
TheaterEnterGameHostRequestResult::~TheaterEnterGameHostRequestResult()
{
    if (mAddress != NULL)
    {
        delete mAddress;
        mAddress = NULL;
    }
}
// 0x8323CE98
__int64 TheaterEnterGameHostRequestResult::GetGroupUserIdByIndex(int index) const
{
    char label[256];
    sprintf(label, "GROUP.%i", index);

    return mTransaction->GetInt64(label, 0);
}
// 0x8323CF20
TheaterEnterGameNoticeResult::TheaterEnterGameNoticeResult(Transaction *ft) : TheaterGameAddressResult(ft)
{
    mPlayerId = ft->GetInt("PID", 0);
    ft->GetString("TICKET", mTicket, sizeof(mTicket));

    char guid[37];
    ft->GetString("UGID", guid, sizeof(guid));
    mPersistentId.SetGuid(guid);

    // The game's encryption key.

    ft->GetString("EKEY", mEKEY, sizeof(mEKEY));

    char reason[256];
    reason[0] = '\0';
    ft->GetString("REASON", reason, sizeof(reason));
    switch (reason[0])
    {
        case 'f':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_FULL;
            break;
        }
        case 'r':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_RESERVED;
            break;
        }
        case 'c':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_CLOSED;
            break;
        }
        case 't':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_TIMEOUT;
            break;
        }
        case 'q':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_QUEUE_FULL;
            break;
        }
        case 'h':
        {
            mReason = GAMEMANAGER_ENTRY_FAILURE_QUEUE_HOST_DENIED;
            break;
        }
        default:
        {
            sscanf(reason, "%d", &mReason);
            break;
        }
    }
}
// 0x8323D148
TheaterHostTransferStartNoticeResult::TheaterHostTransferStartNoticeResult(Transaction *ft) : TheaterGameResult(ft)
{
    mNewHostPlayerId = ft->GetInt("HPID", 0);

    mSecret[0] = '\0';
    ft->GetString("SECRET", mSecret, sizeof(mSecret));

    char guid[37];
    guid[0] = '\0';
    ft->GetString("UGID", guid, sizeof(guid));
    mPersistentId.SetGuid(guid);
}
// 0x8323D238
TheaterGameAddressResult::TheaterGameAddressResult(Transaction *ft) : TheaterGameResult(ft)
{
    mHostUserId = ft->GetInt64("HUID", 0);
    ft->GetString("I", mAddr, sizeof(mAddr));
    ft->GetString("PL", mPlatform, sizeof(mPlatform));

    mPort = ft->GetInt("P", 0);
    mXuid[0] = '\0';

    // The platform name in lower case.
    for (char *p = mPlatform; *p != '\0'; p++)
        *p = tolower(*p);

    if (strcmp(mPlatform, "xbox") == 0)
    {
        // The address is the host's XUID.
        strncpy(mXuid, mAddr, sizeof(mXuid));
        mInternalAddr[0] = '\0';
        mInternalPort = 0;
    }
    else if (strcmp(mPlatform, "xbox360") == 0)
    {
        // The "I" field is the game's session id.

        __int64 num = ft->GetInt64("I", 0);
        memcpy(&mXb360SessionId, &num, sizeof(mXb360SessionId));

    } else
    {

        ft->GetString("INT-IP", mInternalAddr, sizeof(mInternalAddr));
        mInternalPort = ft->GetInt("INT-PORT", 0);
    }

    // The address object for the platform.
    mAddress = NULL;

    if (strcmp(GetPlatform(), "xbox") == 0)
    {
        mAddress = CreateXuidAddress(mXuid, GetPort(), NULL);
    }
    else if (strcmp(GetPlatform(), "xbox360") == 0)
    {
        XNADDR hostAddr;

        if (ft->GetBase64Content("XNADDR", &hostAddr, sizeof(hostAddr)))
        {
            mAddress = CreateXnaddrAddress(&hostAddr, GetPort(), NULL);
        }
        else
        {
            mAddress = CreateXb360SessionAddress(GetXb360SessionId(), GetPort(), NULL);
        }
    }
    else if (strcmp(GetPlatform(), "ea") == 0)
    {
        mAddress = CreateSIDAddress(GetIP(), GetPort(), NULL);
    }
    else if (strcmp(GetPlatform(), "xlsp") == 0)
    {
        mAddress = CreateXLSPAddress(GetIP(), GetPort(), NULL);
    }
    else
    {
        // An address pair: the internal address is tried first.

        mAddress = CreateInternetAddressPair(GetInternalIP(), GetInternalPort(), GetIP(), GetPort(), NULL);
    }
}

TheaterGameAddressResult::~TheaterGameAddressResult()  // 0x8323D610
{
    if (mAddress != NULL)
    {
        delete mAddress;
        mAddress = NULL;
    }
}
/// Xbox 360 LAN games: the session's key id and key.
// 0x8323D6C0
void TheaterGameAddressResult::GetXb360LANSessionInfo(XNKID *kid, XNKEY *key)
{
    mTransaction->GetBase64Content("XNKID", kid, sizeof(XNKID));
    mTransaction->GetBase64Content("XNKEY", key, sizeof(XNKEY));
}



// 0x8323D720
TheaterRemovePlayerResult::TheaterRemovePlayerResult(Transaction *ft) : TheaterGameResult(ft)
{
    mPlayerId = ft->GetInt("PID", 0);
}
/// Reads a GameReset notice: the game attributes ("B-U-"), the reset ticket, the game size and the reserved user ids
/// ("RESERVE-IDS", joined by ',').
// 0x8323D778
TheaterGameResetResult::TheaterGameResetResult(Transaction *ft) : TheaterGameResult(ft), mReservationCount(0), mReservations(NULL), mMaxPlayers(0)
{
    AllocNamePusher tempMemPusher("TheaterGameResetResult::TheaterGameResetResult");

    mAttributeMap.Set(ft, "B-U-", "");
    mResetTicket[0] = '\0';
    mTransaction->GetString("RT", mResetTicket, sizeof(mResetTicket));

    mMaxPlayers = mTransaction->GetUInt("B-maxGameSize", 0);
    FESL_VERIFY(mMaxPlayers > 0);

    // The reserved ids (the transaction's size bounds the string).
    unsigned int bufSize = ft->GetSize();
    char *buf = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE);
    mTransaction->GetString("RESERVE-IDS", buf, bufSize);

    unsigned int bufLen = strlen(buf);
    if (bufLen > 0)
    {
        unsigned int i;
        mReservationCount = 1;

        for (i = 0; i < bufLen; i++)
        {
            if (buf[i] == ',')
                mReservationCount++;
        }

        __int64 userId;
        mReservations = (__int64 *)AllocatorImpl::InternalInstance()->Alloc(mReservationCount * sizeof(__int64), ALLOCATION_TYPE_DEFAULT);



        i = 0;
        char *token = strtok(buf, ",");
        while (token != NULL)
        {
            sscanf(token, "%I64d", &userId);
            mReservations[i++] = userId;
            token = strtok(NULL, ",");
        }
    }

    AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x8323DAA0
TheaterGameResetResult::~TheaterGameResetResult()
{
    AllocatorImpl::InternalInstance()->Free(mReservations, ALLOCATION_TYPE_DEFAULT);
}

TheaterGameReclaimResult::TheaterGameReclaimResult(Transaction *ft) : TheaterGameResult(ft)  // 0x8323DB08
{
}

// TheaterCreateGameParams




/// The defaults: no lobby (-1), open, host migration in ascending order, no capacity; a 128-entry attribute map.
// 0x8323DB48
TheaterCreateGameParams::TheaterCreateGameParams()
{
    mLobbyRef = -1;
    mVersion[0] = '\0';
    SetReserveHostStatus(false);
    SetGameName(NULL);
    SetPort(0);
    SetPasswordUsed(false);
    SetReserveIds(NULL, 0);
    SetReserveTimeout(0);
    SetSecret(NULL);
    SetSgPort(0);
    SetServiceId(NULL);
    SetXLSPName(NULL);
    SetXLSPPort(0);
    SetResetTicket(NULL);
    SetTheaterJoinMode(THEATER_JOIN_OPEN);
    memset(&mXb360SessionId, 0, sizeof(mXb360SessionId));
    SetHostMigrationEnabled(true);
    SetHostMigrationOrder(GAMEMANAGER_HOST_MIGRATION_ORDER_ASCEND);
    SetQueueLength(0);
    SetCustomQueuing(false);


    for (int i = 0; i < GAME_PLAYER_TYPE_COUNT; i++)
        mPlayerTypeCapacity[i] = 0;


    mAttributeMap = AttributeMap::Create(128, 64, 64);
}
/// Copies every setting through the accessors (the reserved ids and the attribute map are copied).
// 0x8323DCF0
TheaterCreateGameParams &TheaterCreateGameParams::operator=(const TheaterCreateGameParams &other)
{
    SetGameProtocolVersion(other.GetGameProtocolVersion());
    SetLobbyRef(other.GetLobbyRef());
    SetReserveHostStatus(other.GetReserveHostStatus());
    SetGameName(other.GetGameName());
    SetPort(other.GetPort());
    SetPasswordUsed(other.GetPasswordUsed());
    SetReserveIds(other.GetReserveIds(), other.GetReserveCount());
    SetReserveTimeout(other.GetReserveTimeout());
    SetPersistentId(*other.GetPersistentId());
    SetSecret(other.GetSecret());
    SetSgPort(other.GetSgPort());
    SetServiceId(other.GetServiceId());
    SetXLSPName(other.GetXLSPName());
    SetXLSPPort(other.GetXLSPPort());
    SetResetTicket(other.GetResetTicket());
    SetTheaterJoinMode(other.GetTheaterJoinMode());
    SetXb360SessionId(other.GetXb360SessionId());
    SetHostMigrationEnabled(other.IsHostMigrationEnabled());
    SetHostMigrationOrder(other.GetHostMigrationOrder());
    SetQueueLength(other.GetQueueLength());
    SetCustomQueuing(other.IsCustomQueuingEnabled());

    for (int i = 0; i < GAME_PLAYER_TYPE_COUNT; i++)
        mPlayerTypeCapacity[i] = other.mPlayerTypeCapacity[i];

    AttributeMap::Destroy(mAttributeMap);
    mAttributeMap = StringMapAttributeMapBase::Create((StringMapAttributeMapBase *)other.mAttributeMap, false);

    return *this;
}
// 0x8323DF60
TheaterCreateGameParams::~TheaterCreateGameParams()
{
    if (mReserveIds != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mReserveIds, ALLOCATION_TYPE_DEFAULT);
    }

    AttributeMap::Destroy(mAttributeMap);
}

const char *TheaterCreateGameParams::GetGameProtocolVersion() const  // 0x8323DFE8
{
    return mVersion;
}

void TheaterCreateGameParams::SetGameProtocolVersion(const char *version)  // 0x8323E018
{
    Utilities::StringCopy(mVersion, sizeof(mVersion), version);
}


int TheaterCreateGameParams::GetLobbyRef() const  // 0x8323E050
{
    return mLobbyRef;
}

void TheaterCreateGameParams::SetLobbyRef(int lobbyRef)  // 0x8323E080
{
    mLobbyRef = lobbyRef;
}

bool TheaterCreateGameParams::GetReserveHostStatus() const  // 0x8323E0B0
{
    return mReserveHost;
}

void TheaterCreateGameParams::SetReserveHostStatus(bool reserveHost)  // 0x8323E0E0
{
    mReserveHost = reserveHost;
}

const char *TheaterCreateGameParams::GetGameName() const  // 0x8323E110
{
    return mGameName;
}

void TheaterCreateGameParams::SetGameName(const char *gameName)  // 0x8323E140
{
    if (gameName != NULL)
    {
        Utilities::StringCopy(mGameName, sizeof(mGameName), gameName);
    }
    else
    {
        mGameName[0] = '\0';
    }
}

TheaterGameType TheaterCreateGameParams::GetGameType() const  // 0x8323E198
{
    return mGameType;
}


void TheaterCreateGameParams::SetGameType(TheaterGameType type)  // 0x8323E1C8
{
    mGameType = type;
}

int TheaterCreateGameParams::GetPort() const  // 0x8323E1F8
{
    return mPort;
}

void TheaterCreateGameParams::SetPort(int port)  // 0x8323E228
{
    mPort = port;
}
/// The capacity of all player types.
unsigned int TheaterCreateGameParams::GetMaxPlayers() const  // 0x8323E258
{
    unsigned int maxPlayers = 0;
    for (int i = 0; i < GAME_PLAYER_TYPE_COUNT; i++)
        maxPlayers += mPlayerTypeCapacity[i];
    return maxPlayers;
}

unsigned int TheaterCreateGameParams::GetPlayerTypeCapacity(GamePlayerType playerType) const  // 0x8323E2E8
{
    if (playerType < GAME_PLAYER_TYPE_COUNT)
        return mPlayerTypeCapacity[playerType];
    else
        FESL_ASSERT(false && "GAME_PLAYER_TYPE_COUNT can only be used for iterating over the playerType (it's not a valid type itself)!");
    return 0;
}

void TheaterCreateGameParams::SetPlayerTypeCapacity(GamePlayerType playerType, unsigned int capacity)  // 0x8323E398
{
    if (playerType < GAME_PLAYER_TYPE_COUNT)
        mPlayerTypeCapacity[playerType] = capacity;
    else
        FESL_ASSERT(false && "GAME_PLAYER_TYPE_COUNT can only be used for iterating over the playerType (it's not a valid type itself)!");

}
/// Checks the capacities: no more players than the game manager allows, at least one participant.
// 0x8323E440
bool TheaterCreateGameParams::Validate() const
{
    // The game manager's limit.


    unsigned int maxPossiblePlayers = HubSingle::Instance()->GetTitleParameters()->GetGameManagerParams()->GetMaxPossibleGamePlayerCount();
    if (GetMaxPlayers() > maxPossiblePlayers)
    {
        FESL_VERIFY(false && "Error: trying to create a game with MaxPlayesr > GameManagerParameters::GetMaxPossibleGamePlayerCount");
        return false;
    }

    // At least one participant.
    if (mPlayerTypeCapacity[GAME_PLAYER_TYPE_PARTICIPANT] == 0)
    {
        FESL_VERIFY(false && "Error: game must have capacity for 1 or more participants");
        return false;
    }


    return true;
}

bool TheaterCreateGameParams::GetPasswordUsed() const  // 0x8323E5A8
{
    return mPasswordUsed;
}

void TheaterCreateGameParams::SetPasswordUsed(bool passwordUsed)  // 0x8323E5D8
{
    mPasswordUsed = passwordUsed;
}

AttributeMap *TheaterCreateGameParams::GetAttributes()  // 0x8323E608
{
    return mAttributeMap;
}

const AttributeMap *TheaterCreateGameParams::GetAttributes() const  // 0x8323E638
{
    return mAttributeMap;
}

const __int64 *TheaterCreateGameParams::GetReserveIds() const  // 0x8323E668
{
    return mReserveIds;
}

unsigned int TheaterCreateGameParams::GetReserveCount() const  // 0x8323E698
{
    return mReserveIdsSize;
}
// 0x8323E6C8
void TheaterCreateGameParams::SetReserveIds(const __int64 *const reserveIDs, unsigned int reserveCount)
{
    AllocNamePusher tempMemPusher("CreateGameParms::SetReserveIds");

    mReserveIdsSize = reserveCount;

    if (reserveCount != 0)
    {
        if (mReserveIds != NULL)
        {
            AllocatorImpl::InternalInstance()->Free(mReserveIds, ALLOCATION_TYPE_DEFAULT);
        }

        unsigned int arraySize = reserveCount * sizeof(__int64);

        mReserveIds = (__int64 *)AllocatorImpl::InternalInstance()->Alloc(arraySize, ALLOCATION_TYPE_DEFAULT);
        memcpy(mReserveIds, reserveIDs, arraySize);
    }
    else
    {
        mReserveIds = NULL;
    }
}

int TheaterCreateGameParams::GetReserveTimeout() const  // 0x8323E7F8
{
    return mReserveTimeout;
}

void TheaterCreateGameParams::SetReserveTimeout(int reserveTimeout)  // 0x8323E828
{
    mReserveTimeout = reserveTimeout;
}

const Guid *TheaterCreateGameParams::GetPersistentId() const  // 0x8323E858
{
    return &mPersistentId;
}

void TheaterCreateGameParams::SetPersistentId(const Guid &persistentId)  // 0x8323E888
{
    mPersistentId = persistentId;
}

const char *TheaterCreateGameParams::GetSecret() const  // 0x8323E8C0
{
    return mSecret;
}

void TheaterCreateGameParams::SetSecret(const char *secret)  // 0x8323E8F0
{
    if (secret != NULL)
    {
        Utilities::StringCopy(mSecret, sizeof(mSecret), secret);
    }
    else
    {
        mSecret[0] = '\0';
    }
}

int TheaterCreateGameParams::GetSgPort() const  // 0x8323E948
{
    return mSgPort;
}

void TheaterCreateGameParams::SetSgPort(int sgPort)  // 0x8323E978
{
    mSgPort = sgPort;
}

const char *TheaterCreateGameParams::GetServiceId() const  // 0x8323E9A8
{
    return mServiceId;
}

void TheaterCreateGameParams::SetServiceId(const char *serviceId)  // 0x8323E9D8
{
    if (serviceId != NULL)
    {
        Utilities::StringCopy(mServiceId, sizeof(mServiceId), serviceId);
    }
    else
    {
        mServiceId[0] = '\0';
    }
}

const char *TheaterCreateGameParams::GetXLSPName() const  // 0x8323EA30
{
    return mXLSPName;
}

void TheaterCreateGameParams::SetXLSPName(const char *xlspName)  // 0x8323EA60
{
    if (xlspName != NULL)
    {
        Utilities::StringCopy(mXLSPName, sizeof(mXLSPName), xlspName);
    }
    else
    {
        mXLSPName[0] = '\0';
    }
}

int TheaterCreateGameParams::GetXLSPPort() const  // 0x8323EAB8
{
    return mXLSPPort;
}

void TheaterCreateGameParams::SetXLSPPort(int port)  // 0x8323EAE8
{
    mXLSPPort = port;
}

void TheaterCreateGameParams::SetResetTicket(const char *resetTicket)  // 0x8323EB18
{
    if (resetTicket != NULL)
    {
        Utilities::StringCopy(mResetTicket, sizeof(mResetTicket), resetTicket);
    }
    else
    {
        mResetTicket[0] = '\0';
    }
}

const char *TheaterCreateGameParams::GetResetTicket() const  // 0x8323EB70
{
    return mResetTicket;
}

void TheaterCreateGameParams::SetTheaterJoinMode(TheaterJoinMode joinMode)  // 0x8323EBA0
{
    mJoinMode = joinMode;
}

TheaterJoinMode TheaterCreateGameParams::GetTheaterJoinMode() const  // 0x8323EBD0
{
    return mJoinMode;
}

const XNKID *TheaterCreateGameParams::GetXb360SessionId() const  // 0x8323EC00
{
    return &mXb360SessionId;
}

void TheaterCreateGameParams::SetXb360SessionId(const XNKID *id)  // 0x8323EC30
{
    memcpy(&mXb360SessionId, id, sizeof(mXb360SessionId));
}

bool TheaterCreateGameParams::IsHostMigrationEnabled() const  // 0x8323EC68
{
    return mHostMigrationEnabled;
}

void TheaterCreateGameParams::SetHostMigrationEnabled(bool enabled)  // 0x8323EC98
{
    mHostMigrationEnabled = enabled;
}

void TheaterCreateGameParams::SetHostMigrationOrder(GameManagerHostMigrationOrder order)  // 0x8323ECC8
{
    mHostMigrationOrder = order;
}

GameManagerHostMigrationOrder TheaterCreateGameParams::GetHostMigrationOrder() const  // 0x8323ECF8
{
    return mHostMigrationOrder;
}

unsigned int TheaterCreateGameParams::GetQueueLength() const  // 0x8323ED28
{
    return mQueueLength;
}

void TheaterCreateGameParams::SetQueueLength(unsigned int length)  // 0x8323ED58
{
    mQueueLength = length;
}

bool TheaterCreateGameParams::IsCustomQueuingEnabled() const  // 0x8323ED88
{
    return mEnableCustomQueuing;
}

void TheaterCreateGameParams::SetCustomQueuing(bool enable)  // 0x8323EDB8
{
    mEnableCustomQueuing = enable;
}

/// Reads a QueueEnter notice: the queued player, its play group ("GROUP": user ids joined by ',') and the request
/// attributes ("R-U-").
// 0x8323EDE8
TheaterQueueEnterResult::TheaterQueueEnterResult(Transaction *ft)
{
    mLID = ft->GetInt("LID", 0);
    mGID = ft->GetInt("GID", 0);
    mPID = ft->GetInt("PID", 0);
    mUID = ft->GetInt64("UID", 0);
    ft->GetString("NAME", mName, sizeof(mName));

    mPlayGroupRef = ft->GetInt64("R-GROUPID", 0);

    mGroupUIDCount = 0;
    mGroupUIDs = NULL;

    mRequestAttributes.Set(ft, "R-U-", "");

    // The group's user ids.
    int iBufSize = ft->GetStringLength("GROUP");

    if (iBufSize > 0)
    {
        unsigned int bufSize = iBufSize + 1;
        char *buf = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE);
        ft->GetString("GROUP", buf, bufSize);

        unsigned int i;
        for (i = 0; i < bufSize; i++)
        {
            if (buf[i] == ',')
                mGroupUIDCount++;
        }
        mGroupUIDCount++;

        mGroupUIDs = (__int64 *)AllocatorImpl::InternalInstance()->Alloc(mGroupUIDCount * sizeof(__int64), ALLOCATION_TYPE_DEFAULT);

        char *uidtok = strtok(buf, ",");

        for (i = 0; i < mGroupUIDCount; i++)
        {
            FESL_VERIFY(uidtok != NULL);
            mGroupUIDs[i] = atoi(uidtok);
            uidtok = strtok(NULL, ",");
        }
        AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
    }
}
// 0x8323F128
TheaterQueueEnterResult::~TheaterQueueEnterResult()
{
    if (mGroupUIDs != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mGroupUIDs, ALLOCATION_TYPE_DEFAULT);
    }
}
/// reservation was cancelled ("CANCEL", joined by ';').
// 0x8323F1A0
TheaterReservationNotifyResult::TheaterReservationNotifyResult(Transaction *ft)
{
    mLID = ft->GetInt("LID", 0);
    mGID = ft->GetInt("GID", 0);
    mReservations = NULL;
    mReservationCount = 0;

    // The reservations.
    int iBufSize = ft->GetStringLength("RESERVE");

    if (iBufSize > 0)
    {
        unsigned int bufSize = iBufSize + 1;
        char *buf = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE);
        ft->GetString("RESERVE", buf, bufSize);

        unsigned int i;
        for (i = 0; i < bufSize; i++)
        {
            if (buf[i] == ',')
                mReservationCount++;
        }
        mReservationCount++;

        mReservations = (int *)AllocatorImpl::InternalInstance()->Alloc(mReservationCount * sizeof(int), ALLOCATION_TYPE_DEFAULT);

        char *resvtok = strtok(buf, ",");

        for (i = 0; i < mReservationCount; i++)
        {
            FESL_VERIFY(resvtok != NULL);
            mReservations[i] = atoi(resvtok);
            resvtok = strtok(NULL, ",");
        }
        AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
    }
    // The cancelled reservations.
    mCancelledReservations = NULL;
    mCancelledReservationCount = 0;


    iBufSize = ft->GetStringLength("CANCEL");

    if (iBufSize > 0)
    {
        unsigned int bufSize = iBufSize + 1;
        char *buf = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE);
        ft->GetString("CANCEL", buf, bufSize);

        unsigned int i;
        for (i = 0; i < bufSize; i++)
        {
            if (buf[i] == ';')
                mCancelledReservationCount++;
        }
        mCancelledReservationCount++;

        mCancelledReservations = (int *)AllocatorImpl::InternalInstance()->Alloc(mCancelledReservationCount * sizeof(int), ALLOCATION_TYPE_DEFAULT);

        char *resvtok = strtok(buf, ";");

        for (i = 0; i < mCancelledReservationCount; i++)
        {
            FESL_VERIFY(resvtok != NULL);
            mCancelledReservations[i] = atoi(resvtok);
            resvtok = strtok(NULL, ";");
        }
        AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
    }

    mft = ft;
}
// 0x8323F660
TheaterReservationNotifyResult::~TheaterReservationNotifyResult()
{
    if (mCancelledReservations != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mCancelledReservations, ALLOCATION_TYPE_DEFAULT);
    }

    if (mReservations != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mReservations, ALLOCATION_TYPE_DEFAULT);
    }
}
/// Reads a ReservationCancelled notice: the player ids whose reservation was cancelled ("CANCEL", joined by ';').
// 0x8323F708
TheaterReservationCancelledResult::TheaterReservationCancelledResult(Transaction *ft)
{
    mLID = ft->GetInt("LID", 0);
    mGID = ft->GetInt("GID", 0);
    mReservations = NULL;
    mReservationCount = 0;


    int iBufSize = ft->GetStringLength("CANCEL");

    if (iBufSize > 0)
    {
        unsigned int bufSize = iBufSize + 1;
        char *buf = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE);
        ft->GetString("CANCEL", buf, bufSize);

        unsigned int i;
        for (i = 0; i < bufSize; i++)
        {
            if (buf[i] == ';')
                mReservationCount++;
        }
        mReservationCount++;

        mReservations = (int *)AllocatorImpl::InternalInstance()->Alloc(mReservationCount * sizeof(int), ALLOCATION_TYPE_DEFAULT);

        char *resvtok = strtok(buf, ";");

        for (i = 0; i < mReservationCount; i++)
        {
            FESL_VERIFY(resvtok != NULL);
            mReservations[i] = atoi(resvtok);
            resvtok = strtok(NULL, ";");
        }
        AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TEMPORARY_USE);
    }

    mft = ft;
}
// 0x8323F9B8
TheaterReservationCancelledResult::~TheaterReservationCancelledResult()
{
    if (mReservations != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mReservations, ALLOCATION_TYPE_DEFAULT);
    }
}

} // namespace Fesl
