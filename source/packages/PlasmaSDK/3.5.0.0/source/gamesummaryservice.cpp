// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameSummaryServiceImpl: the Fesl game summary service ("gsum": report a game's summary, teams, players,
/// events, data, stats and achievements; query game history, summaries, player and team info, events and data), the
/// report headers (game, team, player, event, data) and the readers of its replies.

#include "fesl/date.h"
#include "fesl/debug.h"
#include "fesl/feslstats.h"
#include "fesl/gamesummaryservice.h"
#include "fesl/owner.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/util.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

// The service's name in its transaction kinds.
const char *GAME_SUMMARY_SERVICE_NAME = "gsum";

// The player attribute AddPlayerInfo adds with the player's finish time (UpdateData reads it back).
const char *GAME_SUMMARY_PLAYERINFO_FINISH_TIME_ATTR = "finishTime";

// The service's transactions; GameSummaryServiceImpl::Init names them.
TransactionKind GAME_SUMMARY_TXN_GET_SESSION_ID;
// Reporting a game.
TransactionKind GAME_SUMMARY_TXN_START_REPORT;
TransactionKind GAME_SUMMARY_TXN_ADD_GAME_SUMMARY;
TransactionKind GAME_SUMMARY_TXN_ADD_TEAM_INFO;
TransactionKind GAME_SUMMARY_TXN_ADD_PLAYER_INFO;
TransactionKind GAME_SUMMARY_TXN_ADD_GAME_EVENT;
TransactionKind GAME_SUMMARY_TXN_ADD_GAME_DATA;
TransactionKind GAME_SUMMARY_TXN_ADD_STATS;
TransactionKind GAME_SUMMARY_TXN_ADD_ACHIEVEMENTS;
TransactionKind GAME_SUMMARY_TXN_END_REPORT;
// Queries and the status notification.
TransactionKind GAME_SUMMARY_TXN_GET_GAME_HISTORY;
TransactionKind GAME_SUMMARY_TXN_GET_GAME_SUMMARY;
TransactionKind GAME_SUMMARY_TXN_GET_PLAYER_INFO;
TransactionKind GAME_SUMMARY_TXN_GET_TEAM_INFO;
TransactionKind GAME_SUMMARY_TXN_GET_GAME_DATA;
TransactionKind GAME_SUMMARY_TXN_GET_GAME_EVENTS;
TransactionKind GAME_SUMMARY_TXN_STATUS_NOTIFICATION;

// The service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gFeslGameSummaryServiceTxnKinds[18] =
{
    &GAME_SUMMARY_TXN_GET_SESSION_ID,
    &GAME_SUMMARY_TXN_START_REPORT,
    &GAME_SUMMARY_TXN_ADD_GAME_SUMMARY,
    &GAME_SUMMARY_TXN_ADD_TEAM_INFO,
    &GAME_SUMMARY_TXN_ADD_PLAYER_INFO,
    &GAME_SUMMARY_TXN_ADD_GAME_EVENT,
    &GAME_SUMMARY_TXN_ADD_GAME_DATA,
    &GAME_SUMMARY_TXN_ADD_STATS,
    &GAME_SUMMARY_TXN_ADD_ACHIEVEMENTS,
    &GAME_SUMMARY_TXN_END_REPORT,
    &GAME_SUMMARY_TXN_GET_GAME_HISTORY,
    &GAME_SUMMARY_TXN_GET_GAME_SUMMARY,
    &GAME_SUMMARY_TXN_GET_PLAYER_INFO,
    &GAME_SUMMARY_TXN_GET_TEAM_INFO,
    &GAME_SUMMARY_TXN_GET_GAME_DATA,
    &GAME_SUMMARY_TXN_GET_GAME_EVENTS,
    &GAME_SUMMARY_TXN_STATUS_NOTIFICATION
};





/// Implementation of GameSummaryService (12 bytes; used through the interface, only GetAttributeByName is public). A game
/// is reported with GetSessionId, StartReport, AddGameSummary, AddTeamInfo, AddPlayerInfo, AddGameEvents, AddGameData,
/// AddStats, AddAchievements and EndReport; GetGameHistory, GetGameSummary, GetPlayerInfo, GetTeamInfo, GetGameEvents
/// and GetGameData query it back. Each one fills a Transaction (InitTxn names it, AddAttributes writes attribute lists).
class GameSummaryServiceImpl : private GameSummaryService, private ServiceImpl
{
    friend Service *CreateGameSummaryService(ServiceHubImpl *shi);
    static bool mInitialized;





