// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserGameImpl: a game of the game browser (Theater game data, details, players, ping).

#include "fesl/internal/addressimpl.h"
#include "fesl/internal/gamebrowser/gamebrowserimpl.h"
#include "fesl/internal/gamebrowser/gamebrowserplayerimpl.h"
#include "fesl/internal/servicehubimpl.h"

#include <stdio.h>
#include <string.h>
#include <winsockx.h>

namespace Fesl {

int GameBrowserGameImpl::msNumSortFields;
const PlayerSortField *GameBrowserGameImpl::msSortFields = NULL;

/**
  \brief Creates an empty game (Clear).
*/
// 0x832B78E8
GameBrowserGameImpl::GameBrowserGameImpl()
{
    Clear();
}

/**
  \brief Releases the game's data and players.
*/
// 0x832B7980
GameBrowserGameImpl::~GameBrowserGameImpl()
{
    Clear();
}

/**
  \brief Resets the game to its empty state: no browser, no references, no strings, empty arenas,
         no players, ping not measured, no host or persistent id, no details.
*/
// 0x832B7A00
void GameBrowserGameImpl::Clear()
{
    mGameBrowser = NULL;
    mRefCount = 0;
    mName = NULL;
    mGameType = THEATER_GAME_TYPE_GAME;
    mCreator = NULL;
    mVersion = NULL;
    mGameProtocolVersion = NULL;
    mBasicArena.Clear();
    mDetailedArena.Clear();
    mNextPlayerIndex = 0;
    mPingMillis = kGamePingNotMeasured;
    mJoiningPlayers = 0;
    mQueuedPlayers = 0;
    mIsPasswordRequired = false;
    mIsFavorite = false;
    mIsDedicatedHost = false;
    mNumFavoritePlayers = 0;
    mHostPlayerUserId = 0;
    mPersistentId.SetGuid("");
    mJoinMode = THEATER_JOIN_OPEN;
    mHasDetails = false;
    mPlayNowFit = 0.0f;

    for (int i = 0; i < GAME_PLAYER_TYPE_COUNT; i++)
    {
        mPlayerTypeCapacity[i] = 0;
        mPlayerTypeCount[i] = 0;
    }
}

/// Adds a reference to the game.
// 0x832B7BA0
void GameBrowserGameImpl::AddRef()
{
    mRefCount++;
}

/**
  \brief Drops a reference; the last one gives the game back to the browser's pool.
  \return  true when that was the last reference.
*/
// 0x832B7BD8
bool GameBrowserGameImpl::RemoveRef()
{
    if (--mRefCount == 0)
        mGameBrowser->DestroyGame(this);
    return mRefCount == 0;
}

/**
  \brief Fills the game from a Theater get-game-data result: references, type, strings (copied
         into the basic arena, sized first by CalculateBasicArenaSize), the address (by the host's
         kind: Xbox Live user, dedicated server, Xbox 360 session, XLSP server or internal and
         external IP), the basic attributes, player capacities and counts, flags and host.
  \param ggdr             The Theater result.
  \param gb               The game browser the game belongs to.
  \param setupPlayerList  Whether to make room for the players' data that follows (SetPlayerData).
  \param playerListId     The transaction id the players' data comes with.
*/
// 0x832B7C50
void GameBrowserGameImpl::SetData(TheaterGetGameDataResult *ggdr, GameBrowserImpl *gb, bool setupPlayerList, int playerListId)
{
    mGameBrowser = gb;

    mLobbyRef = ggdr->GetLobbyId();
    mGameRef = ggdr->GetGameId();
    mGameType = ggdr->GetGameType();
    if (strcmp(ggdr->GetPlatform(), "EA") == 0)
    {
        // Games on the "EA" platform run on dedicated servers.
        mIsDedicatedHost = true;
    }

    CalculateBasicArenaSize(ggdr);
    mBasicArena.Preallocate();

    mName = mBasicArena.CopyString(ggdr->GetName());
    mCreator = mBasicArena.CopyString(ggdr->GetHostPlayerName());
    mVersion = mBasicArena.CopyString(ggdr->GetVersion());
    mGameProtocolVersion = mBasicArena.CopyString(ggdr->GetGameProtocolVersion());
    mJoinMode = ggdr->GetJoinMode();

    const char *xuid = ggdr->GetXuid();
    if (xuid != NULL)
    {
        mAddress = CreateXuidAddress(xuid, ggdr->GetPort(), &mBasicArena);
    }
    else if (mIsDedicatedHost)
    {
        // A dedicated server's IP field is its service id.
        mAddress = CreateSIDAddress(ggdr->GetIP(), ggdr->GetPort(), &mBasicArena);
    }
    else if (strcmp(ggdr->GetPlatform(), "XBOX360") == 0)
    {
        // An Xbox 360 host's IP field is its session id (XNKID) as a decimal 64-bit number.
        XNKID sessionId;
        __int64 num;
        sscanf(ggdr->GetIP(), "%I64d", &num);
        memcpy(&sessionId, &num, sizeof(sessionId));
        mAddress = CreateXb360SessionAddress(&sessionId, ggdr->GetPort(), &mBasicArena);
    }
    else if (strcmp(ggdr->GetPlatform(), "XLSP") == 0)
    {
        mAddress = CreateXLSPAddress(ggdr->GetIP(), ggdr->GetPort(), &mBasicArena);
    }
    else
    {
        mAddress = CreateInternetAddressPair(NULL, 0, ggdr->GetIP(), ggdr->GetPort(), &mBasicArena);
    }

    // Copy the attributes with a value into the arena; the map then only refers to the copies.
    char key[64];
    char value[64];
    const AttributeMap *map = ggdr->GetAttributes();
    mBasicAttributeMap.Clear();
    mBasicAttributeMap.Reserve(map->GetAttributeCount());

    void *itr = map->GetFirstKeyPos();
    while (map->GetNextKey(itr, key, sizeof(key)))
    {
        map->GetString(key, value, sizeof(value));
        if (value[0] != '\0')
        {
            const char *cpyKey = mBasicArena.CopyString(key);
            const char *cpyVal = mBasicArena.CopyString(value);
            mBasicAttributeMap.SetString(cpyKey, cpyVal);
        }
    }
    mBasicAttributeMap.SetReadOnly(true);

    for (int i = 0; i < GAME_PLAYER_TYPE_COUNT; i++)
    {
        mPlayerTypeCapacity[i] = ggdr->GetPlayerTypeCapacity((GamePlayerType)i);
        mPlayerTypeCount[i] = ggdr->GetPlayerTypeCount((GamePlayerType)i);
    }

    mJoiningPlayers = ggdr->GetJoiningPlayers();
    mQueuedPlayers = ggdr->GetQueuedPlayers();
    mIsPasswordRequired = ggdr->IsPasswordRequired();
    mIsFavorite = ggdr->IsFavorite();
    mNumFavoritePlayers = ggdr->GetFavoritePlayerCount();
    mHostPlayerUserId = ggdr->GetHostPlayerUserId();

    if (setupPlayerList)
    {
        // One player entry per participant; SetPlayerData fills them in order.
        int numParticipants = ggdr->GetPlayerTypeCount(GAME_PLAYER_TYPE_PARTICIPANT);
        mPlayers.Allocate(numParticipants);
        mNextPlayerIndex = 0;
        mPlayerUpdateTid = playerListId;
    }
}

/**
  \brief Reserves basic arena space for what SetData copies: the strings, the address object and
         the attributes that have a value.
  \param ggdr  The Theater result SetData copies from.
*/
// 0x832B8188
void GameBrowserGameImpl::CalculateBasicArenaSize(TheaterGetGameDataResult *ggdr)
{
    char key[64];
    char value[64];

    mBasicArena.ReserveStringSpace(ggdr->GetName());
    mBasicArena.ReserveStringSpace(ggdr->GetHostPlayerName());
    mBasicArena.ReserveStringSpace(ggdr->GetVersion());
    mBasicArena.ReserveStringSpace(ggdr->GetGameProtocolVersion());

    if (ggdr->GetXuid() != NULL)
    {
        mBasicArena.ReserveSpace(sizeof(XuidAddress));
    }
    else if (mIsDedicatedHost)
    {
        mBasicArena.ReserveSpace(sizeof(SIDAddress));
    }
    else if (strcmp(ggdr->GetPlatform(), "XLSP") == 0)
    {
        mBasicArena.ReserveSpace(sizeof(XLSPAddress));
    }
    else
    {
        // Also covers an Xbox 360 host's Xb360SessionAddress, which is smaller.
        mBasicArena.ReserveSpace(sizeof(InternetAddressPair));
    }

    const AttributeMap *map = ggdr->GetAttributes();
    void *itr = map->GetFirstKeyPos();
    while (map->GetNextKey(itr, key, sizeof(key)))
    {
        map->GetString(key, value, sizeof(value));
        if (value[0] != '\0')
        {
            mBasicArena.ReserveStringSpace(key);
            mBasicArena.ReserveStringSpace(value);
        }
    }
}

/**
  \brief Fills the game's details from a Theater game-details result: the detailed attributes
         that have a value (copied into the detailed arena) and the persistent id.
  \param gdr  The Theater result.
*/
// 0x832B8378
void GameBrowserGameImpl::SetDetails(TheaterGameDetailsResult *gdr)
{
    mHasDetails = true;

    CalculateDetailedArenaSize(gdr);
    mDetailedArena.Preallocate();

    char key[64];
    char value[64];
    const AttributeMap *map = gdr->GetDetailedAttributes();
    mDetailedAttributeMap.Clear();
    mDetailedAttributeMap.Reserve(map->GetAttributeCount());

    void *itr = map->GetFirstKeyPos();
    while (map->GetNextKey(itr, key, sizeof(key)))
    {
        map->GetString(key, value, sizeof(value));
        if (value[0] != '\0')
        {
            const char *cpyKey = mDetailedArena.CopyString(key);
            const char *cpyVal = mDetailedArena.CopyString(value);
            mDetailedAttributeMap.SetString(cpyKey, cpyVal);
        }
    }
    mDetailedAttributeMap.SetReadOnly(true);

    mPersistentId = *gdr->GetPersistentId();
}

/**
  \brief Reserves detailed arena space for the detailed attributes that have a value.
  \param ggdr  The Theater result SetDetails copies from.
*/
// 0x832B8520
void GameBrowserGameImpl::CalculateDetailedArenaSize(TheaterGameDetailsResult *ggdr)
{
    char key[64];
    char value[64];

    const AttributeMap *map = ggdr->GetDetailedAttributes();
    void *itr = map->GetFirstKeyPos();
    while (map->GetNextKey(itr, key, sizeof(key)))
    {
        map->GetString(key, value, sizeof(value));
        if (value[0] != '\0')
        {
            mDetailedArena.ReserveStringSpace(key);
            mDetailedArena.ReserveStringSpace(value);
        }
    }
}

/**
  \brief Fills the next player of the list from a Theater player-data result.
  \param pdr  The Theater result.
  \param tid  The transaction id the result came with.
  \return     true when the list is complete; false when it is not, or when the result belongs to
              another player list update.
*/
// 0x832B8620
bool GameBrowserGameImpl::SetPlayerData(TheaterPlayerDataResult *pdr, int tid)
{
    if (tid != mPlayerUpdateTid)
        return false;

    GameBrowserPlayerImpl *pi = mPlayers.ElementAt(mNextPlayerIndex);
    mNextPlayerIndex++;
    pi->SetData(pdr, mGameBrowser);
    return mNextPlayerIndex >= mPlayers.NumElements();
}

/// Destroys the game interface.
// 0x832B8700
GameBrowserGame::~GameBrowserGame()
{
}

/**
  \brief Looks the game up again on the Theater server; RefreshCb reports the result.
*/
// 0x832B8730
void GameBrowserGameImpl::Refresh()
{
    Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> cb;
    MakeFunctor(cb, this, &GameBrowserGameImpl::RefreshCb);
    mGameBrowser->LookupGameInternal(mLobbyRef, mGameRef, cb);
}

/**
  \brief Reports the end of a Refresh to the game browser's listeners (OnRefreshGameComplete).
  \param game  The refreshed game.
  \param err   The Theater error code (0 on success).
*/
// 0x832B87B8
void GameBrowserGameImpl::RefreshCb(GameBrowserGameImpl *game, const LookupByUserKey *, int err)
{
    mGameBrowser->GetDispatcher()->Dispatch(&GameBrowserListener::OnRefreshGameComplete, static_cast<GameBrowserGame *>(game), mGameBrowser->TranslateErrorCode(err));
}

/// Returns the game's name.
// 0x832B8818
const char *GameBrowserGameImpl::GetName() const
{
    return mName;
}

/// Returns the reference of the lobby the game is in.
// 0x832B8848
int GameBrowserGameImpl::GetLobbyRef() const
{
    return mLobbyRef;
}

/// Returns the game's reference in its lobby.
// 0x832B8878
int GameBrowserGameImpl::GetGameRef() const
{
    return mGameRef;
}

/// Returns the game's persistent id (set by SetDetails).
// 0x832B88A8
const Guid *GameBrowserGameImpl::GetPersistentId() const
{
    return &mPersistentId;
}

/// Returns the name of the player who hosts the game.
// 0x832B88D8
const char *GameBrowserGameImpl::GetCreator() const
{
    return mCreator;
}

/// Returns the game's version.
// 0x832B8908
const char *GameBrowserGameImpl::GetVersion() const
{
    return mVersion;
}

/// Returns the game's protocol version.
// 0x832B8938
const char *GameBrowserGameImpl::GetGameProtocolVersion() const
{
    return mGameProtocolVersion;
}

/// Returns the host's address.
// 0x832B8968
const Address *GameBrowserGameImpl::GetAddress() const
{
    return mAddress;
}

/**
  \brief Returns the number of players of a type the game has room for (GetPlayerTypeCapacity),
         or how many it has (GetPlayerTypeCount); 0 with an assert for GAME_PLAYER_TYPE_COUNT.
  \param playerType  The player type.
*/
// 0x832B8998
unsigned int GameBrowserGameImpl::GetPlayerTypeCapacity(GamePlayerType playerType) const
{
    if (playerType < GAME_PLAYER_TYPE_COUNT)
        return mPlayerTypeCapacity[playerType];
    else
        FESL_ASSERT(false && "GAME_PLAYER_TYPE_COUNT can only be used for iterating over the playerType (it's not a valid type itself)!");
    return 0;
}
// 0x832B8A48
unsigned int GameBrowserGameImpl::GetPlayerTypeCount(GamePlayerType playerType) const
{
    if (playerType < GAME_PLAYER_TYPE_COUNT)
        return mPlayerTypeCount[playerType];
    else
        FESL_ASSERT(false && "GAME_PLAYER_TYPE_COUNT can only be used for iterating over the playerType (it's not a valid type itself)!");
    return 0;
}

/**
  \brief Returns the number of players joining the game.
  \return  The number of players the server is letting in.
*/
// 0x832B8AF8
unsigned int GameBrowserGameImpl::GetJoiningPlayerCount() const
{
    return mJoiningPlayers;
}

/**
  \brief Returns the number of players queued to join the game.
  \return  The number of players waiting for room in the game.
*/
// 0x832B8B28
unsigned int GameBrowserGameImpl::GetQueuedPlayerCount() const
{
    return mQueuedPlayers;
}

/**
  \brief Returns whether joining the game takes a password.
  \return  true when the game has a password.
*/
// 0x832B8B58
bool GameBrowserGameImpl::IsPasswordRequired() const
{
    return mIsPasswordRequired;
}

/**
  \brief Returns whether the game is a favorite of the user.
  \return  true when the user marked the game as a favorite.
*/
// 0x832B8B88
bool GameBrowserGameImpl::IsFavorite() const
{
    return mIsFavorite;
}

/**
  \brief Returns the number of the user's favorite players in the game.
  \return  The number of players of the game on the user's favorites list.
*/
// 0x832B8BB8
int GameBrowserGameImpl::GetFavoritePlayerCount() const
{
    return mNumFavoritePlayers;
}

/**
  \brief Returns the user id of the player who hosts the game.
  \return  The host's user id (0 when unknown).
*/
// 0x832B8BE8
__int64 GameBrowserGameImpl::GetHostPlayerUserId() const
{
    return mHostPlayerUserId;
}

/**
  \brief Returns the ping to the host.
  \return  The ping in milliseconds that MeasurePing measured, or one of the kGamePing values
           (gamebrowsergameimpl.h): kGamePingNotMeasured before MeasurePing, kGamePingMeasuring
           while the pinger waits for the answer, kGamePingTimedOut when the host did not answer
           in time.
*/
// 0x832B8C18
int GameBrowserGameImpl::GetPing() const
{
    return mPingMillis;
}

/**
  \brief Starts measuring the ping to the host. Asserts that the game is not a LAN game (lobby
         GAMEBROWSER_LAN_LOBBY_ID). Without a game browser pinger it does nothing; otherwise the
         ping becomes kGamePingMeasuring and the pinger pings the host's address. The pinger sets
         the measured ping when the answer comes, or kGamePingTimedOut after 5 seconds without
         one, and reports it to the game browser's listeners (OnGamePing with the lobby and game
         references).
*/
// 0x832B8C48
void GameBrowserGameImpl::MeasurePing()
{
    FESL_ASSERT(mLobbyRef != GAMEBROWSER_LAN_LOBBY_ID);

    if (mGameBrowser->GetGameBrowserPinger() != NULL)
    {
        SetPing(kGamePingMeasuring);
        mGameBrowser->GetGameBrowserPinger()->InitiatePing(mAddress, mLobbyRef, mGameRef);
    }
}

/// Returns whether players can join the game.
// 0x832B8D18
TheaterJoinMode GameBrowserGameImpl::GetJoinMode() const
{
    return mJoinMode;
}

/**
  \brief Returns the value of a basic attribute.
  \param name  The attribute's name.
  \return      The value, or NULL when the game does not have the attribute.
*/
// 0x832B8D48
const char *GameBrowserGameImpl::GetAttribute(const char *name) const
{
    return mBasicAttributeMap.GetString(name);
}

/**
  \brief Returns the value of a detailed attribute (after LookupPlayersAndDetails).
  \param name  The attribute's name.
  \return      The value, or NULL when the game does not have the attribute.
*/
// 0x832B8D98
const char *GameBrowserGameImpl::GetDetailedAttribute(const char *name) const
{
    return mDetailedAttributeMap.GetString(name);
}

/**
  \brief Looks the game up on the Theater server with its players and details; PlayerListCb
         reports the result.
*/
// 0x832B8DE8
void GameBrowserGameImpl::LookupPlayersAndDetails()
{
    Functor3<GameBrowserGameImpl *, const LookupByUserKey *, int> cb;
    MakeFunctor(cb, this, &GameBrowserGameImpl::PlayerListCb);
    mGameBrowser->LookupGameInternal(mLobbyRef, mGameRef, cb);
}

/**
  \brief Reports the end of a LookupPlayersAndDetails to the game browser's listeners
         (OnLookupPlayersAndDetailsComplete).
  \param game  The game.
  \param err   The Theater error code (0 on success).
*/
// 0x832B8E70
void GameBrowserGameImpl::PlayerListCb(GameBrowserGameImpl *game, const LookupByUserKey *, int err)
{
    mGameBrowser->GetDispatcher()->Dispatch(&GameBrowserListener::OnLookupPlayersAndDetailsComplete, static_cast<GameBrowserGame *>(game), mGameBrowser->TranslateErrorCode(err));
}

/**
  \brief Frees the players and details LookupPlayersAndDetails fetched.
*/
// 0x832B8ED0
void GameBrowserGameImpl::DropPlayersAndDetails()
{
    if (mHasDetails)
    {
        mPlayers.Clear();
        mNextPlayerIndex = 0;
        mPlayerUpdateTid = 0;

        mDetailedArena.Clear();
        mDetailedAttributeMap.Clear();
        mPersistentId.SetGuid("");

        mHasDetails = false;
    }
}

/// Returns the number of players received so far.
// 0x832B8F60
int GameBrowserGameImpl::GetPlayerListCount() const
{
    return mNextPlayerIndex;
}

/**
  \brief Returns a player of the list.
  \param index  The player's index.
  \return       The player, or NULL when the index is out of range.
*/
// 0x832B8F90
GameBrowserPlayer *GameBrowserGameImpl::GetPlayerByIndex(unsigned int index) const
{
    return mPlayers.ElementAt(index);
}

/**
  \brief Finds a player of the list by reference.
  \param pr  The player's reference.
  \return    The player, or NULL when the game has no such player.
*/
// 0x832B8FD0
GameBrowserPlayer *GameBrowserGameImpl::GetPlayerByRef(int pr) const
{
    return mPlayers.Find(pr);
}

/**
  \brief Sorts the players with a compare function; does nothing without one.
  \param compare  Returns a negative number, 0 or a positive number when the first player orders
                  before, with or after the second.
*/
// 0x832B9010
void GameBrowserGameImpl::SortPlayerList(int (*compare)(GameBrowserPlayer *, GameBrowserPlayer *))
{
    if (compare != NULL)
    {
        mPlayers.Sort((CompareFunc)compare);
    }
}

/**
  \brief Sorts the players by sort keys (DefaultPlayerCompare); does nothing without keys.
  \param numFields  The number of sort keys.
  \param fields     The sort keys, most significant first.
*/
// 0x832B9050
void GameBrowserGameImpl::SortPlayerList(int numFields, const PlayerSortField *fields)
{
    if (numFields > 0 && fields != NULL)
    {
        // The sort's compare function is a plain function: it reads the keys from these statics.
        msNumSortFields = numFields;
        msSortFields = fields;
        mPlayers.Sort((CompareFunc)DefaultPlayerCompare);
    }
}

/**
  \brief Compares two players by the sort keys msSortFields: the first key on which they differ
         decides; strings compare only when both players have them (strcmp).
  \param first   The first player.
  \param second  The second player.
  \return        1 when first orders after second, -1 when before (the opposite for a descending
                 key), else the last string comparison (0 when no key tells them apart).
*/
// 0x832B90C8
int GameBrowserGameImpl::DefaultPlayerCompare(GameBrowserPlayer *first, GameBrowserPlayer *second)
{
    int lastResult = 0;

    for (int i = 0; i < msNumSortFields; i++)
    {
        const PlayerSortField *field = &msSortFields[i];
        const char *firstStr = NULL;
        const char *secondStr = NULL;
        lastResult = 0;

        // Fetch the values the key compares.
        switch (field->GetType())
        {
            case PlayerSortField::SORT_NAME:
                firstStr = first->GetName();
                secondStr = second->GetName();
                break;

            case PlayerSortField::SORT_ATTRIBUTE:
                if (field->GetAttributeNamePtr() != NULL)
                {
                    firstStr = first->GetAttribute(field->GetAttributeNamePtr());
                    secondStr = second->GetAttribute(field->GetAttributeNamePtr());
                }
                break;
        }

        // Compare them; equal values fall through to the next key.
        switch (field->GetType())
        {
            case PlayerSortField::SORT_NAME:
            case PlayerSortField::SORT_ATTRIBUTE:
                if (firstStr != NULL && secondStr != NULL)
                {
                    lastResult = strcmp(firstStr, secondStr);
                    if (lastResult > 0)
                    {
                        return field->IsAscendingSort() ? 1 : -1;
                    }
                    else if (lastResult < 0)
                    {
                        return field->IsAscendingSort() ? -1 : 1;
                    }
                }
                break;
        }
    }

    return lastResult;
}

/**
  \brief Reports the game to the Theater server for abuse.
  \param abuseType  The kind of abuse.
  \param reason     The user's description.
*/
// 0x832B92F8
void GameBrowserGameImpl::ReportAbuse(TheaterAbuseType abuseType, const char *reason)
{
    char buf[512];
    Transaction ft1(buf, sizeof(buf));

    // Player reference 0: the report is about the game, not one of its players.
    ServiceHubImpl::Instance()->GetTheaterService()->ReportAbuse(&ft1, mLobbyRef, mGameRef, 0, abuseType, reason);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);
}

} // namespace Fesl
