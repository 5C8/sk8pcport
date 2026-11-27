// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameBrowserPlayer: interface of a player in a game of the game browser.

#ifndef FESL_GAMEBROWSER_GAMEBROWSERPLAYER_H
#define FESL_GAMEBROWSER_GAMEBROWSERPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/theatertypes.h"

namespace Fesl {

class AttributeMap;

/// Interface of a player of a listed game (implemented by GameBrowserPlayerImpl): name, player
/// reference, user id, attributes, and reporting the player for abuse.
class GameBrowserPlayer
{
public:
    virtual ~GameBrowserPlayer();

    virtual const char *GetName() const = 0;

    virtual int GetPlayerRef() const = 0;

    virtual __int64 GetUserId() const = 0;

    virtual const char *GetAttribute(const char *name) const = 0;

    virtual const AttributeMap *GetAttributes() const = 0;

    virtual void ReportAbuse(TheaterAbuseType abuseType, const char *reason) = 0;
};

} // namespace Fesl

#endif // FESL_GAMEBROWSER_GAMEBROWSERPLAYER_H
