// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameSummaryService, the interface of the Plasma game summary service (end-of-game reports of
/// games, teams, players, events, data and stats, and the game history), with its report headers and results.
/// The inline members sit on the lines the binary's line records give them, hence the blank stretches.

#ifndef FESL_GAMESUMMARYSERVICE_H
#define FESL_GAMESUMMARYSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif
#include "date.h"
#include "feslgeneral.h"
#include "feslstats.h"
#include "service.h"

namespace Fesl {

class GameSummaryGameHistoryItem;
class GameSummaryTeamHeader;
class Owner;
class ServiceHubImpl;
class SingleStatUpdate;
class Transaction;

/// Game history filters: whether a filter is required, excluded or ignored, and the player and team filter entries.
enum GameSummaryHistoryFilter
{
    GAME_SUMMARY_HISTORY_FILTER_NO = 0,
    GAME_SUMMARY_HISTORY_FILTER_YES = 1,
    GAME_SUMMARY_HISTORY_FILTER_ANY = 2,
};

struct GameSummaryHistoryPlayerFilter
{
    __int64 userId;
    __int64 clubId;
};

struct GameSummaryHistoryTeamFilter
{
    const char *teamName;
    __int64 clubId;
};

/// Kind of game summary report (end of game, final report of one player).
enum GameSummaryReportType
{
    GAME_SUMMARY_GAME_END_REPORT = 0,
    GAME_SUMMARY_PLAYER_FINAL_REPORT = 1,
};

/// Processing state of a game summary on the server.
enum GameSummaryStatus
{
    GAME_SUMMARY_STATUS_UNKNOWN = -2,
    GAME_SUMMARY_STATUS_REJECTED = -1,
    GAME_SUMMARY_STATUS_COMPLETED = 0,
    GAME_SUMMARY_STATUS_PROCESSING = 1,
    GAME_SUMMARY_STATUS_ACTIVE = 2,
};

/// Name/value attributes attached to a game summary report entry.
class GameSummaryAttributes
{
    int mNumAttrs;
    const NameValuePair<char const *> *mAttributes;

public:
    GameSummaryAttributes(const NameValuePair<char const *> *, int);

    GameSummaryAttributes();























































































































    // 0x832623F0
    int GetAttributeCount() const
    {
        return mNumAttrs;
    }







    // 0x83262420
    const NameValuePair<char const *> *GetAttributes() const
    {
        return mAttributes;
    }

    void SetAttributes(const NameValuePair<char const *> *, int);
};

/// Header of a game summary: ranked and club match flags, planned and actual duration, map and mode.
class GameSummaryHeader
{
    bool mIsRanked;
    bool mIsClubMatch;
    unsigned int mPlannedDuration;
    unsigned int mActualDuration;
    char mMap[64];
    char mMode[64];

public:
    GameSummaryHeader(bool isRanked, bool isClubMatch, unsigned int plannedDuration, unsigned int actualDuration, const char *map, const char *mode);

    GameSummaryHeader();
















































    // 0x83262450
    bool IsRankedGame() const
    {
        return mIsRanked;
    }









    // 0x83263C88
    void SetRankedGameStatus(bool status)
    {
        mIsRanked = status;
    }









    // 0x83262480
    bool IsClubMatch() const
    {
        return mIsClubMatch;
    }









    // 0x83263CB8
    void SetClubMatchStatus(bool status)
    {
        mIsClubMatch = status;
    }







    // 0x832624B0
    unsigned int GetPlannedDuration() const
    {
        return mPlannedDuration;
    }









    // 0x83263CE8
    void SetPlannedDuration(unsigned int ms)
    {
        mPlannedDuration = ms;
    }







    // 0x832624E0
    unsigned int GetActualDuration() const
    {
        return mActualDuration;
    }









    // 0x83263D18
    void SetActualDuration(unsigned int ms)
    {
        mActualDuration = ms;
    }







    // 0x83262510
    const char *GetMap() const
    {
        return mMap;
    }

    void SetMap(const char *map);

















    // 0x83262540
    const char *GetGameMode() const
    {
        return mMode;
    }

    void SetGameMode(const char *mode);
};

/// Header of a team report: name, number of players, score and position.
class GameSummaryTeamHeader
{
    char mName[64];
    int mNumPlayers;
    int mScore;
    int mPosition;

public:
    GameSummaryTeamHeader(const char *name, int numPlayers, int score, int position);

    GameSummaryTeamHeader();









































    // 0x83262688
    const char *GetTeamName() const
    {
        return mName;
    }

    void SetTeamName(const char *name);

