    /// Creates the service and initializes its transaction kinds.
    // 0x83261E88
    GameSummaryServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x83261EF8
    void Init() const
    {
        if (!mInitialized)
        {
            GAME_SUMMARY_TXN_GET_SESSION_ID.Init(GAME_SUMMARY_SERVICE_NAME, "GetSessionId");

            GAME_SUMMARY_TXN_START_REPORT.Init(GAME_SUMMARY_SERVICE_NAME, "StartReport");
            GAME_SUMMARY_TXN_ADD_GAME_SUMMARY.Init(GAME_SUMMARY_SERVICE_NAME, "AddGameSummary");
            GAME_SUMMARY_TXN_ADD_TEAM_INFO.Init(GAME_SUMMARY_SERVICE_NAME, "AddTeamInfo");
            GAME_SUMMARY_TXN_ADD_PLAYER_INFO.Init(GAME_SUMMARY_SERVICE_NAME, "AddPlayerInfo");
            GAME_SUMMARY_TXN_ADD_GAME_EVENT.Init(GAME_SUMMARY_SERVICE_NAME, "AddGameEvents");
            GAME_SUMMARY_TXN_ADD_GAME_DATA.Init(GAME_SUMMARY_SERVICE_NAME, "AddGameData");
            GAME_SUMMARY_TXN_ADD_STATS.Init(GAME_SUMMARY_SERVICE_NAME, "AddStats");
            GAME_SUMMARY_TXN_ADD_ACHIEVEMENTS.Init(GAME_SUMMARY_SERVICE_NAME, "AddAchievements");
            GAME_SUMMARY_TXN_END_REPORT.Init(GAME_SUMMARY_SERVICE_NAME, "EndReport");

            GAME_SUMMARY_TXN_GET_GAME_HISTORY.Init(GAME_SUMMARY_SERVICE_NAME, "GetGameHistory");
            GAME_SUMMARY_TXN_GET_GAME_SUMMARY.Init(GAME_SUMMARY_SERVICE_NAME, "GetGameSummary");
            GAME_SUMMARY_TXN_GET_PLAYER_INFO.Init(GAME_SUMMARY_SERVICE_NAME, "GetPlayerInfo");
            GAME_SUMMARY_TXN_GET_TEAM_INFO.Init(GAME_SUMMARY_SERVICE_NAME, "GetTeamInfo");
            GAME_SUMMARY_TXN_GET_GAME_DATA.Init(GAME_SUMMARY_SERVICE_NAME, "GetGameData");
            GAME_SUMMARY_TXN_GET_GAME_EVENTS.Init(GAME_SUMMARY_SERVICE_NAME, "GetGameEvents");
            GAME_SUMMARY_TXN_STATUS_NOTIFICATION.Init(GAME_SUMMARY_SERVICE_NAME, "GameSummaryUpdateState");

            mInitialized = true;
        }
    }
    // 0x832621B8
    void InitTxn(Transaction *ft, const char *txnType) const
    {
        ft->Clear();
        ft->SetKind('gsum');
        ft->AddString("TXN", txnType);
    }
    // 0x83262160
    virtual void GetSessionId(Transaction *ft, int numReporters)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_GET_SESSION_ID.GetTransactionName());
        ft->AddInt("numberOfReporters", numReporters);
    }





    /// Starts the report of a session.
    // 0x83262210
    virtual void StartReport(Transaction *ft, const Guid *sessionId, GameSummaryReportType type)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_START_REPORT.GetTransactionName());
        ft->AddString("sessionId", sessionId->GetGuid());
        ft->AddInt("type", type);
    }


    /// Reports the game: ranked/clan flags, durations, venue, mode and attributes (one round).
    // 0x83262288
    virtual void AddGameSummary(Transaction *ft, const Guid *sessionId, const GameSummaryHeader *gameSummary, const GameSummaryAttributes *attrs)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_ADD_GAME_SUMMARY.GetTransactionName());
        ft->AddString("sessionId", sessionId->GetGuid());
        ft->AddBool("ranked", gameSummary->IsRankedGame());
        ft->AddBool("clan", gameSummary->IsClubMatch());
        ft->AddInt("rounds", 1);
        ft->AddInt("secondsPerRound", gameSummary->GetPlannedDuration());
        ft->AddInt("gameDuration", gameSummary->GetActualDuration());
        ft->AddString("venueId", gameSummary->GetMap());
        ft->AddString("gameMode", gameSummary->GetGameMode());

        AddAttributes(ft, "attributes", attrs->GetAttributes(), attrs->GetAttributeCount(), NULL, 0);
    }


    /// Reports one team: name, player count, score, position and attributes.
    // 0x83262570
    virtual void AddTeamInfo(Transaction *ft, const Guid *sessionId, const GameSummaryTeamHeader *teamInfo, const GameSummaryAttributes *attrs)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_ADD_TEAM_INFO.GetTransactionName());

        ft->AddString("sessionId", sessionId->GetGuid());
        ft->AddString("teamId", teamInfo->GetTeamName());
        ft->AddInt("numPlayers", teamInfo->GetNumPlayers());
        ft->AddInt("score", teamInfo->GetTeamScore());
        ft->AddInt("teamPosition", teamInfo->GetTeamPostion());

        AddAttributes(ft, "attributes", attrs->GetAttributes(), attrs->GetAttributeCount(), NULL, 0);
    }


    /// Reports one player; the finish time goes along as the SDK attribute finishTime.
    // 0x83262748
    virtual void AddPlayerInfo(Transaction *ft, const Guid *sessionId, const GameSummaryPlayerHeader *playerInfo, const GameSummaryAttributes *attrs)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_ADD_PLAYER_INFO.GetTransactionName());

        ft->AddString("sessionId", sessionId->GetGuid());
        ft->AddInt64("userId", playerInfo->GetUserId());
        ft->AddString("teamId", playerInfo->GetTeamName());
        ft->AddInt64("clanId", playerInfo->GetClubId());
        ft->AddBool("host", playerInfo->WasUserHost());
        ft->AddBool("playNow", playerInfo->JoinedViaPlayNow());
        ft->AddBool("invite", playerInfo->WasPlayerInvited());
        ft->AddInt("playerPosition", playerInfo->GetPlayerPosition());
        ft->AddInt("disconnectPoint", 0);
        ft->AddInt("score", playerInfo->GetPlayerScore());
        ft->AddInt("timePlayed", playerInfo->GetFinishTime() - playerInfo->GetStartTime());
        ft->AddString("outcome", playerInfo->GetOutcome());

        const int NUM_SDK_ATTRS = 1;
        const char *SDK_ATTRS[NUM_SDK_ATTRS] = { GAME_SUMMARY_PLAYERINFO_FINISH_TIME_ATTR };
        NameValuePair<const char *> sdkAttr[NUM_SDK_ATTRS];
        char buf[32];

        // The SDK's own attributes go first.
        sprintf(buf, "%u", playerInfo->GetFinishTime());
        sdkAttr[0].SetName(SDK_ATTRS[0]);
        sdkAttr[0].SetValue(buf);

        AddAttributes(ft, "attributes", attrs->GetAttributes(), attrs->GetAttributeCount(), sdkAttr, NUM_SDK_ATTRS);
    }



    /// Reports numEvents game events (user, type, time, attributes; attrs[i] belongs to events[i]).
    // 0x83262B68
    virtual void AddGameEvents(Transaction *ft, const Guid *sessionId, GameSummaryEventHeader events[], const GameSummaryAttributes attrs[], unsigned int numEvents)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_ADD_GAME_EVENT.GetTransactionName());

        ft->AddString("sessionId", sessionId->GetGuid());
        ft->AddInt("events.[]", numEvents);

        for (unsigned int i = 0; i < numEvents; ++i)
        {
            char name[64];
            sprintf(name, "events.%d.userId", i);
            ft->AddInt64(name, events[i].GetUserId());

            sprintf(name, "events.%d.eventType", i);
            ft->AddString(name, events[i].GetEventType());

            sprintf(name, "events.%d.eventTime", i);
            ft->AddInt(name, events[i].GetEventTime());

            char attrArray[32];
            sprintf(attrArray, "events.%d.attributes", i);
            AddAttributes(ft, attrArray, attrs[i].GetAttributes(), attrs[i].GetAttributeCount(), NULL, 0);
        }
    }


    /// Reports numDataBuffers data blocks (key, size, base64 content); at least one is required.
    // 0x83262DE0
    virtual void AddGameData(Transaction *ft, const Guid *sessionId, GameSummaryDataHeader dataBuffers[], unsigned int numDataBuffers)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_ADD_GAME_DATA.GetTransactionName());

        FESL_VERIFY(numDataBuffers > 0);
        if (numDataBuffers > 0)
        {
            ft->AddString("sessionId", sessionId->GetGuid());

            ft->AddInt("data.[]", numDataBuffers);

            for (unsigned int i = 0; i < numDataBuffers; ++i)
            {
                char param[32];
                sprintf(param, "data.%d.key", i);
                ft->AddString(param, dataBuffers[i].GetKey());

                sprintf(param, "data.%d.size", i);
                ft->AddInt(param, dataBuffers[i].GetBufferSize());

                sprintf(param, "data.%d.content", i);
                // The content goes base64 encoded.
                ft->AddBase64Content(param, dataBuffers[i].GetBuffer(), dataBuffers[i].GetBufferSize());
            }
        }
    }
    /// Reports stat updates for an owner (user or club).
    // 0x83263070
    virtual void AddStats(Transaction *ft, const Guid *sessionId, const Owner *owner, const SingleStatUpdate stats[], unsigned int numStats)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_ADD_STATS.GetTransactionName());
        ft->AddString("sessionId", sessionId->GetGuid());
        ft->AddInt("ownerType", owner->GetType());
        ft->AddInt64("ownerId", owner->GetId());

        FeslStatsImpl::EncodeSingleStatUpdates(ft, "", stats, numStats);
    }
    /// Reports achievements granted to an owner.
    // 0x83263130
    virtual void AddAchievements(Transaction *ft, const Guid *sessionId, const Owner *owner, const char *achievementIDs[], unsigned int numAchievements)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_ADD_ACHIEVEMENTS.GetTransactionName());
        ft->AddString("sessionId", sessionId->GetGuid());
        ft->AddInt("ownerType", owner->GetType());
        ft->AddInt64("ownerId", owner->GetId());

        ft->AddInt("achievements.[]", numAchievements);

        for (unsigned int i = 0; i < numAchievements; ++i)
        {
            char param[64];
            sprintf(param, "achievements.%d", i);
            ft->AddString(param, achievementIDs[i]);
        }
    }
    // 0x83263270
    virtual void EndReport(Transaction *ft, const Guid *sessionId)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_END_REPORT.GetTransactionName());
        ft->AddString("sessionId", sessionId->GetGuid());
    }












    /// Asks for the history of games, filtered by ranked/clan state, venue, mode, players, teams and attributes;
    /// the reply comes in chunks of 20.
    // 0x832632D0
    virtual void GetGameHistory(Transaction *ft, int maxGames, GameSummaryHistoryFilter includeRanked, GameSummaryHistoryFilter includeClan, const char *map, const char *gameMode, GameSummaryHistoryPlayerFilter players[], unsigned int numPlayers, GameSummaryHistoryTeamFilter teams[], unsigned int numTeams, const NameValuePair<char const *> attributes[], unsigned int numAttributes)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_GET_GAME_HISTORY.GetTransactionName());
        ft->AddInt("maxGames", maxGames);

        const char *noyesany[3] = { "no", "yes", "any" };  // indexed by GameSummaryHistoryFilter
        ft->AddString("ranked", noyesany[includeRanked]);
        ft->AddString("clan", noyesany[includeClan]);

        ft->AddString("venueId", map);
        ft->AddString("gameMode", gameMode);

        ft->AddInt("players.[]", numPlayers);
        for (unsigned int i = 0; i < numPlayers; ++i)
        {
            char param[64];
            sprintf(param, "players.%d.userId", i);
            ft->AddInt64(param, players[i].userId);
            sprintf(param, "players.%d.clubId", i);
            ft->AddInt64(param, players[i].clubId);
        }

        ft->AddInt("teams.[]", numTeams);
        for (unsigned int i = 0; i < numTeams; ++i)
        {
            char param[64];
            sprintf(param, "teams.%d.teamId", i);
            ft->AddString(param, teams[i].teamName);
            sprintf(param, "teams.%d.clubId", i);
            ft->AddInt64(param, teams[i].clubId);
        }

        // The history comes back in chunks of 20 games.
        ft->AddChunkSize(20);

        AddAttributes(ft, "attributes", attributes, numAttributes, NULL, 0);
    }
    // 0x83263570
    virtual void GetGameSummary(Transaction *ft, const Guid *gameId)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_GET_GAME_SUMMARY.GetTransactionName());
        ft->AddString("gameId", gameId->GetGuid());
    }

    // 0x832635D0
    virtual void GetPlayerInfo(Transaction *ft, const Guid *gameId, __int64 userId, bool getStats)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_GET_PLAYER_INFO.GetTransactionName());
        ft->AddString("gameId", gameId->GetGuid());
        ft->AddInt64("userId", userId);
        ft->AddBool("includeStats", getStats);

    }
    // 0x83263660
    virtual void GetTeamInfo(Transaction *ft, const Guid *gameId, const char *teamName)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_GET_TEAM_INFO.GetTransactionName());
        ft->AddString("gameId", gameId->GetGuid());
        ft->AddString("teamId", teamName);
    }
    // 0x832636D8
    virtual void GetGameEvents(Transaction *ft, const Guid *gameId, int chunkSize)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_GET_GAME_EVENTS.GetTransactionName());
        ft->AddString("gameId", gameId->GetGuid());
        ft->AddInt("chunkSize", chunkSize);
    }
    // 0x83263750
    virtual void GetGameData(Transaction *ft, const Guid *gameId, const char *key)
    {
        InitTxn(ft, GAME_SUMMARY_TXN_GET_GAME_DATA.GetTransactionName());
        ft->AddString("gameId", gameId->GetGuid());
        ft->AddString("key", key);
    }


    // 0x832637C8
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }
    // 0x83263810
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind *const *ftkpp = gFeslGameSummaryServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }

    /// Adds <prefix>.[] = numSDKAttrs + numAttrs and <prefix>.N.key/value: the SDK's attributes first, then the
    /// caller's.
    // 0x83263900
    void AddAttributes(Transaction *ft, const char *prefix, const NameValuePair<char const *> attrs[], unsigned int numAttrs, const NameValuePair<char const *> SDKAttrs[], unsigned int numSDKAttrs) const
    {
        FESL_ASSERT(prefix != NULL);
        char param[128];
        unsigned int i;
        sprintf(param, "%s.[]", prefix);

        ft->AddInt(param, numSDKAttrs + numAttrs);

        // The SDK's attributes take the first indices.

        for (i = 0; i < numSDKAttrs; ++i)
        {
            sprintf(param, "%s.%d.key", prefix, i);
            ft->AddString(param, SDKAttrs[i].GetName());

            sprintf(param, "%s.%d.value", prefix, i);
            ft->AddString(param, SDKAttrs[i].GetValue());
        }

        for (i = 0; i < numAttrs; ++i)
        {
            sprintf(param, "%s.%d.key", prefix, i + numSDKAttrs);
            ft->AddString(param, attrs[i].GetName());

            sprintf(param, "%s.%d.value", prefix, i + numSDKAttrs);
            ft->AddString(param, attrs[i].GetValue());
        }
    }

