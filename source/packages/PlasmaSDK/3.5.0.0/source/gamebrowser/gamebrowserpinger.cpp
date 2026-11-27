// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameBrowserPinger and its ping sites: latency measurement through DirtySock ProtoPing.

#include "dirtyaddr.h"
#include "protoping.h"
#include "fesl/gamebrowser/gamebrowserlobby.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/addressimpl.h"
#include "fesl/internal/connectservice.h"
#include "fesl/internal/gamebrowser/gamebrowserimpl.h"
#include "fesl/internal/gamemanager/gamemanagerimpl.h"
#include "fesl/internal/naming.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/telemetrymanager.h"
#include "fesl/threads.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

enum
{
    kMaxPendingRequests = 128,          // size of the pending ping queue
    kPingTimeoutMillis = 5000,          // a ping without an answer after this long times out
    kGetPingSitesTimeoutMillis = 10000, // timeout of the GetPingSites transaction
    kPingSiteLatencyFailed = -99        // a ping site's latency when its ping could not be sent
};

/// Destroys the ping site interface.
// 0x832BA2F8
GameBrowserPingSite::~GameBrowserPingSite()
{
}

/**
  \brief Creates a ping site. An IP site's address is converted to its IP address here (0 when
         it is a host name, which Ping looks up); an Xbox LIVE site's service id is read by Ping.
*/
// 0x832BA328
GameBrowserPingSiteImpl::GameBrowserPingSiteImpl(GameBrowserPinger *pinger, const char *name, const char *address, GameBrowserPingSiteType type)
{
    Utilities::StringCopy(mName, sizeof(mName), name);
    Utilities::StringCopy(mHostname, sizeof(mHostname), address);
    mType = type;
    mPinger = pinger;
    mMeasuredLatency = kGamePingNotMeasured;

    if (mType == PINGSITE_TYPE_IP)
    {
        InternetAddress ipaddress;
        ipaddress.SetIpAndPort(address, 0);
        mConvertedAddress.ip = ipaddress.GetAddress();
    }
    else if (mType == PINGSITE_TYPE_XBLSID)
    {
        mConvertedAddress.sid = 0;
    }
}

/// Destroys the ping site.
// 0x832BA470
GameBrowserPingSiteImpl::~GameBrowserPingSiteImpl()
{
}

/**
  \brief Sends a ping to the site: an IP site by its address (looked up by name first when it has
         none yet), an Xbox LIVE site by its service id. A site of another type gets
         kPingSiteLatencyFailed.
*/
// 0x832BA4A8
void GameBrowserPingSiteImpl::Ping()
{
    switch (mType)
    {
        case PINGSITE_TYPE_IP:
            if (mConvertedAddress.ip != 0)
            {
                DirtyAddrT dsaddress;
                if (DirtyAddrFromHostAddr(&dsaddress, &mConvertedAddress) == 0)
                {
                    FESL_VERIFY(false && "Error, bad address.");
                    mMeasuredLatency = kPingSiteLatencyFailed;
                }

                GameBrowserPinger::PingUserData userdata = { 0, 0 };  // a ping site's ping belongs to no game
                mPinger->InitiatePingInternal(&dsaddress, &userdata, this);
            }
            else
            {
                MakeFunctor(namingCb, this, &GameBrowserPingSiteImpl::NameLookupCompleteCb);
                Naming *naming = ServiceHubImpl::Instance()->GetNaming();
                naming->GetAddress(mHostname, 0, namingCb);
            }
            break;

        case PINGSITE_TYPE_XBLSID:
        {
            sscanf(mHostname, "%x", &mConvertedAddress.sid);
            GameBrowserPinger::PingUserData userdata = { 0, 0 };
            mPinger->InitiatePingInternal(mConvertedAddress.sid, &userdata, this);
            break;
        }

        default:
            mMeasuredLatency = kPingSiteLatencyFailed;
            break;
    }
}

/// Takes the IP address the host name lookup (Ping) found and pings the site with it.
// 0x832BA688
void GameBrowserPingSiteImpl::NameLookupCompleteCb(int port, int address)
{
    FESL_VERIFY(mType == PINGSITE_TYPE_IP);
    mConvertedAddress.ip = address;
    Ping();
}