    // 0x832626B8
    int GetNumPlayers() const
    {
        return mNumPlayers;
    }









    // 0x83263D48
    void SetNumPlayers(int numPlayers)
    {
        mNumPlayers = numPlayers;
    }







    // 0x832626E8
    int GetTeamScore() const
    {
        return mScore;
    }









    // 0x83263D78
    void SetTeamScore(int score)
    {
        mScore = score;
    }







    // 0x83262718
    int GetTeamPostion() const
    {
        return mPosition;
    }









    // 0x83263DA8
    void SetTeamPosition(int position)
    {
        mPosition = position;
    }
};

/// Header of a player report: user and club ids, host/invited/Play Now flags, position, times, score, team and outcome.
class GameSummaryPlayerHeader
{
    __int64 mUserId;
    __int64 mClubId;
    bool mWasHost;
    bool mWasInvited;
    bool mWasPlayNow;
    int mPosition;
    unsigned int mFinishTime;
    unsigned int mStartTime;
    int mScore;
    char mTeamName[64];
    char mOutcome[64];

public:
    GameSummaryPlayerHeader(__int64 id, const char *teamName, __int64 clubId, bool wasHost, bool wasInvited, bool playNow, int position, unsigned int startTime, unsigned int finishTime, int score, const char *outcome);

    GameSummaryPlayerHeader();













































    // 0x832629B8
    __int64 GetUserId() const
    {
        return mUserId;
    }









    // 0x83263DD8
    void SetUserId(__int64 userId)
    {
        mUserId = userId;
    }







    // 0x832629E8
    const char *GetTeamName() const
    {
        return mTeamName;
    }

    void SetTeamName(const char *teamName);

















    // 0x83262A18
    __int64 GetClubId() const
    {
        return mClubId;
    }









    // 0x83263E08
    void SetClubId(__int64 clubId)
    {
        mClubId = clubId;
    }










    // 0x83262A48
    bool WasUserHost() const
    {
        return mWasHost;
    }









    // 0x83263E38
    void SetWasHostStatus(bool status)
    {
        mWasHost = status;
    }










    // 0x83262A78
    bool WasPlayerInvited() const
    {
        return mWasInvited;
    }









    // 0x83263E68
    void SetWasInvitedStatus(bool invited)
    {
        mWasInvited = invited;
    }










    // 0x83262AA8
    bool JoinedViaPlayNow() const
    {
        return mWasPlayNow;
    }









    // 0x83263E98
    void SetJoinedViaPlayNowStatus(bool playNow)
    {
        mWasPlayNow = playNow;
    }







    // 0x82CBDC40
    int GetPlayerPosition() const
    {
        return mPosition;
    }









    // 0x83263EC8
    void SetPlayerPosition(int position)
    {
        mPosition = position;
    }







    // 0x83262AD8
    unsigned int GetStartTime() const
    {
        return mStartTime;
    }









    // 0x83263EF8
    void SetStartTime(unsigned int gameTimeInMS)
    {
        mStartTime = gameTimeInMS;
    }







    // 0x83262B08
    unsigned int GetFinishTime() const
    {
        return mFinishTime;
    }









    // 0x83263F28
    void SetFinishTime(unsigned int gameTimeInMS)
    {
        mFinishTime = gameTimeInMS;
    }







    // 0x82CBDC50
    int GetPlayerScore() const
    {
        return mScore;
    }









    // 0x83263F58
    void SetPlayerScore(int score)
    {
        mScore = score;
    }







    // 0x83262B38
    const char *GetOutcome() const
    {
        return mOutcome;
    }

    void SetOutcome(const char *outcome);
};

/// Header of a game event: user id, event type and game time.
class GameSummaryEventHeader
{
    __int64 mUserId;
    char mEventType[64];
    unsigned int mEventTime;

public:
    GameSummaryEventHeader(__int64 id, const char *eventType, unsigned int eventTimeInMS);

    GameSummaryEventHeader();
















































    // 0x83262D50
    __int64 GetUserId() const
    {
        return mUserId;
    }









    // 0x83263F88
    void SetUserId(__int64 userId)
    {
        mUserId = userId;
    }







    // 0x83262D80
    const char *GetEventType() const
    {
        return mEventType;
    }

    void SetEventType(const char *type);

















    // 0x83262DB0
    unsigned int GetEventTime() const
    {
        return mEventTime;
    }









    // 0x83263FB8
    void SetEventTime(unsigned int ms)
    {
        mEventTime = ms;
    }
};

/// A keyed binary data block of a game summary report.
class GameSummaryDataHeader
{
    char mKey[32];
    const void *mDataBuffer;
    int mSize;

public:
    GameSummaryDataHeader(const char *key, const void *dataBuffer, int byteSize);