public:
    static bool GetAttributeByName(Transaction *ft, const char *prefix, const char *name, char *valueBuffer, unsigned int valueBufferSize);
};
bool GameSummaryServiceImpl::mInitialized;  // whether Init named the transaction kinds (once for all instances)








/// Creates the game summary service of a service hub.
// 0x8322E4D0
Service *CreateGameSummaryService(ServiceHubImpl *shi)
{
    return static_cast<GameSummaryService *>(new GameSummaryServiceImpl(shi));
}

// 0x8322E540
GameSummaryService::~GameSummaryService()
{
}



// 0x8322E578
GameSummaryHeader::GameSummaryHeader()
{
    SetRankedGameStatus(false);
    SetClubMatchStatus(false);
    SetPlannedDuration(0);
    SetActualDuration(0);
    SetMap("");
    SetGameMode("");
}

// 0x8322E5F8
GameSummaryHeader::GameSummaryHeader(bool isRanked, bool isClubMatch, unsigned int plannedDuration, unsigned int actualDuration, const char *map, const char *mode)
{
    SetRankedGameStatus(isRanked);
    SetClubMatchStatus(isClubMatch);
    SetPlannedDuration(plannedDuration);
    SetActualDuration(actualDuration);
    SetMap(map);
    SetGameMode(mode);
}