/**
  \brief Creates an empty queue entry: nothing sent, no fake ping value, no site.
*/
// 0x832BA728
GameBrowserPinger::PendingPingRequest::PendingPingRequest()
    : mSequenceNumber(0),
      mFakePingValue(-1),
      mTimeStamp(0),
      mPingSite(NULL)
{
}

/**
  \brief Creates the pinger of a game browser; Initialize starts it.
  \param browser  The game browser.
*/
// 0x832BA788
GameBrowserPinger::GameBrowserPinger(GameBrowserImpl *browser)
{
    mGameBrowser = browser;
    mProtoPingRef = NULL;
    mPendingQueue = NULL;
    mNumPendingRequests = 0;
    mMinSitesToPing = 0;
    // mInitRefreshCb starts empty; Initialize sets it.
}

/**
  \brief Destroys the pinger. Shutdown must have stopped it: no ProtoPing module, no queue, no
         pending request and no ping site are left.
*/
// 0x832BA848
GameBrowserPinger::~GameBrowserPinger()
{
    // What Shutdown releases.
    FESL_VERIFY(mProtoPingRef == 0);
    FESL_VERIFY(mPendingQueue == 0);
    FESL_VERIFY(mNumPendingRequests == 0);
    FESL_VERIFY(mPingSites.empty());
}

/**
  \brief Starts the pinger: allocates the request queue, creates the ProtoPing module and, when
         there is a callback, asks the connect service for the ping sites, which are then pinged.
  \param cb  Called with true once enough sites answered (or false once too many timed out), or
             NULL.
*/
// 0x832BAA00
void GameBrowserPinger::Initialize(Functor1<bool> *cb)
{
    mPendingQueue = new PendingPingRequest[kMaxPendingRequests];
    memset(mPendingQueue, 0, kMaxPendingRequests * sizeof(PendingPingRequest));
    mNumPendingRequests = 0;

    if (cb != NULL)
        mInitRefreshCb = *cb;
    else
        mInitRefreshCb.Clear();

    mProtoPingRef = ProtoPingCreate(0);
    if (mProtoPingRef == NULL)
    {
        FESL_VERIFY(false && "Error, ProtoPingCreate failed.");
    }

    if (mInitRefreshCb.IsValid())
    {
        char txnbuf[128];
        Transaction ft(txnbuf, sizeof(txnbuf));
        ConnectService *connserv = ServiceHubImpl::Instance()->GetConnectService();
        connserv->GetPingSites(&ft);
        // Nonblock<T> is a Transactor member that TransactorImpl's own Nonblock overloads hide.
        connserv->GetTransactor()->Transactor::Nonblock(&ft, this, &GameBrowserPinger::OnGetPingSites, NULL, kGetPingSitesTimeoutMillis);
    }
}

/**
  \brief Receives the ping sites: replaces the site list and pings every site. With no sites the
         initial callback is called at once (with true).
  \param res  The GetPingSites transaction.
*/
// 0x832BAC60
void GameBrowserPinger::OnGetPingSites(Transaction *res, void *)
{
    ClearPingSitesContainer();

    if (res->GetErrorCode() == 0)
    {
        ConnectGetPingSitesResult sites(res);
        char name[64];
        char address[64];
        GameBrowserPingSiteType type;

        mPingSites.reserve(sites.GetCount());
        while (sites.GetNextPingSite(name, sizeof(name), address, sizeof(address), &type))
        {
            // The pinger owns the sites (ClearPingSitesContainer deletes them).
            GameBrowserPingSiteImpl *site = new GameBrowserPingSiteImpl(this, name, address, type);
            mPingSites.push_back(site);
        }

        mMinSitesToPing = sites.GetMinSitesToPing();
        if (mPingSites.size() != 0)
            RefreshPingSiteLatencies();
    }
    else
    {
        Debug::Instance()->Logf(128, "GameBrowserPinger: OnGetPingSites error (%d)\n", res->GetErrorCode());
    }

    // Without sites no ping answers and Idle would never call the callback: report success now.
    if (mPingSites.size() == 0 && mInitRefreshCb.IsValid())
    {
        mInitRefreshCb(true);
        mInitRefreshCb.Clear();
    }
}

