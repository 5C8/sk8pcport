// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserPlayerImpl: a player of a game the game browser lists, with its attributes.

#include "fesl/internal/gamebrowser/gamebrowserimpl.h"
#include "fesl/internal/gamebrowser/gamebrowserplayerimpl.h"
#include "fesl/internal/servicehubimpl.h"

namespace Fesl {

/**
  \brief Creates an empty player.
*/
// 0x832BC088
GameBrowserPlayerImpl::GameBrowserPlayerImpl()
{
    Clear();
}

/**
  \brief Destroys the player, its attributes and their strings.
*/
// 0x832BC0F0
GameBrowserPlayerImpl::~GameBrowserPlayerImpl()
{
    Clear();
}

/**
  \brief Forgets the player's game browser, name and references.
*/
// 0x832BC148
void GameBrowserPlayerImpl::Clear()
{
    mGameBrowser = NULL;
    mName = NULL;
    mLobbyRef = 0;
    mGameRef = 0;
    mPlayerRef = 0;
}

/**
  \brief Takes the player's data from a Theater player answer.
  \param pdr  The player data the Theater server sent.
  \param gb   The game browser the player belongs to.
*/
// 0x832BC1A8
void GameBrowserPlayerImpl::SetData(TheaterPlayerDataResult *pdr, GameBrowserImpl *gb)
{
    mGameBrowser = gb;
    mLobbyRef = pdr->GetLobbyId();
    mGameRef = pdr->GetGameId();
    mPlayerRef = pdr->GetPlayerId();
    mUserId = pdr->GetUserId();

    // The name and the attribute strings live in the arena, sized for them in one allocation.
    CalculateArenaSize(pdr);
    mArena.Preallocate();
    mName = mArena.CopyString(pdr->GetName());

    // Copy the attributes with a value into the arena; the map then only refers to the copies.
    char key[64];
    char value[64];
    const AttributeMap *map = pdr->GetPlayerAttributes();
    mAttributeMap.Clear();
    mAttributeMap.Reserve(map->GetAttributeCount());

    void *itr = map->GetFirstKeyPos();
    while (map->GetNextKey(itr, key, sizeof(key)))
    {
        map->GetString(key, value, sizeof(value));
        if (value[0] != '\0')
        {
            const char *cpyKey = mArena.CopyString(key);
            const char *cpyVal = mArena.CopyString(value);
            mAttributeMap.SetString(cpyKey, cpyVal);
        }
    }
    mAttributeMap.SetReadOnly(true);
}

/**
  \brief Reserves arena space for the strings SetData copies: the name and every attribute with
         a value.
  \param pdr  The player data the Theater server sent.
*/
// 0x832BC3A0
void GameBrowserPlayerImpl::CalculateArenaSize(TheaterPlayerDataResult *pdr)
{
    char key[64];
    char value[64];

    mArena.ReserveStringSpace(pdr->GetName());

    const AttributeMap *map = pdr->GetPlayerAttributes();
    void *itr = map->GetFirstKeyPos();
    while (map->GetNextKey(itr, key, sizeof(key)))
    {
        map->GetString(key, value, sizeof(value));
        if (value[0] != '\0')
        {
            mArena.ReserveStringSpace(key);
            mArena.ReserveStringSpace(value);
        }
    }
}

/**
  \brief Destroys the player interface.
*/
// 0x832BC4B8
GameBrowserPlayer::~GameBrowserPlayer()
{
}

// 0x832BC4E8
const char *GameBrowserPlayerImpl::GetName() const
{
    return mName;
}

// 0x832BC518
int GameBrowserPlayerImpl::GetPlayerRef() const
{
    return mPlayerRef;
}

// 0x832BC548
__int64 GameBrowserPlayerImpl::GetUserId() const
{
    return mUserId;
}

// 0x832BC578
const char *GameBrowserPlayerImpl::GetAttribute(const char *name) const
{
    return mAttributeMap.GetString(name);
}

/**
  \brief Reports the player to the Theater server for abuse.
  \param abuseType  The kind of abuse.
  \param reason     The user's description.
*/
// 0x832BC5C8
void GameBrowserPlayerImpl::ReportAbuse(TheaterAbuseType abuseType, const char *reason)
{
    char buf[512];
    Transaction ft1(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetTheaterService()->ReportAbuse(&ft1, mLobbyRef, mGameRef, mPlayerRef, abuseType, reason);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);
}

} // namespace Fesl