// 0x8322E688
void GameSummaryHeader::SetMap(const char *map)
{
    Utilities::StringCopy(mMap, sizeof(mMap), map);
}

// 0x8322E6C0
void GameSummaryHeader::SetGameMode(const char *mode)
{
    Utilities::StringCopy(mMode, sizeof(mMode), mode);
}


// 0x8322E6F8
GameSummaryTeamHeader::GameSummaryTeamHeader()
{
    SetTeamName("");
    SetNumPlayers(0);
    SetTeamScore(0);
    SetTeamPosition(0);
}

// 0x8322E758
GameSummaryTeamHeader::GameSummaryTeamHeader(const char *name, int numPlayers, int score, int position)
{

    SetTeamName(name);
    SetNumPlayers(numPlayers);
    SetTeamScore(score);
    SetTeamPosition(position);
}
// 0x8322E7C8
void GameSummaryTeamHeader::SetTeamName(const char *name)
{
    Utilities::StringCopy(mName, sizeof(mName), name);
}

// 0x8322E800
GameSummaryPlayerHeader::GameSummaryPlayerHeader()
{
    SetUserId(0);
    SetTeamName("");
    SetClubId(0);
    SetWasHostStatus(false);
    SetWasInvitedStatus(false);
    SetJoinedViaPlayNowStatus(false);
    SetPlayerPosition(0);
    SetStartTime(0);
    SetFinishTime(0);
    SetPlayerScore(0);
    SetOutcome("");

}