/**
  \brief Stops the pinger: cancels its transactions, drops the pending pings and the ping sites
         and destroys the ProtoPing module.
*/
// 0x832BAE28
void GameBrowserPinger::Shutdown()
{
    // A cancelled GetPingSites transaction never reaches OnGetPingSites.
    ServiceHubImpl::Instance()->GetConnectService()->GetTransactor()->CancelByTransactorObject(this);

    // The pinger idles only while pings are pending (SetNumPendingRequests).
    if (mNumPendingRequests > 0)
        mGameBrowser->GetServiceHubImpl()->RemoveIdler(this);

    if (mPendingQueue != NULL)
    {
        delete[] mPendingQueue;
        mPendingQueue = NULL;
    }

    mNumPendingRequests = 0;
    ClearPingSitesContainer();

    if (mProtoPingRef != NULL)
    {
        ProtoPingDestroy(mProtoPingRef);
        mProtoPingRef = NULL;
    }
}

/**
  \brief Deletes the ping sites, with the pending pings that would report to them.
*/
// 0x832BAF48
void GameBrowserPinger::ClearPingSitesContainer()
{
    for (PingSites::iterator it = mPingSites.begin(), endIt = mPingSites.end(); it != endIt; ++it)
    {
        GameBrowserPingSiteImpl *site = *it;

        // RemoveQueueEntry moves the later requests up, so the request after a removed one is
        // not checked.
        for (int i = 0; i < mNumPendingRequests; ++i)
        {
            if (mPendingQueue[i].mPingSite == site)
                RemoveQueueEntry(i);
        }
        delete site;
    }

    mPingSites.clear();
}

/**
  \brief Pings a game. A game at the local machine's own external address gets 1 ms and a game
         on an Xbox LIVE service the latency of the ping site of that service, without a ping.
  \param address  The game's address.
  \param lr       The game's lobby reference.
  \param gr       The game's game reference.

  Every outcome goes through the pending queue, so Idle reports it to the game.
*/
// 0x832BB090
void GameBrowserPinger::InitiatePing(Address *address, int lr, int gr)
{
    if (mProtoPingRef == NULL)
    {
        FESL_VERIFY(false && "Error, proto ping not created.");
        return;
    }

    if (mNumPendingRequests == kMaxPendingRequests)
    {
        FESL_VERIFY(false && "Error, too many ping requests.");
        return;
    }

    // The game the result belongs to (HandlePingResponse and Idle report to it).
    PingUserData userdata;
    userdata.mGR = gr;
    userdata.mLR = lr;

    if (address->GetType() == AddressInternetPair)
    {
        // A host at the local machine's own external address is this machine (or one behind the
        // same NAT): no ping, the request reports 1 ms.
        InternetAddressPair *pair = static_cast<InternetAddressPair *>(address);
        if (pair->GetExternalAddress()->GetAddress() ==
            static_cast<const GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->GetExternalAddress()->GetAddress())
        {
            AddQueueEntry(-1, &userdata, NULL, 1);
            return;
        }
    }
    else if (address->GetType() == AddressSID)
    {
        // A game on an Xbox LIVE service (a server behind it): the latency of the ping site of
        // that service, without a ping.
        PingSites::iterator it;
        PingSites::iterator endIt;
        for (it = mPingSites.begin(), endIt = mPingSites.end(); it != endIt; ++it)
        {
            GameBrowserPingSiteImpl *site = *it;
            if (site->GetType() == PINGSITE_TYPE_XBLSID)
            {
                if (site->GetSID() == static_cast<SIDAddress *>(address)->GetServiceId())
                {
                    // Sequence -1: Idle reports the fake ping value at once.
                    AddQueueEntry(-1, &userdata, NULL, site->GetLatency());
                    return;
                }
            }
        }
    }

    // Any other game: a ProtoPing request to its address.
    DirtyAddrT dsaddress;
    if (!Utilities::FeslAddressToDirtySockAddress(address, &dsaddress))
    {
        FESL_VERIFY(false && "Error, bad address.");
        return;
    }
    InitiatePingInternal(&dsaddress, &userdata, NULL);
}

