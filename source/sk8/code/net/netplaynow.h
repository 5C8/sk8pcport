// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::PlayNowManager: the quick match ("play now") request of the online game.

#ifndef NET_NETPLAYNOW_H
#define NET_NETPLAYNOW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netinterfaces.h"
#include "netlisteners.h"
#include "netmessages.h"

namespace Fesl {

class PlayNowOptions;

} // namespace Fesl

namespace Sk8 {
namespace Net {

struct PlayNowSettings;

/// Quick match ("play now") of the online game (76 bytes). StartPlayNow keeps the protocol name, the type (PlayNowType:
/// create game, find existing game or find server), the filters, the integer and string preferences and the player limit,
/// builds a Fesl::PlayNowOptions from them (SetupOptions, SetupFilters, SetupIntegerPreferences, SetupStringPreferences)
/// and starts it on the Plasma game browser; CancelPlayNow cancels it. As the game browser listener it turns the browser's
/// callbacks (started with an error, cancelled, join game) into events for the event broadcaster and cleans up;
/// OnPlayNowDebugMessage prints to the "Plasma" channel.
class PlayNowManager : public DefGameBrowserListener
{
    const PlayNowSettings &mSettings;
    Fesl::PlayNowOptions *mPlayNowOptions;
    const char *mProcotol;
    PlayNowType mPlayNowType;
    eastl::vector<Ptr<IPlayNowFilter>,eastl::allocator> mPlayNowFilters;
    eastl::vector<Ptr<IPlayNowIntegerPreference>,eastl::allocator> mPlayNowIntegerPrefs;
    eastl::vector<Ptr<IPlayNowStringPreference>,eastl::allocator> mPlayNowStringPrefs;
    int mMaxPlayers;

public:
    PlayNowManager(const PlayNowSettings &settings, IEventBroadcaster *broadcaster);

    virtual ~PlayNowManager();

    void StartPlayNow(const char *proc, PlayNowType type, const eastl::vector<Ptr<IPlayNowFilter>,eastl::allocator> &filters, const eastl::vector<Ptr<IPlayNowIntegerPreference>,eastl::allocator> &intPrefs, const eastl::vector<Ptr<IPlayNowStringPreference>,eastl::allocator> &strPrefs, int maxplayers);

    void CancelPlayNow();

protected:
    virtual void OnPlayNowStarted(int err);

    virtual void OnPlayNowCancelled(int err, Fesl::PlayNowCancelReason reason, const Fesl::AttributeMap *attributes);

    virtual void OnPlayNowJoinGame(int lobby, int game, const Fesl::AttributeMap *customAttributes, float matchQuality);

    virtual void OnPlayNowDebugMessage(const char *message);

private:
    void SetupOptions();

    void SetupFilters();

    void SetupIntegerPreferences();

    void SetupStringPreferences();

    void Cleanup();

    void PrintPlayNowOptions();
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETPLAYNOW_H
