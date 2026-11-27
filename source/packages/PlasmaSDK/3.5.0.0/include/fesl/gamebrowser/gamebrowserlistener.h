// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameBrowserListener: callbacks of the game browser.

#ifndef FESL_GAMEBROWSER_GAMEBROWSERLISTENER_H
#define FESL_GAMEBROWSER_GAMEBROWSERLISTENER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/gamemanager/gamemanagertypes.h"

namespace Fesl {

class AttributeMap;
class GameBrowserGame;
class GameBrowserLobby;
class GameManagerCreateGameParamsEx;
class LookupByUserKey;

/// Callbacks of the game browser (registered with GameBrowser::AddListener): completion of the lobby list, active
/// player count, game list, game data, ping, player and detail lookup, refresh and game lookup requests, and the
/// progress of a Play Now session (started, cancelled, status, join, list or create a game, debug text).
class GameBrowserListener
{
public:
    // 0x82CBDCD0
    virtual ~GameBrowserListener()
    {
    }

    virtual void OnLobbyList(int err) = 0;

    virtual void OnTotalActivePlayerCount(int count, int err) = 0;

    virtual void OnLobbyActivePlayerCount(GameBrowserLobby *lobby, int err) = 0;

    virtual void OnGameList(GameBrowserLobby *lobby, int err) = 0;

    virtual void OnGameData(GameBrowserGame *game, int err) = 0;

    virtual void OnGamePing(int lr, int gr) = 0;

    virtual void OnLookupPlayersAndDetailsComplete(GameBrowserGame *game, int err) = 0;

    virtual void OnRefreshGameComplete(GameBrowserGame *game, int err) = 0;

    virtual void OnLookupGameComplete(GameBrowserGame *game, const LookupByUserKey *key, int err) = 0;

    virtual void OnPlayNowStarted(int err) = 0;

    virtual void OnPlayNowCancelled(int err, PlayNowCancelReason reason, const AttributeMap *attributes) = 0;

    virtual void OnPlayNowStatus(const AttributeMap *attributes) = 0;

    virtual void OnPlayNowJoinGame(int lobby, int game, const AttributeMap *customAttributes, float matchQuality) = 0;

    virtual void OnPlayNowListGames(int availableServerCount, const AttributeMap *customAttributes) = 0;

    virtual void OnPlayNowCreateGame(const GameManagerCreateGameParamsEx *newGameParams, const AttributeMap *attributes, float matchQuality) = 0;

    virtual void OnPlayNowDebugMessage(const char *message) = 0;
};

} // namespace Fesl

#endif // FESL_GAMEBROWSER_GAMEBROWSERLISTENER_H
