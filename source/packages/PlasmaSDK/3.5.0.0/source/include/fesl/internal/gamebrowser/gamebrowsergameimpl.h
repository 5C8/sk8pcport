// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameBrowserGameImpl: the game browser's implementation of GameBrowserGame.

#ifndef FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERGAMEIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERGAMEIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/gamebrowser/gamebrowsergame.h"
#include "fesl/internal/attributemapimpl.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/util.h"

namespace Fesl {

class Address;
class AttributeMap;
class GameBrowserImpl;
class GameBrowserPlayerImpl;
class LookupByUserKey;

/// The values of a game's ping (GameBrowserGame::GetPing) that are not a ping in milliseconds.
enum
{
    kGamePingNotMeasured = -1,  // MeasurePing was not called (Clear)
    kGamePingMeasuring = -2,    // MeasurePing sent the ping; the pinger waits for the answer
    kGamePingTimedOut = -3      // the host did not answer within 5 seconds (GameBrowserPinger)
};

/// A game of the game browser (reference counted, pooled by GameBrowserImpl): the Theater game data (name, creator,
/// versions, basic attributes in their own arena, capacities and counts per player type, address, flags, persistent id,
/// host, join mode) set from a get-game-data result, the details and player list fetched on request (detailed
/// attributes in a second arena, players sorted by the static sort fields), the measured ping and the Play Now fit.
class GameBrowserGameImpl : public GameBrowserGame
{
    typedef int (*CompareFunc)(GameBrowserPlayerImpl *, GameBrowserPlayerImpl *);
    static int msNumSortFields;
    static const PlayerSortField *msSortFields;
    GameBrowserImpl *mGameBrowser;
    int mGameRef;
    int mLobbyRef;
    TheaterGameType mGameType;
    char mRefCount;
    char *mName;
    char *mCreator;
    char *mVersion;
    char *mGameProtocolVersion;
    ConstStringMapAttributeMap mBasicAttributeMap;
    AllocationArena mBasicArena;
    bool mHasDetails;
    ConstStringMapAttributeMap mDetailedAttributeMap;
    AllocationArena mDetailedArena;
    SortedArray<GameBrowserPlayerImpl> mPlayers;
    int mNextPlayerIndex;
    int mPlayerUpdateTid;
    int mPingMillis;
    unsigned int mPlayerTypeCapacity[2];
    unsigned int mPlayerTypeCount[2];
    unsigned int mJoiningPlayers;
    unsigned int mQueuedPlayers;
    Address *mAddress;
    bool mIsPasswordRequired;
    bool mIsFavorite;
    bool mIsDedicatedHost;
    int mNumFavoritePlayers;
    Guid mPersistentId;
    __int64 mHostPlayerUserId;
    TheaterJoinMode mJoinMode;
    float mPlayNowFit;

public:
    virtual ~GameBrowserGameImpl();

    virtual void Refresh();

    virtual const char *GetName() const;

    virtual int GetLobbyRef() const;

    virtual int GetGameRef() const;

    virtual const Guid *GetPersistentId() const;

    virtual const char *GetCreator() const;

    virtual const char *GetVersion() const;

    virtual const char *GetGameProtocolVersion() const;

    virtual unsigned int GetPlayerTypeCapacity(GamePlayerType playerType) const;

    virtual unsigned int GetPlayerTypeCount(GamePlayerType playerType) const;

    virtual unsigned int GetJoiningPlayerCount() const;

    virtual unsigned int GetQueuedPlayerCount() const;

    virtual bool IsPasswordRequired() const;

    virtual bool IsFavorite() const;

    virtual int GetFavoritePlayerCount() const;

    virtual __int64 GetHostPlayerUserId() const;

    virtual int GetPing() const;

    virtual void MeasurePing();

    virtual TheaterJoinMode GetJoinMode() const;

    virtual const char *GetAttribute(const char *name) const;

    // 0x832C9298
    virtual const AttributeMap *GetAttributes() const
    {
        return &mBasicAttributeMap;
    }

    virtual void LookupPlayersAndDetails();

    // 0x832C92C8
    virtual bool HasPlayersAndDetails() const
    {
        return mHasDetails;
    }

    virtual void DropPlayersAndDetails();

    virtual const char *GetDetailedAttribute(const char *name) const;

    // 0x832C92F8
    virtual const AttributeMap *GetDetailedAttributes() const
    {
        return &mDetailedAttributeMap;
    }

    virtual int GetPlayerListCount() const;

    virtual GameBrowserPlayer *GetPlayerByIndex(unsigned int index) const;

    virtual GameBrowserPlayer *GetPlayerByRef(int pr) const;

    virtual void SortPlayerList(int (*compare)(GameBrowserPlayer *, GameBrowserPlayer *));

    virtual void SortPlayerList(int numFields, const PlayerSortField *fields);

    virtual void ReportAbuse(TheaterAbuseType abuseType, const char *reason);

    // 0x832C9328
    virtual float GetPlayNowFit() const
    {
        return mPlayNowFit;
    }

    GameBrowserGameImpl();

    void Clear();

    void AddRef();

    bool RemoveRef();

    // 0x832C8960
    void SetPlayNowFit(float fit)
    {
        mPlayNowFit = fit;
    }

    void SetData(TheaterGetGameDataResult *ggdr, GameBrowserImpl *gb, bool setupPlayerList, int playerListId);

    void SetDetails(TheaterGameDetailsResult *gdr);

    bool SetPlayerData(TheaterPlayerDataResult *pdr, int tid);

    // 0x832C98F0
    void SetPing(const int ping)
    {
        mPingMillis = ping;
    }

    int GetOrdering();

    virtual const Address *GetAddress() const;

    void RefreshCb(GameBrowserGameImpl *game, const LookupByUserKey *formal, int err);

    void PlayerListCb(GameBrowserGameImpl *game, const LookupByUserKey *formal, int err);

private:
    void CalculateBasicArenaSize(TheaterGetGameDataResult *ggdr);

    void CalculateDetailedArenaSize(TheaterGameDetailsResult *ggdr);

    static int DefaultPlayerCompare(GameBrowserPlayer *first, GameBrowserPlayer *second);
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERGAMEIMPL_H