// 0x8322E8B8
GameSummaryPlayerHeader::GameSummaryPlayerHeader(__int64 id, const char *teamName, __int64 clubId, bool wasHost, bool wasInvited, bool playNow, int position, unsigned int startTime, unsigned int finishTime, int score, const char *outcome)
{
    SetUserId(id);
    SetTeamName(teamName);
    SetClubId(clubId);
    SetWasHostStatus(wasHost);
    SetWasInvitedStatus(wasInvited);
    SetJoinedViaPlayNowStatus(playNow);
    SetPlayerPosition(position);
    SetStartTime(startTime);
    SetFinishTime(finishTime);
    SetPlayerScore(score);
    SetOutcome(outcome);
}
// 0x8322E988
void GameSummaryPlayerHeader::SetTeamName(const char *teamName)
{
    Utilities::StringCopy(mTeamName, sizeof(mTeamName), teamName);
}
// 0x8322E9C0
void GameSummaryPlayerHeader::SetOutcome(const char *outcome)
{
    Utilities::StringCopy(mOutcome, sizeof(mOutcome), outcome);
}


// 0x8322E9F8
GameSummaryEventHeader::GameSummaryEventHeader()
{
    SetUserId(0);
    SetEventType(NULL);
    SetEventTime(0);
}
// 0x8322EA48
GameSummaryEventHeader::GameSummaryEventHeader(__int64 id, const char *eventType, unsigned int eventTimeInMS)
{
    SetUserId(id);
    SetEventType(eventType);
    SetEventTime(eventTimeInMS);
}
// 0x8322EAA8
void GameSummaryEventHeader::SetEventType(const char *type)
{
    Utilities::StringCopy(mEventType, sizeof(mEventType), type);
}


