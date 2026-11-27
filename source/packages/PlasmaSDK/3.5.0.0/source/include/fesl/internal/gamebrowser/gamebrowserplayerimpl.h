// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserPlayerImpl: the implementation of a game browser player.

#ifndef FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERPLAYERIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERPLAYERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/gamebrowser/gamebrowserplayer.h"
#include "fesl/internal/attributemapimpl.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/util.h"

namespace Fesl {

class AttributeMap;
class GameBrowserImpl;

/// A player of a listed game, set from the theater's player data: lobby, game and player references,
/// user id, and the name and non-empty attributes copied into an arena sized for them beforehand
/// (CalculateArenaSize).
class GameBrowserPlayerImpl : public GameBrowserPlayer
{
    GameBrowserImpl *mGameBrowser;
    int mLobbyRef;
    int mGameRef;
    int mPlayerRef;
    __int64 mUserId;
    AllocationArena mArena;
    ConstStringMapAttributeMap mAttributeMap;
    char *mName;

public:
    virtual ~GameBrowserPlayerImpl();

    virtual const char *GetName() const;

    virtual int GetPlayerRef() const;

    virtual __int64 GetUserId() const;

    virtual const char *GetAttribute(const char *name) const;

    // 0x832CA1D8
    virtual const AttributeMap *GetAttributes() const
    {
        return &mAttributeMap;
    }

    virtual void ReportAbuse(TheaterAbuseType abuseType, const char *reason);

    GameBrowserPlayerImpl();

    void Clear();

    void SetData(TheaterPlayerDataResult *pdr, GameBrowserImpl *gb);

    void CalculateArenaSize(TheaterPlayerDataResult *pdr);

    // 0x832CBF98
    int GetOrdering()
    {
        return mPlayerRef;
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERPLAYERIMPL_H