/**
  \brief Sends a ping to an address and queues it (with sequence -1 when it could not be sent).
  \param dsaddress  The address.
  \param pingSite   The pinged site, or NULL for a game.
*/
// 0x832BB378
void GameBrowserPinger::InitiatePingInternal(DirtyAddrT *dsaddress, GameBrowserPinger::PingUserData *userdata, GameBrowserPingSiteImpl *pingSite)
{
    int sequence = -1;
    if (mProtoPingRef != NULL)
        sequence = ProtoPingRequest(mProtoPingRef, dsaddress, NULL, 0, 0, 0);
    else
        FESL_VERIFY(false && "Error: GameBrowserPinger::InitiatePingInternal cannot ping site, as mProtoPingRef is NULL");
    AddQueueEntry(sequence, userdata, pingSite, -1);
}

/**
  \brief Sends a ping to an Xbox LIVE service and queues it (with sequence -1 when it could not
         be sent).
  \param serviceId  The service id.
  \param userdata   The lobby and game reference of the pinged game.
*/
// 0x832BB458
void GameBrowserPinger::InitiatePingInternal(unsigned int serviceId, GameBrowserPinger::PingUserData *userdata, GameBrowserPingSiteImpl *pingSite)
{
    int sequence = -1;
    if (mProtoPingRef != NULL)
    {
        sequence = ProtoPingRequestServer(mProtoPingRef, serviceId, NULL, 0, 0, 0);
        Debug::Instance()->Logf(1024, "ping site [%x] sequence [%d]\n", serviceId, sequence);
    }
    else
    {
        FESL_VERIFY(false && "Error: GameBrowserPinger::InitiatePingInternal cannot ping site, as mProtoPingRef is NULL");
    }
    AddQueueEntry(sequence, userdata, pingSite, -1);
}

