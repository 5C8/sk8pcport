// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameBrowserPinger: measures the latency to the game browser's ping sites and to games (ProtoPing).

#ifndef FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERPINGER_H
#define FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERPINGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/internal/theaterservice.h"
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/internal/idler.h"

struct DirtyAddrT;
struct ProtoPingRefT;

namespace Fesl {

class Address;
class GameBrowserImpl;
class GameBrowserPinger;
class Transaction;

/// A ping site of the game browser: its name, type, address string (for an IP site converted to the IP address, or
/// looked up by name; for an Xbox LIVE site a service id) and the latency last measured to it (-1 until then).
class GameBrowserPingSiteImpl : public GameBrowserPingSite, public HeapStore
{
    GameBrowserPinger *mPinger;
    char mName[64];
    int mMeasuredLatency;
    GameBrowserPingSiteType mType;
    union
    {
        unsigned int sid;
        unsigned int ip;
    } mConvertedAddress;
    char mHostname[64];
    Functor2<int,int> namingCb;

public:
    virtual ~GameBrowserPingSiteImpl();

    // 0x832C9ED8
    virtual const char *GetName() const
    {
        return mName;
    }

    // 0x832C9F08
    virtual GameBrowserPingSiteType GetType() const
    {
        return mType;
    }

    // 0x832C9F38
    virtual const char *GetAddressString() const
    {
        return mHostname;
    }

    // 0x832C9F68
    virtual int GetLatency() const
    {
        return mMeasuredLatency;
    }

    // 0x832C9F98
    virtual void SetLatency(int millis)
    {
        mMeasuredLatency = millis;
    }

    GameBrowserPingSiteImpl(GameBrowserPinger *pinger, const char *name, const char *address, GameBrowserPingSiteType type);

    void Ping();

    // 0x832CA178
    unsigned int GetSID() const
    {
        return mConvertedAddress.sid;
    }

private:
    // Not copyable: declared, never defined.
    GameBrowserPingSiteImpl(const GameBrowserPingSiteImpl &);

    GameBrowserPingSiteImpl &operator=(const GameBrowserPingSiteImpl &);

    void NameLookupCompleteCb(int port, int address);
};

/// Pings the game browser's ping sites (their list comes from a server transaction, OnGetPingSites) and games through
/// ProtoPing, with a queue of pending requests (at most 128): Idle matches the ProtoPing responses to them, reports
/// each latency to the ping site or to the game (by lobby and game reference) and times requests out after 5 seconds.
class GameBrowserPinger : public Idler, public HeapStore
{
public:
    /// What a ping request is for: the lobby and game reference of the pinged game.
    struct PingUserData
    {
        int mLR;
        int mGR;
    };

    /// A ping waiting for its response: ProtoPing sequence number (negative when nothing was sent: Idle then reports
    /// mFakePingValue at once, unless it is negative too), the time it was sent, its user data and the ping site it
    /// measures (NULL when it pings a game).
    struct PendingPingRequest : public HeapStore
    {
        int mSequenceNumber;
        int mFakePingValue;
        unsigned long mTimeStamp;
        GameBrowserPinger::PingUserData mUserData;
        GameBrowserPingSiteImpl *mPingSite;

        PendingPingRequest();
    };

    typedef plasma_eastl::vector<GameBrowserPingSiteImpl *,plasma_eastl::allocator> PingSites;
private:
    plasma_eastl::vector<GameBrowserPingSiteImpl *,plasma_eastl::allocator> mPingSites;
    GameBrowserImpl *mGameBrowser;
    ProtoPingRefT *mProtoPingRef;
    GameBrowserPinger::PendingPingRequest *mPendingQueue;
    int mNumPendingRequests;
    Functor1<bool> mInitRefreshCb;
    int mMinSitesToPing;

public:
    GameBrowserPinger(GameBrowserImpl *browser);

    virtual ~GameBrowserPinger();

    void Initialize(Functor1<bool> *cb);

    void Shutdown();

    void InitiatePing(Address *address, int lr, int gr);

    virtual void Idle(unsigned long currentTime);

    void RefreshPingSiteLatencies();

    // 0x832C7C60
    unsigned int GetPingSiteCount() const
    {
        return mPingSites.size();
    }

    // 0x832CA060
    virtual GameBrowserPingSiteImpl *GetPingSiteByIndex(unsigned int index) const
    {
        if (index >= mPingSites.size())
            return NULL;

        return mPingSites[index];
    }

private:
    // GameBrowserPingSiteImpl::Ping sends its pings through InitiatePingInternal (friends are not in the PDB).
    friend class GameBrowserPingSiteImpl;

    void AddQueueEntry(int sequence, GameBrowserPinger::PingUserData *userdata, GameBrowserPingSiteImpl *pingSite, int fakePingValue);

    void RemoveQueueEntry(int index);

    void SetNumPendingRequests(int numRequests);

    void InitiatePingInternal(unsigned int serviceId, GameBrowserPinger::PingUserData *userdata, GameBrowserPingSiteImpl *pingSite);

    void InitiatePingInternal(DirtyAddrT *dsaddress, GameBrowserPinger::PingUserData *userdata, GameBrowserPingSiteImpl *pingSite);

    void HandlePingResponse(GameBrowserPinger::PendingPingRequest &request, int dsPing);

    void OnGetPingSites(Transaction *res, void *formal);

    void ClearPingSitesContainer();
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_GAMEBROWSERPINGER_H
