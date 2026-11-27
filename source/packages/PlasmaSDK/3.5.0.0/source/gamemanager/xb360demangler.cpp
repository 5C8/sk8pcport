// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Xb360GameManagerDemangler: demangles peer addresses on the Xbox 360 (XNADDR, session, service id and
/// XLSP addresses become an in_addr through XNet, then a secure connection is opened and polled).

#include "dirtydefs.h"
#include "dirtynet.h"
#include "netconn.h"
#include "protoname.h"
#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/internal/addressimpl.h"
#include "fesl/internal/util.h"
#include "fesl/internal/gamemanager/xb360demangler.h"
#include "fesl/internal/gamemanager/xb360session.h"

#include <string.h>
#include <xonline.h>

#define NAME_REMAP_SIZE 32     ///< Entries of DirtySock's name remap table (SocketNameMapT).

namespace Fesl {
// 0x8332D2A8
Xb360DemanglerSession::Xb360DemanglerSession() : DemanglerSession()
{
    mUserIndex = 0;
    memset(&mInAddr, 0, sizeof(mInAddr));
    memset(&mXnAddr, 0, sizeof(mXnAddr));
    mStartXboxConnect = false;
    mWaitForXboxConnect = false;
    mXb360Session = NULL;
    mHostLookup = NULL;
}
// 0x8332D350
Xb360DemanglerSession::~Xb360DemanglerSession()
{
    FESL_VERIFY(mHostLookup == NULL);
}

// 0x8332D3F0
Xb360GameManagerDemangler::Xb360GameManagerDemangler() : GameManagerDemangler()
{
}
// 0x8332D438
Xb360GameManagerDemangler::~Xb360GameManagerDemangler()
{
}
// 0x8332D470
DemanglerSession *Xb360GameManagerDemangler::CreateSession()
{
    DemanglerSession *session = new Xb360DemanglerSession();
    if (session != NULL)
    {
        mDemanglerSessions.PushTail(session);
        session->mSessionId = ++mNextDemanglerSessionId;
    }
    return session;
}
// 0x8332D528
int Xb360GameManagerDemangler::StartDemangling(GameManagerDemangler::DemangleArguments *args)
{
    // One DemangleXxx per address type.
    switch (args->address->GetType())
    {
        case AddressXuid:
            return DemangleXuid(args->address, args->type, args->userData, args->socketHandle, args->session);
        case AddressSID:
            return DemangleSID(args->address, args->type, args->userData, args->socketHandle, args->session);
        case AddressXLSP:
            return DemangleXLSP(args->address, args->type, args->userData, args->socketHandle, args->session);
        case AddressXnaddr:
            return DemangleXnaddr(args->address, args->type, args->userData, args->socketHandle, args->session);
        case AddressXb360Session:
            return DemangleXb360Session(args->address, args->type, args->userData, args->socketHandle, args->session, args->usesPresence);
        case AddressInternetPair:
            return DemangleInet(args->address, args->type, args->userData, args->socketHandle);
    }

    FESL_VERIFY(false && "Bad address type.");
    return 0;
}
// 0x8332D750
void Xb360GameManagerDemangler::Idle(unsigned long curMillis)
{
    GameManagerDemangler::Idle(curMillis);
    // Advances the first session that has something to do (one per idle): the error and success handlers
    // remove the session from the list, so the walk stops there.
    void *pos = mDemanglerSessions.GetHeadPos();
    while (pos != NULL)
    {
        Xb360DemanglerSession *session = static_cast<Xb360DemanglerSession *>(mDemanglerSessions.GetNext(pos));


        if (session == NULL)
            break;

        if (session->mStartXboxConnect)
        {
            if (session->mAddr->GetType() == AddressXLSP)
            {
                // XLSP: wait for the host name lookup of the service.
                int lookupDone = session->mHostLookup->Done(session->mHostLookup);
                if (lookupDone != 0)
                {

                    if (lookupDone < 0)
                    {
                        HandleSessionError(GAMEMANAGER_ERR_FAILED_TO_CONNECT_TO_HOST, session, "XLSP Host lookup failed");


                        session->mHostLookup->Free(session->mHostLookup);
                        session->mHostLookup = NULL;

                        return;
                    }

                    // The service's address, with the port already in the demangled address.
                    session->mInAddr.s_addr = session->mHostLookup->addr;
                    InternetAddress demAddress(*session->mAddr->GetDemangledAddress());


                    session->mHostLookup->Free(session->mHostLookup);
                    session->mHostLookup = NULL;
                    sockaddr_in tempIn;
                    sockaddr_in tempOut;
                    memset(&tempIn, 0, sizeof(tempIn));
                    memset(&tempOut, 0, sizeof(tempOut));
                    tempIn.sin_port = demAddress.GetPort();
                    tempIn.sin_addr.s_addr = session->mInAddr.s_addr;
                    // DirtySock's address map ('madr') gives the secure address to connect to.
                    SocketControl(NULL, 'madr', 0, &tempIn, &tempOut);
                    session->mInAddr.s_addr = tempOut.sin_addr.s_addr;

                    demAddress.SetAddress(session->mInAddr.s_addr);
                    session->mAddr->SetDemangledAddress(&demAddress);
                }
                else
                {
                    continue;
                }
            }
            else
            {
                if (XNetXnAddrToInAddr(&session->mXnAddr, &session->mXb360Session->GetSessionId(), &session->mInAddr) != 0)
                {

                    HandleSessionError(GAMEMANAGER_ERR_FAILED_TO_CONNECT_TO_HOST, session, "XNetXnAddrToInAddr failed");
                    return;
                }

                // The secure address replaces the address part; the port stays.
                InternetAddress demAddress(*session->mAddr->GetDemangledAddress());
                demAddress.SetAddress(session->mInAddr.s_addr);
                session->mAddr->SetDemangledAddress(&demAddress);
            }

            // Starts the secure connection; its status is polled from now on.
            if (XNetConnect(session->mInAddr) != 0)
            {

                HandleSessionError(GAMEMANAGER_ERR_FAILED_TO_CONNECT_TO_HOST, session, "XNetConnect failed");
                return;
            }


            session->mStartXboxConnect = false;
            session->mWaitForXboxConnect = true;
        }


        if (session->mWaitForXboxConnect)
        {
            switch (XNetGetConnectStatus(session->mInAddr))
            {
                case XNET_CONNECT_STATUS_CONNECTED:

                    HandleSessionSuccess(session);
                    return;

                case XNET_CONNECT_STATUS_LOST:


                    HandleSessionError(GAMEMANAGER_ERR_FAILED_TO_CONNECT_TO_HOST, session, "XNetGetConnectStatus returned XNET_CONNECT_STATUS_LOST");
                    return;
            }
        }

    }
}

// 0x8332DAE8
int Xb360GameManagerDemangler::DemangleXuid(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session)
{
    return 0;
}
// 0x8332DB28
int Xb360GameManagerDemangler::DemangleSID(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session)
{
    FESL_VERIFY(addr->GetType() == AddressSID);

    const SIDAddress *sid_addr = static_cast<const SIDAddress *>(addr);

    // A Live service: its address comes from the title's service list.
    XONLINE_SERVICE_INFO info;
    if (XOnlineGetServiceInfo(sid_addr->GetServiceId(), &info) != ERROR_SUCCESS)
    {
        return 0;
    }

    if (XNetConnect(info.serviceIP) != 0)
    {
        return 0;
    }

    // Already connecting: Idle only polls the connection.
    Xb360DemanglerSession *session = static_cast<Xb360DemanglerSession *>(CreateSession());
    session->mUserData = userData;
    session->mAddr = addr->Clone();
    session->mInAddr = info.serviceIP;
    session->mXb360Session = xb360session;
    InternetAddress address;
    address.SetAddress(session->mInAddr.s_addr);
    address.SetPort(sid_addr->GetServicePort());
    session->mAddr->SetDemangledAddress(&address);
    session->mXb360Session = xb360session;

    session->mWaitForXboxConnect = true;

    return session->mSessionId;
}
// 0x8332DD18
int Xb360GameManagerDemangler::DemangleXLSP(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session)
{
    FESL_VERIFY(addr->GetType() == AddressXLSP);

    const XLSPAddress *xlsp_addr = static_cast<const XLSPAddress *>(addr);

    // Binary bug, kept: the element count is the table's size in bytes (104 times too much memory).
    SocketNameMapT *aSocketNameMap = new SocketNameMapT[NAME_REMAP_SIZE * sizeof(SocketNameMapT)];
    memset(aSocketNameMap, 0, NAME_REMAP_SIZE * sizeof(SocketNameMapT));

    // The name remap table as DirtySock has it; the service's entry is its own or the first free one.
    SocketInfo(NULL, 'xnam', 0, aSocketNameMap, NAME_REMAP_SIZE * sizeof(SocketNameMapT));

    int index;
    for (index = 0;
         index < NAME_REMAP_SIZE; index++)
        // A free entry has neither a remap name nor an address.

        if (strcmp(aSocketNameMap[index].strDnsName, xlsp_addr->GetName()) == 0 || (aSocketNameMap[index].strRemap[0] == 0 && aSocketNameMap[index].uRemap == 0))
        {
            break;
        }

    FESL_ASSERT((index < NAME_REMAP_SIZE) && "Too many entries in Name Remap Table.");

    // The service name resolves through an XLSP query for itself, on the service port.
    Utilities::StringCopy(aSocketNameMap[index].strDnsName, sizeof(aSocketNameMap[index].strDnsName), xlsp_addr->GetName());
    Utilities::StringCopy(aSocketNameMap[index].strRemap, sizeof(aSocketNameMap[index].strRemap), xlsp_addr->GetName());
    aSocketNameMap[index].uSrcPort = xlsp_addr->GetServicePort();
    aSocketNameMap[index].uDstPort = xlsp_addr->GetServicePort();

    // The table goes back with the entries in use.
    NetConnControl('xnam', index + 1, 0, aSocketNameMap, NULL);

    // DirtySock keeps its own copy.
    delete[] aSocketNameMap;

    HostentT *hostLookup = ProtoNameAsync(xlsp_addr->GetName(), 10000);
    if (hostLookup == NULL)
    {
        Debug::Instance()->Log("Demangler Error: ProtoNameAsync failed\n");
        return 0;
    }

    // Idle waits for the lookup, then maps and connects.
    Xb360DemanglerSession *session = static_cast<Xb360DemanglerSession *>(CreateSession());
    session->mUserData = userData;
    session->mAddr = addr->Clone();
    session->mXb360Session = xb360session;
    session->mHostLookup = hostLookup;
    InternetAddress address;
    address.SetPort(xlsp_addr->GetServicePort());
    session->mAddr->SetDemangledAddress(&address);

    session->mStartXboxConnect = true;

    return session->mSessionId;
}
// 0x8332E0E0
int Xb360GameManagerDemangler::DemangleXnaddr(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session)
{
    FESL_VERIFY(addr->GetType() == AddressXnaddr);

    const XnaddrAddress *session_addr = static_cast<const XnaddrAddress *>(addr);

    Xb360DemanglerSession *session = static_cast<Xb360DemanglerSession *>(CreateSession());
    session->mUserData = userData;
    session->mAddr = session_addr->Clone();
    session->mXb360Session = xb360session;
    InternetAddress address;
    address.SetPort(static_cast<const XnaddrAddress *>(session->mAddr)->GetXPort());
    session->mAddr->SetDemangledAddress(&address);
    memcpy(&session->mXnAddr, static_cast<const XnaddrAddress *>(session->mAddr)->GetXnaddr(), sizeof(session->mXnAddr));
    session->mStartXboxConnect = true;

    return session->mSessionId;
}
// 0x8332E288
int Xb360GameManagerDemangler::DemangleXb360Session(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session, bool usesPresence)
{
    FESL_VERIFY(addr->GetType() == AddressXb360Session);

    const Xb360SessionAddress *session_addr = static_cast<const Xb360SessionAddress *>(addr);

    Xb360DemanglerSession *session = static_cast<Xb360DemanglerSession *>(CreateSession());
    session->mUserData = userData;
    session->mAddr = session_addr->Clone();
    session->mXb360Session = xb360session;
    InternetAddress address;
    address.SetPort(static_cast<const Xb360SessionAddress *>(session->mAddr)->GetXPort());
    session->mAddr->SetDemangledAddress(&address);

    Functor1<int> joinSessionCb;
    MakeFunctor(joinSessionCb, this, &Xb360GameManagerDemangler::OnJoinSession);
    xb360session->JoinSession(joinSessionCb, session_addr->GetSessionId(), usesPresence);

    return session->mSessionId;
}
// 0x8332E460
void Xb360GameManagerDemangler::OnJoinSession(int err)
{
    // The session being joined: the host's XNADDR comes from the joined session (Idle connects to it).
    void *pos = mDemanglerSessions.GetHeadPos();
    while (pos != NULL)
    {
        Xb360DemanglerSession *test = static_cast<Xb360DemanglerSession *>(mDemanglerSessions.GetNext(pos));
        if (test->mAddr->GetType() == AddressXb360Session)
        {
            if (err == 0)
            {
                const XSESSION_INFO &info = test->mXb360Session->GetSessionInfo();
                memcpy(&test->mXnAddr, &info.hostAddress, sizeof(test->mXnAddr));
                test->mStartXboxConnect = true;
            }
            else
            {

                HandleSessionError(GAMEMANAGER_ERR_FAILED_TO_CONNECT_TO_HOST, test, "Xb360Session::JoinSession failed.");
            }
            break;
        }
    }
}

} // namespace Fesl