/**
  \brief Runs while pings are pending:
         - reports the requests that sent nothing (their fake ping value),
         - matches the ProtoPing responses to the queue and reports them,
         - times out the requests older than kPingTimeoutMillis,
         - while Initialize's callback waits, calls it once enough ping sites answered or too
           many failed.
  \param currentTime  The current time in milliseconds.
*/
// 0x832BB570
void GameBrowserPinger::Idle(unsigned long currentTime)
{
    int counter = 0;

    // Requests that sent nothing: report their fake ping value (if any) at once. RemoveQueueEntry
    // moves the next request to counter, so counter only advances past the requests kept.
    while (counter < mNumPendingRequests)
    {
        PendingPingRequest &request = mPendingQueue[counter];
        if (request.mSequenceNumber < 0)
        {
            if (request.mFakePingValue > -1)
                HandlePingResponse(request, request.mFakePingValue);
            RemoveQueueEntry(counter);
        }
        else
        {
            ++counter;
        }
    }

    // Without the ProtoPing module (Initialize failed) there are no responses to read.
    if (mProtoPingRef != NULL)
    {
        // ProtoPingResponse leaves uSeqn at 0xffff when no response is left.
        ProtoPingResponseT response;
        memset(&response, 0, sizeof(response));
        response.uSeqn = 0xffff;
        ProtoPingResponse(mProtoPingRef, NULL, NULL, &response);

        while (response.uSeqn != 0xffff)
        {
            // Each response answers the request with its sequence number.
            for (counter = 0; counter < mNumPendingRequests; ++counter)
            {
                PendingPingRequest &request = mPendingQueue[counter];
                if (request.mSequenceNumber == response.uSeqn)
                {
                    HandlePingResponse(request, response.iPing);
                    RemoveQueueEntry(counter);
                    break;
                }
            }

            memset(&response, 0, sizeof(response));
            response.uSeqn = 0xffff;
            ProtoPingResponse(mProtoPingRef, NULL, NULL, &response);
        }
    }

    // The queue is in send order: time out the requests at its head that are too old. (After
    // RemoveQueueEntry the entry at counter is the next request, which the log line and the next
    // pass of the loop see.)
    unsigned long cutoff = currentTime - kPingTimeoutMillis;
    for (counter = 0; counter < mNumPendingRequests && mPendingQueue[counter].mTimeStamp < cutoff; ++counter)
    {
        // A game's ping times out here; it is looked up again by its references, since the game
        // list may have changed since the ping was sent.
        PingUserData *userData = &mPendingQueue[counter].mUserData;
        GameBrowserLobby *lobby = mGameBrowser->GetLobbyByRef(userData->mLR);
        if (lobby != NULL)
        {
            GameBrowserGameImpl *game =
                static_cast<GameBrowserGameImpl *>(lobby->GetGameList()->GetGameByRef(userData->mGR));
            if (game != NULL)
            {
                game->SetPing(kGamePingTimedOut);
                mGameBrowser->GetDispatcher()->Dispatch(&GameBrowserListener::OnGamePing,
                                                        userData->mLR, userData->mGR);
            }
        }

        // A ping site keeps its latency (ProtoPing reports a site's timeout itself, as iPing -1,
        // through HandlePingResponse); the timeout is only logged.
        RemoveQueueEntry(counter);
        if (mPendingQueue[counter].mPingSite != NULL)
            Debug::Instance()->Logf(1024, "ping site [%s] timed out\n",
                                    mPendingQueue[counter].mPingSite->GetName());
    }

    // The initial measurement (Initialize's callback is waiting).
    if (mInitRefreshCb.IsValid())
    {
        // Done once mMinSitesToPing sites answered, or once so many timed out that the rest
        // cannot make up mMinSitesToPing.
        PingSites::iterator it = mPingSites.begin();
        PingSites::iterator endIt = mPingSites.end();
        int validSiteCount;
        int timedOutSiteCount;
        int timedOutSiteThreshold = mPingSites.size() - mMinSitesToPing;
        for (validSiteCount = 0, timedOutSiteCount = 0; it != endIt; ++it)
        {
            GameBrowserPingSiteImpl *site = *it;
            // latency >= 0: answered; kGamePingNotMeasured or kGamePingMeasuring: still waiting;
            // kGamePingTimedOut or kPingSiteLatencyFailed: no answer.
            int latency = site->GetLatency();
            if (latency >= 0)
            {
                if (++validSiteCount >= mMinSitesToPing)
                    break;
            }
            else if (latency <= kGamePingTimedOut)
            {
                if (++timedOutSiteCount > timedOutSiteThreshold)
                    break;
            }
        }

        bool minSitesPinged = validSiteCount >= mMinSitesToPing;
        if (minSitesPinged || timedOutSiteCount > timedOutSiteThreshold)
        {
            mInitRefreshCb(minSitesPinged);
            mInitRefreshCb.Clear();
        }
    }
}

/**
  \brief Reports a measured ping: a ping site's latency becomes the site's (and is sent to
         telemetry), a game's ping is set on the game and dispatched to the listeners.
  \param request  The request the response answers.
  \param dsPing   The ProtoPing latency in milliseconds (negative or 0: timed out).

  Called by Idle, which then removes the request from the queue.
*/
// 0x832BBA98
void GameBrowserPinger::HandlePingResponse(GameBrowserPinger::PendingPingRequest &request, int dsPing)
{
    // ProtoPing reports a timeout as -1; 0 ms counts as no answer too.
    int measuredLatency;
    if (dsPing < 0)
    {
        measuredLatency = kGamePingTimedOut;
    }
    else
    {
        measuredLatency = dsPing;
        if (dsPing == 0)
            measuredLatency = kGamePingTimedOut;
    }

    PingUserData *data = &request.mUserData;
    if (request.mPingSite == NULL)
    {
        // A game's ping: the game is looked up by its references (it may be gone by now).
        GameBrowserGameImpl *game =
            static_cast<GameBrowserGameImpl *>(mGameBrowser->GetGameByRef(data->mLR, data->mGR));
        if (game != NULL)
        {
            game->SetPing(measuredLatency);
            mGameBrowser->GetDispatcher()->Dispatch(&GameBrowserListener::OnGamePing,
                                                    data->mLR, data->mGR);
        }
    }
    else
    {
        // Telemetry event HDWR/LATE: "<site name, at most 9 characters>:<latency>".
        char str[16] = "";
        sprintf(str, "%5.9s:%5d", request.mPingSite->GetName(), measuredLatency);
        TelemetryHelperLogEvent('HDWR', 'LATE', str);
        // The site's latency also feeds the initial measurement (Idle).
        request.mPingSite->SetLatency(measuredLatency);
        Debug::Instance()->Logf(1024, "ping site [%s] delay [%d]\n",
                                request.mPingSite->GetName(), measuredLatency);
    }
}

