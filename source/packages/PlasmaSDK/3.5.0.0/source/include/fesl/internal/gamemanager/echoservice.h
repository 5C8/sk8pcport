// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::EchoService: asks the Plasma echo server over UDP for the address and port this machine is
/// seen from outside (behind a NAT), and reports the answer to its EchoServiceListeners.

#ifndef FESL_INTERNAL_GAMEMANAGER_ECHOSERVICE_H
#define FESL_INTERNAL_GAMEMANAGER_ECHOSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/feslgeneral.h"
#include "fesl/internal/ariestransport.h"
#include "fesl/internal/dispatcher.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/idler.h"

namespace Fesl {

class AriesUdp;
class Transaction;

/// Receives the result of an EchoService::Echo request: an error code, the external address the
/// echo server saw (or NULL) and the user data given to Echo. Implemented by GameManagerImpl.
class EchoServiceListener
{
    friend class EchoService;   // EchoService::Idle dispatches OnEchoResult.
public:
    virtual ~EchoServiceListener() {}  // 0x833323D0

private:
    virtual void OnEchoResult(int err, InternetAddress *address, void *userData) = 0;
};

/// Sends echo requests (transaction id, type, user id, user group id, secret) over an AriesUdp
/// connection, resending them from Idle until the server answers with this machine's external IP and
/// port, which go to the listeners through mDispatcher.
class EchoService : private AriesTransportListener, private Idler, public HeapStore
{
public:
    EchoService();

    virtual ~EchoService();


    // 0x833317C0
    virtual void AddListener(EchoServiceListener *listener)
    {
        mDispatcher.AddListener(listener);
    }
    // 0x833317F8
    virtual void RemoveListener(EchoServiceListener *listener)
    {
        mDispatcher.RemoveListener(listener);
    }

    Dispatcher<EchoServiceListener,8> *GetDispatcher();

    virtual void Idle(unsigned long curMillis);

    int Echo(const Guid &guid, const char *secret, void *userData);

    void Initialize();

    AriesUdp *GetAriesUdpConn();

private:
    void Shutdown();

    void SendEcho();

    void Send(Transaction *t);

    void HandleEchoResponse(Transaction *t);

    virtual void ConnMade();

    virtual void ConnBroken();

    virtual void ConnError(int err);

    virtual void PacketArrived(AriesPacket &fap);

    Dispatcher<EchoServiceListener,8> mDispatcher;
    AriesUdp *mAriesUdpConn;
    int mNextTid;
    Guid mPersistentId;
    char mSecret[128];
    unsigned long mEchoNextSendTime;
    int mEchoTid;
    int mEchoSendCount;
    void *mEchoUserData;
    bool mEchoResultFound;
    InternetAddress mEchoResult;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_ECHOSERVICE_H