    GameSummaryDataHeader();

    void SetKey(const char *key);






































    // 0x83262FE0
    const char *GetKey() const
    {
        return mKey;
    }










    // 0x83263FE8
    void SetBuffer(const void *buffer, int size)
    {
        mDataBuffer = buffer;
        mSize = size;
    }







    // 0x83263010
    int GetBufferSize() const
    {
        return mSize;
    }







    // 0x83263040
    const void *GetBuffer() const
    {
        return mDataBuffer;
    }
};

/// The game summary service interface (implemented by GameSummaryServiceImpl): session ids, report building (game, team, player, events, data, stats) and queries (history, summary, player/team info, events, data).
class GameSummaryService : public Service
{
public:
    virtual ~GameSummaryService();

    virtual void GetSessionId(Transaction *, int) = 0;

    virtual void StartReport(Transaction *, const Guid *, GameSummaryReportType) = 0;

    virtual void AddGameSummary(Transaction *, const Guid *, const GameSummaryHeader *, const GameSummaryAttributes *) = 0;

    virtual void AddTeamInfo(Transaction *, const Guid *, const GameSummaryTeamHeader *, const GameSummaryAttributes *) = 0;

    virtual void AddPlayerInfo(Transaction *, const Guid *, const GameSummaryPlayerHeader *, const GameSummaryAttributes *) = 0;

    virtual void AddGameEvents(Transaction *, const Guid *, GameSummaryEventHeader *, const GameSummaryAttributes *, unsigned int) = 0;

    virtual void AddGameData(Transaction *, const Guid *, GameSummaryDataHeader *, unsigned int) = 0;

    virtual void AddStats(Transaction *, const Guid *, const Owner *, const SingleStatUpdate *, unsigned int) = 0;

    virtual void EndReport(Transaction *, const Guid *) = 0;

    virtual void GetGameHistory(Transaction *, int, GameSummaryHistoryFilter, GameSummaryHistoryFilter, const char *, const char *, GameSummaryHistoryPlayerFilter *, unsigned int, GameSummaryHistoryTeamFilter *, unsigned int, const NameValuePair<char const *> *, unsigned int) = 0;

    virtual void GetGameSummary(Transaction *, const Guid *) = 0;

    virtual void GetPlayerInfo(Transaction *, const Guid *, __int64, bool) = 0;

    virtual void GetTeamInfo(Transaction *, const Guid *, const char *) = 0;

    virtual void GetGameEvents(Transaction *, const Guid *, int) = 0;

    virtual void GetGameData(Transaction *, const Guid *, const char *) = 0;
};

/// Result of a game history request: the games, read chunk by chunk.
class GameSummaryGetGameHistoryResult
{
    Transaction *mTransaction;
    int mCount;
    bool mNextChunk;
    int mIndex;

public:
    GameSummaryGetGameHistoryResult(Transaction *ft);









































































































































































































































































































































































































    // 0x82CBDC60
    int GetCount() const
    {
        return mCount;
    }

    void Reset();

    bool GetNextItem(GameSummaryGameHistoryItem *item);

    bool ThereAreMoreChunks() const;
};






































/// One game of the game history: game id and summary status.
class GameSummaryGameHistoryItem
{
    Guid mGID;
    GameSummaryStatus mStatus;
    friend class GameSummaryGetGameHistoryResult;
public:
    // 0x82CBDC70
    GameSummaryGameHistoryItem()
    : mStatus(GAME_SUMMARY_STATUS_UNKNOWN) {}

    GameSummaryStatus GetStatus() const;



















    // 0x82CBDCB8
    const Guid &GetId() const
    {
        return mGID;
    }

private:
    // 0x83264028
    void SetStatus(GameSummaryStatus status)
    {
        mStatus = status;
    }
    void SetId(const Guid &guid) {  // 0x83264058
        mGID = guid;
    }
};

/// A player report read back from the server: the player header and its attributes and stats.
class GameSummaryPlayerInfoItem
{
    Transaction *mTransaction;
    GameSummaryPlayerHeader mHeader;
    int mStatCount;
    char mKeyPrefix[32];
    friend class GameSummaryGetPlayerInfoResult;
    bool UpdateData(int index, Transaction *ft);

public:
    GameSummaryPlayerInfoItem();













































































































































































































































































































































    // 0x82CBDCC0
    const GameSummaryPlayerHeader *GetGameSummaryPlayerHeader() const
    {
        return &mHeader;
    }

    bool GetAttributeByName(const char *name, char *valueBuffer, unsigned int valueBufferSize) const;