// 0x8322EAE0
GameSummaryDataHeader::GameSummaryDataHeader()
{
    SetKey(NULL);
    SetBuffer(NULL, 0);
}


// 0x8322EB28
GameSummaryDataHeader::GameSummaryDataHeader(const char *key, const void *dataBuffer, int byteSize)
{
    SetKey(key);
    SetBuffer(dataBuffer, byteSize);
}

// 0x8322EB80
void GameSummaryDataHeader::SetKey(const char *key)
{
    Utilities::StringCopy(mKey, sizeof(mKey), key);
}


// 0x8322EBB8
GameSummaryGetSessionIdResult::GameSummaryGetSessionIdResult(Transaction *ft)
{
    char str[64];
    str[0] = '\0';
    ft->GetString("sessionId", str, sizeof(str));
    mSessionId.SetGuid(str);
}


// 0x8322EC50
GameSummaryGetGameHistoryResult::GameSummaryGetGameHistoryResult(Transaction *ft)
{
    mTransaction = ft;
    mCount = mTransaction->GetInt("games.[]", 0);
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
    mIndex = 0;
}

// 0x8322ECD8
bool GameSummaryGetGameHistoryResult::GetNextItem(GameSummaryGameHistoryItem *item)
{
    if (mIndex >= mTransaction->GetInt("games.[]", 0))
    {
        return false;
    }
    char param[64];
    char guidStr[64];
    sprintf(param, "games.%d.state", mIndex);
    item->SetStatus((GameSummaryStatus)mTransaction->GetInt(param, -2));


    sprintf(param, "games.%d.gameId", mIndex);
    if (mTransaction->GetString(param, guidStr, sizeof(guidStr)))
    {
        Guid guid;
        guid.SetGuid(guidStr);
        item->SetId(guid);
    }

    ++mIndex;
    return true;
}



/// Finds attribute name among <prefix>.N.key/value of a transaction and copies its value.
// 0x8322EE20
bool GameSummaryServiceImpl::GetAttributeByName(Transaction *ft, const char *prefix, const char *name, char *valueBuffer, unsigned int valueBufferSize)
{
    char keyField[128];
    char valueField[128];

    sprintf(keyField, "%s.[]", prefix);
    int attrCount = ft->GetInt(keyField, 0);

    for (int index = 0; index < attrCount; ++index)
    {
        sprintf(keyField, "%s.%d.key", prefix, index);
        sprintf(valueField, "%s.%d.value", prefix, index);

        char keyBuffer[128];

        if (ft != NULL && ft->GetString(keyField, keyBuffer, sizeof(keyBuffer)))
        {
            if (strcmp(name, keyBuffer) == 0)
            {
                if (ft->GetString(valueField, valueBuffer, valueBufferSize))
                    return true;
            }
        }
    }

    return false;
}



// 0x8322EF80
GameSummaryGetGameSummaryResult::GameSummaryGetGameSummaryResult(Transaction *ft) : mTransaction(ft)
{
    char str[64];
    if (!mTransaction->GetString("gameId", str, sizeof(str)))
    {
        strcpy(str, "<InvalidGameId>");
    }
    mGameId.SetGuid(str);

    char buf[128];
    mHeader.SetRankedGameStatus(mTransaction->GetBool("ranked", false));
    mHeader.SetClubMatchStatus(mTransaction->GetBool("clan", false));

    mHeader.SetPlannedDuration(mTransaction->GetInt("secondsPerRound", 0));
    mHeader.SetActualDuration(mTransaction->GetInt("gameDuration", 0));


    if (mTransaction->GetString("gameMode", buf, sizeof(buf)))
        mHeader.SetGameMode(buf);
    if (mTransaction->GetString("venueId", buf, sizeof(buf)))
        mHeader.SetMap(buf);

    mAttrIndex = 0;
    mTeamNameIndex = 0;
    mDataKeyIndex = 0;
    mUserIndex = 0;

    mNumPlayerUserIDs = mTransaction->GetInt("players.[]", 0);
    mNumTeams = mTransaction->GetInt("teams.[]", 0);
    mNumDataBuffers = mTransaction->GetInt("data.[]", 0);
    mNumEvents = mTransaction->GetInt("gameEvents", 0);
}



// 0x8322F210
bool GameSummaryGetGameSummaryResult::GetAttributeByName(const char *name, char *valueBuffer, unsigned int valueBufferSize) const
{
    return GameSummaryServiceImpl::GetAttributeByName(mTransaction, "attributes", name, valueBuffer, valueBufferSize);
}