/**
  \brief Pings every ping site again (the answers arrive through Idle and HandlePingResponse).
*/
// 0x832BBCB8
void GameBrowserPinger::RefreshPingSiteLatencies()
{
    for (PingSites::iterator it = mPingSites.begin(), endIt = mPingSites.end(); it != endIt; ++it)
    {
        GameBrowserPingSiteImpl *site = *it;
        site->Ping();
    }
}

/**
  \brief Appends a request to the pending queue. A ping site's latency becomes
         kGamePingMeasuring, or kPingSiteLatencyFailed when nothing was sent (sequence < 0).
  \param sequence       The ProtoPing sequence number, negative when nothing was sent.
  \param userdata       The lobby and game reference of the pinged game.
  \param pingSite       The pinged site, or NULL for a game.
  \param fakePingValue  The ping to report for a request that sent nothing, or -1.
*/
// 0x832BBD48
void GameBrowserPinger::AddQueueEntry(int sequence, GameBrowserPinger::PingUserData *userdata, GameBrowserPingSiteImpl *pingSite, int fakePingValue)
{
    // A site whose ping could not be sent counts as failed at once.
    if (pingSite != NULL)
    {
        if (sequence >= 0)
            pingSite->SetLatency(kGamePingMeasuring);
        else
            pingSite->SetLatency(kPingSiteLatencyFailed);
    }

    // The time stamp is when the request was queued; Idle times it out kPingTimeoutMillis later.
    mPendingQueue[mNumPendingRequests].mSequenceNumber = sequence;
    mPendingQueue[mNumPendingRequests].mFakePingValue = fakePingValue;
    mPendingQueue[mNumPendingRequests].mTimeStamp = Threads::Instance()->GetCurMillis();
    mPendingQueue[mNumPendingRequests].mUserData = *userdata;
    mPendingQueue[mNumPendingRequests].mPingSite = pingSite;
    SetNumPendingRequests(mNumPendingRequests + 1);
}

/**
  \brief Removes a request from the pending queue, moving the later ones up; the freed last
         entry is cleared.
  \param index  The request's index.
*/
// 0x832BBEA8
void GameBrowserPinger::RemoveQueueEntry(int index)
{
    FESL_VERIFY(index >= 0 && index < mNumPendingRequests);
    if (index < mNumPendingRequests - 1)
        memmove(&mPendingQueue[index], &mPendingQueue[index + 1], (mNumPendingRequests - index - 1) * sizeof(PendingPingRequest));
    memset(&mPendingQueue[mNumPendingRequests - 1], 0, sizeof(PendingPingRequest));
    SetNumPendingRequests(mNumPendingRequests - 1);
}

/**
  \brief Sets the number of pending requests; the pinger idles (Idle) only while there are some.
  \param numRequests  The new number.
*/
// 0x832BBFE0
void GameBrowserPinger::SetNumPendingRequests(int numRequests)
{
    if (numRequests > 0 && mNumPendingRequests == 0)
        mGameBrowser->GetServiceHubImpl()->AddIdler(this);
    else if (numRequests == 0 && mNumPendingRequests > 0)
        mGameBrowser->GetServiceHubImpl()->RemoveIdler(this);

    mNumPendingRequests = numRequests;
}

} // namespace Fesl
