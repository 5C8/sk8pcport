// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameBrowserGame: interface of a game listed by the game browser, and PlayerSortField.

#ifndef FESL_GAMEBROWSER_GAMEBROWSERGAME_H
#define FESL_GAMEBROWSER_GAMEBROWSERGAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/theatertypes.h"

namespace Fesl {

class AttributeMap;
class GameBrowserPlayer;
class Guid;
class PlayerSortField;

/// Interface of a game the game browser lists (implemented by GameBrowserGameImpl): its name, lobby and game
/// references, persistent id, creator, protocol version, player capacities and counts per player type, password and
/// favorite flags, host, ping, join mode and attributes; on request its players and detailed attributes, which can be
/// sorted, and abuse reports. GetPlayNowFit is how well the game matched a Play Now search.
class GameBrowserGame
{
public:
    virtual ~GameBrowserGame();

    virtual void Refresh() = 0;

    virtual const char *GetName() const = 0;

    virtual int GetLobbyRef() const = 0;

    virtual int GetGameRef() const = 0;

    virtual const Guid *GetPersistentId() const = 0;

    virtual const char *GetCreator() const = 0;

    virtual const char *GetGameProtocolVersion() const = 0;

    virtual unsigned int GetPlayerTypeCapacity(GamePlayerType playerType) const = 0;

    virtual unsigned int GetPlayerTypeCount(GamePlayerType playerType) const = 0;

    virtual unsigned int GetJoiningPlayerCount() const = 0;

    virtual unsigned int GetQueuedPlayerCount() const = 0;

    virtual bool IsPasswordRequired() const = 0;

    virtual bool IsFavorite() const = 0;

    virtual int GetFavoritePlayerCount() const = 0;

    virtual __int64 GetHostPlayerUserId() const = 0;

    virtual int GetPing() const = 0;

    virtual void MeasurePing() = 0;

    virtual TheaterJoinMode GetJoinMode() const = 0;

    virtual const char *GetAttribute(const char *name) const = 0;

    virtual const AttributeMap *GetAttributes() const = 0;

    virtual void LookupPlayersAndDetails() = 0;

    virtual bool HasPlayersAndDetails() const = 0;

    virtual void DropPlayersAndDetails() = 0;

    virtual const char *GetDetailedAttribute(const char *name) const = 0;

    virtual const AttributeMap *GetDetailedAttributes() const = 0;

    virtual int GetPlayerListCount() const = 0;

    virtual GameBrowserPlayer *GetPlayerByIndex(unsigned int index) const = 0;

    virtual GameBrowserPlayer *GetPlayerByRef(int pr) const = 0;

    virtual void SortPlayerList(int (*compare)(GameBrowserPlayer *, GameBrowserPlayer *)) = 0;

    virtual void SortPlayerList(int numFields, const PlayerSortField *fields) = 0;

    virtual void ReportAbuse(TheaterAbuseType abuseType, const char *reason) = 0;

    virtual float GetPlayNowFit() const = 0;
};

/// One key of a player list sort (GameBrowserGame::SortPlayerList): sort by name or by an attribute, ascending or
/// descending.
class PlayerSortField
{
public:
    enum Type
    {
        SORT_NAME = 0,
        SORT_ATTRIBUTE = 1,
    };

private:
    PlayerSortField::Type mType;
    bool mSortAscending;
    const char *mAttrName;

public:
    PlayerSortField();

    PlayerSortField(PlayerSortField::Type type, bool sortAscending, const char *attrName);

    void SetType(PlayerSortField::Type type);

    PlayerSortField::Type GetType() const;

    void SetAscendingSort(bool sortAscending);

    // 0x832C9980
    bool IsAscendingSort() const
    {
        return mSortAscending;
    }

    void SetAttributeNamePtr(const char *attrName);

    // 0x832C99B0
    const char *GetAttributeNamePtr() const
    {
        return mAttrName;
    }
};

// 0x832C9950
inline PlayerSortField::Type PlayerSortField::GetType() const
{
    return mType;
}

} // namespace Fesl

#endif // FESL_GAMEBROWSER_GAMEBROWSERGAME_H