// 0x8322F268
bool GameSummaryGetGameSummaryResult::GetNextPlayerUserId(__int64 *id)
{
    char param[64];
    sprintf(param, "players.%d", mUserIndex);
    *id = mTransaction->GetInt64(param, 0);

    if (*id == 0)
    {
        return false;
    }

    ++mUserIndex;
    return true;
}
// 0x8322F330
bool GameSummaryGetGameSummaryResult::GetNextTeamName(char *nameBuffer, unsigned int bufSize)
{
    char param[64];
    sprintf(param, "teams.%d", mTeamNameIndex);
    if (!mTransaction->GetString(param, nameBuffer, bufSize))
    {
        return false;
    }

    ++mTeamNameIndex;
    return true;
}
// 0x8322F3F0
bool GameSummaryGetGameSummaryResult::GetNextDataKey(char *nameBuffer, unsigned int bufSize)
{
    char param[64];
    sprintf(param, "data.%d", mDataKeyIndex);

    if (!mTransaction->GetString(param, nameBuffer, bufSize))
    {
        return false;
    }

    ++mDataKeyIndex;
    return true;
}
/// The time the game ended (gameEndTime, in milliseconds).
// 0x8322F4B0
FeslDateTime GameSummaryGetGameSummaryResult::GetReportDateTime() const
{
    // gameEndTime is in milliseconds.
    __int64 reportTime = mTransaction->GetInt64("gameEndTime", 0);


    FeslDateTime reportDateTime;
    reportDateTime.SetDate(reportTime / 1000);
    return reportDateTime;
}



// 0x8322F560
GameSummaryGetPlayerInfoResult::GameSummaryGetPlayerInfoResult(Transaction *ft) : mTransaction(ft)
{
    char str[64];
    if (!mTransaction->GetString("gameId", str, sizeof(str)))
    {
        strcpy(str, "<InvalidGameId>");
    }
    mGameId.SetGuid(str);

    mHeaderCount = mTransaction->GetInt("info.[]", 0);
    mIndex = 0;
}
// 0x8322F650
bool GameSummaryGetPlayerInfoResult::GetNextItem(GameSummaryPlayerInfoItem *item)
{
    if (!item->UpdateData(mIndex, mTransaction))
    {
        return false;
    }

    ++mIndex;
    return true;
}


// 0x8322F6C0
GameSummaryPlayerInfoItem::GameSummaryPlayerInfoItem() : mTransaction(NULL)
{
    mStatCount = 0;
}
// 0x8322F710
bool GameSummaryPlayerInfoItem::UpdateData(int index, Transaction *ft)
{
    mTransaction = ft;

    // The reply lists info.[] entries.
    if (index < 0 || index >= mTransaction->GetInt("info.[]", -1))
    {
        FESL_VERIFY(false && "Index out of bounds");
        return false;
    }

    char param[64];
    char buf[128];

    sprintf(mKeyPrefix, "info.%d", index);

    sprintf(param, "%s.userId", mKeyPrefix);
    mHeader.SetUserId(mTransaction->GetInt64(param, 0));

    sprintf(param, "%s.teamId", mKeyPrefix);
    if (mTransaction->GetString(param, buf, sizeof(buf)))
        mHeader.SetTeamName(buf);

    sprintf(param, "%s.clanId", mKeyPrefix);
    mHeader.SetClubId(mTransaction->GetInt64(param, 0));

    sprintf(param, "%s.host", mKeyPrefix);
    mHeader.SetWasHostStatus(mTransaction->GetBool(param, false));

    sprintf(param, "%s.playNow", mKeyPrefix);
    mHeader.SetJoinedViaPlayNowStatus(mTransaction->GetBool(param, false));

    sprintf(param, "%s.invite", mKeyPrefix);
    mHeader.SetWasInvitedStatus(mTransaction->GetBool(param, false));

    sprintf(param, "%s.playerPosition", mKeyPrefix);
    mHeader.SetPlayerPosition(mTransaction->GetInt(param, 0));

    // The finish time is not a field of its own: AddPlayerInfo sends it as the SDK attribute finishTime.
    // The start time is then derived from it and the time played.

    if (GetAttributeByName(GAME_SUMMARY_PLAYERINFO_FINISH_TIME_ATTR, buf, sizeof(buf)))
    {
        unsigned int finTime = 0;
        sscanf(buf, "%u", &finTime);
        mHeader.SetFinishTime(finTime);
    }

    sprintf(param, "%s.score", mKeyPrefix);
    mHeader.SetPlayerScore(mTransaction->GetInt(param, 0));

    sprintf(param, "%s.timePlayed", mKeyPrefix);
    int timePlayed = mTransaction->GetInt(param, 0);
    mHeader.SetStartTime(mHeader.GetFinishTime() - timePlayed);

    sprintf(param, "%s.outcome", mKeyPrefix);
    if (mTransaction->GetString(param, buf, sizeof(buf)))
        mHeader.SetOutcome(buf);

    sprintf(param, "%s.s.[]", mKeyPrefix);
    mStatCount = mTransaction->GetInt(param, 0);

    // The stats themselves are read on demand (GetStat).
    return true;
}



