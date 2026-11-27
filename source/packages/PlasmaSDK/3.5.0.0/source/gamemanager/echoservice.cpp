// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::EchoService: asks the Plasma echo server over UDP for the address and port this machine is seen
/// from outside (behind a NAT). Echo opens the connection and starts a request; Idle resends it every
/// 100 ms (up to 4 times, failing after 8 ticks) and reports the answer HandleEchoResponse took from the
/// server, or the failure, to the listeners. The bodies sit on the binary's line rows, so there is no room
/// for per-function comment blocks.

#include "fesl/internal/gamemanager/echoservice.h"

#include "fesl/hubsingle.h"
#include "fesl/threads.h"
#include "fesl/titleparameters.h"
#include "fesl/transaction.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/internal/ariesudp.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"

#include <string.h>

namespace Fesl {

/**
  \brief Creates the service with no connection and no echo pending; the first transaction id is 1.
*/

// 0x83303F60
EchoService::EchoService() : mEchoResult(0, 0)
{
    mSecret[0] = '\0';
    mNextTid = 1;
    mEchoTid = 0;
    mEchoUserData = NULL;
    mEchoNextSendTime = 0;
    mEchoSendCount = 0;
    mEchoResultFound = false;
    mAriesUdpConn = NULL;
}
// 0x83304050
EchoService::~EchoService()
{
    Shutdown();
}

void EchoService::Initialize()  // 0x833040F0
{
    if (mAriesUdpConn == NULL)
    {
        mAriesUdpConn = AriesUdp::Create();
        mAriesUdpConn->SetListener(this, 1);
        ServiceHubImpl::Instance()->AddIdler(this);
    }
}

void EchoService::Shutdown()  // 0x833041A0
{
    // No echo pending any more.
    mEchoTid = 0;


    if (mAriesUdpConn != NULL)
    {
        delete mAriesUdpConn;
        mAriesUdpConn = NULL;
        ServiceHubImpl::Instance()->RemoveIdler(this);
    }
}

void EchoService::Idle(unsigned long curMillis)  // 0x83304288
{
    if (mAriesUdpConn != NULL)
        mAriesUdpConn->Idle(curMillis);

    // Echoes are only used when the title bypasses the Xbox 360 network security.
    int frameworkOptions = ServiceHubImpl::Instance()->GetTitleParameters()->GetFrameworkParameters()->GetOptions();
    if ((frameworkOptions & FrameworkParameters::OPTION_XB360_NETWORK_BYPASS_SECURITY) != 0)
    {
        // An echo is pending (a transaction id is set).
        if (mEchoTid != 0)
        {
            if (curMillis > mEchoNextSendTime)
            {
                // Resent every 100 ms up to 4 times; after 8 ticks without an answer it has failed.
                if (++mEchoSendCount > 8)
                {
                    // No answer: report the failure.
                    mDispatcher.Dispatch(&EchoServiceListener::OnEchoResult, -1, (InternetAddress *)NULL, mEchoUserData);
                    Shutdown();
                }
                else if (mEchoSendCount <= 4)
                {
                    mEchoNextSendTime = curMillis + 100;
                    SendEcho();
                }
            }
        }
    }

    if (mEchoResultFound)
    {
        mDispatcher.Dispatch(&EchoServiceListener::OnEchoResult, 0, &mEchoResult, mEchoUserData);
        Shutdown();
    }
}

void EchoService::SendEcho()  // 0x83304440
{
    char buf[256];
    Transaction req(buf, sizeof(buf));

    req.SetAddress(ServiceHubImpl::Instance()->GetTheaterConnAddress());
    req.SetKind('ECHO');
    req.SetCode(0);
    req.SetMode(true);
    req.AddInt("TID", mEchoTid);
    req.AddInt("TYPE", 1);
    req.AddInt64("UID", HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
    if (!mPersistentId.IsEmpty())
    {
        req.AddString("UGID", mPersistentId.GetGuid());
        req.AddString("SECRET", mSecret);
    }
    Send(&req);
}

int EchoService::Echo(const Guid &guid, const char *secret, void *userData)  // 0x833045D8
{

    Initialize();


    if (!guid.IsEmpty())
    {
        mPersistentId = guid;
        strncpy(mSecret, secret, sizeof(mSecret));
    }
    else
    {
        mPersistentId.SetGuid("");
        mSecret[0] = '\0';
    }
    mEchoNextSendTime = Threads::Instance()->GetCurMillis();
    mEchoTid = mNextTid++;
    mEchoUserData = userData;
    mEchoSendCount = 0;
    mEchoResult.SetAddress(0);
    mEchoResult.SetPort(0);
    mEchoResultFound = false;


    return ERR_OK;
}
// 0x83304710
void EchoService::Send(Transaction *t)
{
    // Over the echo connection, logged as "->D".
    TransactorImpl::SendTransaction(t, "->D", mAriesUdpConn);
}

// 0x83304750
void EchoService::ConnMade()
{
    // Nothing to do: the echo connection is connectionless UDP.
}

// 0x83304770
void EchoService::ConnBroken()
{
    // Nothing to do: the echo connection is connectionless UDP.
}

// 0x83304790
void EchoService::ConnError(int err)
{
    // Nothing to do: the echo connection is connectionless UDP.
}

void EchoService::PacketArrived(AriesPacket &fap)  // 0x833047B8
{
    TransactorImpl::LogPacket(fap, "<-D");

    Transaction ft;
    ft.SetBuffer(fap.mBody);
    ft.SetSize(fap.mSize);
    ft.SetCode(fap.mCode);
    ft.SetKind(fap.mKind);
    ft.SetAddress(&fap.mAddress);

    if (fap.mKind == 'ECHO')
    {
        HandleEchoResponse(&ft);
    }
}

void EchoService::HandleEchoResponse(Transaction *t)  // 0x833048A0
{
    int tid = t->GetInt("TID", 0);
    if (tid == mEchoTid)
    {
        mEchoTid = 0;

        char addr[32];
        t->GetString("IP", addr, sizeof(addr));
        int port = t->GetInt("PORT", 0);
        mEchoResult.SetIpAndPort(addr, (unsigned short)port);
        mEchoResultFound = true;
    }
}

} // namespace Fesl