    int GetStatCount() const;

    float GetStat(int, char *, unsigned int, StatUpdate *) const;
};

/// Result of a get-game-events request: the events of a game, read chunk by chunk.
class GameSummaryGetGameEventsResult
{
    Transaction *mTransaction;
    Guid mGameId;
    int mEventCount;
    bool mNextChunk;
    int mEventIndex;

public:
    GameSummaryGetGameEventsResult(Transaction *ft);

    const Guid *GetGameId() const;
























































































































































    // 0x83264178
    int GetEventCount() const
    {
        return mEventCount;
    }

    void Reset();

    bool GetNextEvent(GameSummaryEventHeader *header);

    bool GetAttributeByName(int eventIndex, const char *name, char *valueBuffer, unsigned int valueBufferSize) const;

    bool ThereAreMoreChunks() const;
};

/// Reader of the GetPlayerInfo response (76 bytes): the number of player headers and the items one by one.
class GameSummaryGetPlayerInfoResult
{
    Transaction *mTransaction;
    Guid mGameId;
    int mHeaderCount;
    int mIndex;

public:
    GameSummaryGetPlayerInfoResult(Transaction *ft);

    int GetPlayerHeaderCount() const;

    void Reset();

    bool GetNextItem(GameSummaryPlayerInfoItem *item);
};

/// Reader of the GetGameData response (72 bytes): the game id, the size of the stored data and the data itself.
class GameSummaryGetGameDataResult
{
    Transaction *mTransaction;
    Guid mGameId;
    int mDataSize;

public:
    GameSummaryGetGameDataResult(Transaction *ft);

    const Guid *GetGameId() const;

    int GetDataSize() const;

    bool GetDataBuffer(char *buffer, int bufSize);
};

/// Reader of the GetGameSummary response (244 bytes): game id, header, status, the counts of players, teams, events and
/// data buffers, the report date and time, and sequential readers for the attributes, player user ids, team names and
/// data keys (the Reset functions rewind them).
class GameSummaryGetGameSummaryResult
{
    Transaction *mTransaction;
    Guid mGameId;
    GameSummaryHeader mHeader;
    GameSummaryStatus mStatus;
    int mNumPlayerUserIDs;
    int mNumTeams;
    int mNumEvents;
    int mNumDataBuffers;
    int mAttrIndex;
    int mTeamNameIndex;
    int mDataKeyIndex;
    int mUserIndex;

public:
    GameSummaryGetGameSummaryResult(Transaction *ft);

    const Guid *GetGameId() const;

    const GameSummaryHeader *GetGameSummaryHeader() const;

    GameSummaryStatus GetStatus() const;

    int GetPlayerCount() const;

    int GetTeamCount() const;

    int GetEventCount() const;

    int GetDataBufferCount() const;

    FeslDateTime GetReportDateTime() const;

    bool GetAttributeByName(const char *name, char *valueBuffer, unsigned int valueBufferSize) const;

    bool GetNextPlayerUserId(__int64 *id);

    bool GetNextTeamName(char *nameBuffer, unsigned int bufSize);

    bool GetNextDataKey(char *nameBuffer, unsigned int bufSize);

    void ResetAttributes();

    void ResetPlayerUserIds();

    void ResetTeamNames();

    void ResetDataKeys();
};

/// Reader of the GetSessionId response (64 bytes): the session id.
class GameSummaryGetSessionIdResult
{
    Guid mSessionId;

public:
    GameSummaryGetSessionIdResult(Transaction *ft);

    const Guid *GetSessionId() const;
};

/// Reader of the GetTeamInfo response (144 bytes): game id, team header and attributes by name.
class GameSummaryGetTeamInfoResult
{
    Transaction *mTransaction;
    Guid mGameId;
    GameSummaryTeamHeader mHeader;

public:
    GameSummaryGetTeamInfoResult(Transaction *ft);

    const Guid *GetGameId() const;

    const GameSummaryTeamHeader *GetGameSummaryTeamHeader() const;

    bool GetAttributeByName(const char *name, char *valueBuffer, unsigned int valueBufferSize) const;
};

/// Reader of the game summary status notification (136 bytes): game id, session id and status.
class GameSummaryStatusNotificationResult
{
    Transaction *mTransaction;
    Guid mGameId;
    Guid mSessionId;
    GameSummaryStatus mStatus;

public:
    GameSummaryStatusNotificationResult(Transaction *ft);

    const Guid *GetGameId() const;

    const Guid *GetSessionId() const;

    GameSummaryStatus GetStatus() const;
};

Service *CreateGameSummaryService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_GAMESUMMARYSERVICE_H