// 0x8322FB30
bool GameSummaryPlayerInfoItem::GetAttributeByName(const char *name, char *valueBuffer, unsigned int valueBufferSize) const
{
    FESL_VERIFY(mTransaction != NULL);
    char prefix[64];
    sprintf(prefix, "%s.attributes", mKeyPrefix);
    return GameSummaryServiceImpl::GetAttributeByName(mTransaction, prefix, name, valueBuffer, valueBufferSize);
}
// 0x8322FC20
float GameSummaryPlayerInfoItem::GetStat(int index, char *keyBuffer, unsigned int keyBufferSize, StatUpdate *updateType) const
{
    FESL_ASSERT(mTransaction != NULL);
    char field[64];

    sprintf(field, "%s.s.%d.k", mKeyPrefix, index);
    if (mTransaction->GetString(field, keyBuffer, keyBufferSize))
    {
        sprintf(field, "%s.s.%d.ut", mKeyPrefix, index);
        *updateType = (StatUpdate)mTransaction->GetInt(field, 0);
        sprintf(field, "%s.s.%d.v", mKeyPrefix, index);
        // The value.
        return mTransaction->GetFloat(field, 0.0f);
    }

    // No stat at that index.
    FESL_VERIFY(false && "No stat at index");
    return 0.0f;
}












// 0x8322FDE8
GameSummaryGetTeamInfoResult::GameSummaryGetTeamInfoResult(Transaction *ft) : mTransaction(ft)
{
    char buf[128];
    if (!mTransaction->GetString("gameId", buf, sizeof(buf)))
    {
        strcpy(buf, "<InvalidGameId>");
    }
    mGameId.SetGuid(buf);

    if (mTransaction->GetString("teamInfo.teamId", buf, sizeof(buf)))
        mHeader.SetTeamName(buf);

    mHeader.SetNumPlayers(mTransaction->GetInt("teamInfo.numPlayers", 0));
    mHeader.SetTeamScore(mTransaction->GetInt("teamInfo.score", 0));
    mHeader.SetTeamPosition(mTransaction->GetInt("teamInfo.teamPosition", 0));
}

// 0x8322FF68
bool GameSummaryGetTeamInfoResult::GetAttributeByName(const char *name, char *valueBuffer, unsigned int valueBufferSize) const
{
    return GameSummaryServiceImpl::GetAttributeByName(mTransaction, "attributes", name, valueBuffer, valueBufferSize);
}



// 0x8322FFC0
GameSummaryGetGameEventsResult::GameSummaryGetGameEventsResult(Transaction *ft) : mTransaction(ft)
{
    char str[64];
    if (!mTransaction->GetString("gameId", str, sizeof(str)))
    {
        strcpy(str, "<InvalidGameId>");
    }
    mGameId.SetGuid(str);

    mEventCount = mTransaction->GetInt("events.[]", 0);
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
    mEventIndex = 0;
}
// 0x832300D0
bool GameSummaryGetGameEventsResult::GetNextEvent(GameSummaryEventHeader *header)
{
    if (mEventIndex >= GetEventCount())
    {
        return false;
    }

    char field[64];
    char value[128];
    // events.<index>.userId/eventType/eventTime.
    sprintf(field, "events.%d.userId", mEventIndex);
    header->SetUserId(mTransaction->GetInt64(field, 0));

    sprintf(field, "events.%d.eventType", mEventIndex);
    if (mTransaction->GetString(field, value, sizeof(value)))
        header->SetEventType(value);

    sprintf(field, "events.%d.eventTime", mEventIndex);
    header->SetEventTime(mTransaction->GetInt(field, 0));

    ++mEventIndex;
    return true;
}



// 0x83230228
bool GameSummaryGetGameEventsResult::GetAttributeByName(int eventIndex, const char *name, char *valueBuffer, unsigned int valueBufferSize) const
{
    char prefix[64];
    sprintf(prefix, "events.%d.attributes", eventIndex);

    return GameSummaryServiceImpl::GetAttributeByName(mTransaction, prefix, name, valueBuffer, valueBufferSize);
}


// 0x832302C8
GameSummaryGetGameDataResult::GameSummaryGetGameDataResult(Transaction *ft) : mTransaction(ft)
{
    char str[64];
    if (!mTransaction->GetString("gameId", str, sizeof(str)))
    {
        strcpy(str, "<InvalidGameId>");
    }
    mGameId.SetGuid(str);
    mDataSize = mTransaction->GetInt("size", 0);
}
// 0x832303B0
bool GameSummaryGetGameDataResult::GetDataBuffer(char *buffer, int bufSize)
{
    return mTransaction->GetBase64Content("content", buffer, bufSize);
}


// 0x83230400
GameSummaryStatusNotificationResult::GameSummaryStatusNotificationResult(Transaction *ft) : mTransaction(ft)
{
    char buffer[64];
    if (!mTransaction->GetString("gameId", buffer, sizeof(buffer)))
    {
        strcpy(buffer, "<InvalidGameId>");
    }
    mGameId.SetGuid(buffer);

    mStatus = (GameSummaryStatus)mTransaction->GetInt("state", -2);
    if (mTransaction->GetString("sessionId", buffer, sizeof(buffer)))
    {
        mSessionId.SetGuid(buffer);
    }
}

} // namespace Fesl
