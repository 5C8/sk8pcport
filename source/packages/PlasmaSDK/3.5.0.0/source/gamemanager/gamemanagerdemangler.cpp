// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerDemangler: demangling sessions for peer addresses (the simple demangler picks the
/// internal or external address of a peer's address pair).

#include "fesl/internal/gamemanager/gamemanagerdemangler.h"

#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/addressimpl.h"
#include "fesl/internal/gamemanager/gamemanagerimpl.h"
#include "fesl/internal/gamemanager/xb360demangler.h"
#include "fesl/internal/servicehubimpl.h"

namespace Fesl {







// 0x8330B960
DemanglerSession::DemanglerSession()
{
    Clear();
}
// 0x8330B9A8
DemanglerSession::~DemanglerSession()
{
    if (mAddr != NULL) delete mAddr;
}
// 0x8330BA48
void DemanglerSession::Clear()
{
    mAddr = NULL;
    mSessionId = 0;
    mUserData = NULL;
    mType = GAMEMANAGER_DEMANGLER_TYPE_NONE;
}
// 0x8330BA98
void DemanglerSession::SetDemangledAddressToBestAddress()
{
    InternetAddressPair *pair = static_cast<InternetAddressPair *>(mAddr);


    if (pair->GetExternalAddress()->GetAddress() == static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->GetExternalAddress()->GetAddress())
    {
        mAddr->SetDemangledAddress(pair->GetInternalAddress());
    }
    else
    {
        mAddr->SetDemangledAddress(pair->GetExternalAddress());
    }
}
// 0x8330BB78
GameManagerDemangler *CreateGameManagerDemangler()
{
    // The other platforms' demanglers are compiled out of the Xenon build.


    return new Xb360GameManagerDemangler();



}
// 0x8330BBE0
GameManagerDemangler::GameManagerDemangler() : Idler()
{
    const bool POINTER_TO_POINTER = true;
    mDemanglerSessions.Alloc(4, 4, POINTER_TO_POINTER, false);
    mNextDemanglerSessionId = 0;

    ServiceHubImpl::Instance()->AddIdler(this);
}

// 0x8330BC90
GameManagerDemangler::~GameManagerDemangler()
{
    ServiceHubImpl::Instance()->RemoveIdler(this);
}
/// Starts demangling the internet address pair addr; returns the session id.
// 0x8330BCF8
int GameManagerDemangler::DemangleInet(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle)
{
    FESL_VERIFY(addr->GetType() == AddressInternetPair);


    DemanglerSession *session = CreateSession();

    // The session keeps its own copy of the address.
    session->mAddr = addr->Clone();
    session->mUserData = userData;
    session->mType = type;

    return session->mSessionId;
}
/// Starts demangling args->address; returns the session id, 0 for an address type not handled.
// 0x8330BDF8
int GameManagerDemangler::StartDemangling(GameManagerDemangler::DemangleArguments *args)
{
    switch (args->address->GetType())
    {
        case AddressInternetPair:
            return DemangleInet(args->address, args->type, args->userData, args->socketHandle);
        default:
            FESL_VERIFY(false && "Unhandled demangler type.");
            break;
    }

    return 0;
}
// 0x8330BEE0
void GameManagerDemangler::CancelDemangling(int sessionId)
{
    DemanglerSession *session = GetSession(sessionId);

    HandleSessionError(GAMEMANAGER_ERR_DEMANGLER_CANCEL, session, "cancelation succeeded");
}

/// Completes the first simple session (one per idle) with its best address.
// 0x8330BF38
void GameManagerDemangler::Idle(unsigned long curMillis)
{
    void *pos = mDemanglerSessions.GetHeadPos();
    while (pos != NULL)
    {
        DemanglerSession *session = mDemanglerSessions.GetNext(pos);

        if (session->mAddr->GetType() != AddressInternetPair)
            continue;

        if (session->mType == GAMEMANAGER_DEMANGLER_TYPE_SIMPLE)
        {
            // Nothing to ask anyone: the address pair has the answer.


            session->SetDemangledAddressToBestAddress();

            GetDispatcher()->Dispatch(&GameManagerDemanglerListener::OnDemanglingComplete, 0, session->mSessionId, session->mAddr, session->mUserData);
            ReleaseSession(session);
            break;
        }




    }
}
// 0x8330C030
DemanglerSession *GameManagerDemangler::CreateSession()
{
    DemanglerSession *session = new DemanglerSession();
    if (session != NULL)
    {
        mDemanglerSessions.PushTail(session);
        session->mSessionId = ++mNextDemanglerSessionId;
    }
    return session;
}
// 0x8330C0E8
DemanglerSession *GameManagerDemangler::GetSession(int sessionId)
{
    void *pos = mDemanglerSessions.GetHeadPos();
    while (pos != NULL)
    {
        DemanglerSession *session = mDemanglerSessions.GetNext(pos);
        if (session->mSessionId == sessionId)
            return session;
    }

    return NULL;
}
// 0x8330C198
void GameManagerDemangler::HandleSessionSuccess(DemanglerSession *session)
{
    HandleSessionError(0, session, NULL);
}
// 0x8330C1D0
void GameManagerDemangler::HandleSessionError(int err, DemanglerSession *session, const char *text)
{
    if (err != 0)
    {

        Debug::Instance()->Logf(1024, "Demangler Error: %d %s\n", err, text != NULL ? text : "");
    }

    if (session != NULL)
    {
        GetDispatcher()->Dispatch(&GameManagerDemanglerListener::OnDemanglingComplete, err, session->mSessionId, session->mAddr, session->mUserData);
        ReleaseSession(session);
    }
    else
    {
        Address *addr = NULL;
        int sessionId = 0;
        void *userData = NULL;
        GetDispatcher()->Dispatch(&GameManagerDemanglerListener::OnDemanglingComplete, err, sessionId, addr, userData);
    }
}
// 0x8330C328
void GameManagerDemangler::ReleaseSession(DemanglerSession *session)
{
    mDemanglerSessions.Remove(session, true);
    delete session;
}

} // namespace Fesl
