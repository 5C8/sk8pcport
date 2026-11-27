// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ServiceHubImpl: the one service hub (services and managers by type, idlers, delayed dispatches) and the
/// set-up, connection and tear-down of its FESL, messenger and theater connections.

#include "netconn.h"
#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/hubsingle.h"
#include "fesl/manager.h"
#include "fesl/profanityfilterservice.h"
#include "fesl/threads.h"
#include "fesl/internal/ariesconn.h"
#include "fesl/internal/connectservice.h"
#include "fesl/internal/messengerservice.h"
#include "fesl/internal/naming.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/statemachine.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/transactorpacketize.h"
#include "fesl/internal/xb360messengerinterceptor.h"
#include "fesl/internal/xb360profanityfilterinterceptor.h"
#include "fesl/internal/xb360sessionhandler.h"
#include "fesl/internal/connection/connectionimpl.h"

#include <string.h>

namespace Fesl {

ServiceHubImpl *ServiceHubImpl::gInstance;

enum
{
    kMaxIdlers = 16,                  // mIdlers
    kIdleStarvedMillis = 10000,       // Idle logs a gap between calls longer than this
    kAriesFragmentationSize = 0x1FA0, // packet fragmentation size of the messenger and theater connections
    kDefaultMessengerPort = 13505,    // messenger port when the host override gives none
    kDefaultTheaterPort = 14300       // theater port when the host override gives none
};






















/// Makes the service hub (only one may exist).
// 0x83236F50
ServiceHubImpl *ServiceHubImpl::Create()
{
    FESL_VERIFY(gInstance == NULL);
    if (gInstance == NULL)
    {
        gInstance = new ServiceHubImpl();
    }

    return gInstance;
}

// 0x83237048
void ServiceHubImpl::Destroy()
{
    delete gInstance;
    gInstance = NULL;
}
// 0x832370D8
ServiceHubImpl::ServiceHubImpl() : ServiceHub()
{
    memset(mIdlers, 0, sizeof(mIdlers));
    memset(mServices, 0, sizeof(mServices));
    memset(mManagers, 0, sizeof(mManagers));

    mMacAddr[0] = '\0';

    // Xbox 360: the session handler always exists; the messenger interceptor is made by SetUpMessenger.

    mXb360SessionHandler = new Xb360SessionHandler();
    mXb360ProfanityFilterInterceptor = NULL;

    // The connections are made by SetUpFeslConn, SetUpMessenger and SetUpTheater.

    mFeslConnTransactor = NULL;
    mMessengerConnTransactor = NULL;
    mTheaterConnTransactor = NULL;
    mFeslConn = NULL;
    mMessengerConn = NULL;
    mTheaterConn = NULL;
    mFeslNaming = NULL;

    mLastCurMillis = 0;
}
// 0x83237250
ServiceHubImpl::~ServiceHubImpl()
{
    for (int counter = 0; counter < SERVICE_TYPE_MAX; counter++)
    {
        if (mServices[counter] != NULL)
        {
            FESL_VERIFY(mServices[counter] == NULL);
            Debug::Instance()->Logf(256, "Error: Service #%i not cleaned up properly!!\n", counter);
        }
    }

    for (int counter = 0; counter < MANAGER_TYPE_MAX; counter++)
    {
        if (mManagers[counter] != NULL)
        {
            FESL_VERIFY(mManagers[counter] == NULL);
            Debug::Instance()->Logf(256, "Error: Manager #%i not cleaned up properly!!\n", counter);
        }
    }



    delete mXb360SessionHandler;

    // The connections must have been torn down.

    FESL_VERIFY(mFeslConnTransactor == NULL);
    FESL_VERIFY(mMessengerConnTransactor == NULL);
    FESL_VERIFY(mTheaterConnTransactor == NULL);
    FESL_VERIFY(mTheaterConn == NULL);
    FESL_VERIFY(mMessengerConn == NULL);
    FESL_VERIFY(mFeslConn == NULL);
    FESL_VERIFY(mFeslNaming == NULL);
}






/// Registers a service (its slot must be empty).
// 0x83237718
void ServiceHubImpl::SetService(ServiceHubImpl::ServiceType type, Service *service)
{
    FESL_VERIFY(mServices[type] == NULL);
    mServices[type] = service;
}
// 0x832377C8
void ServiceHubImpl::DeallocateService(ServiceHubImpl::ServiceType type)
{
    FESL_VERIFY(mServices[type] != NULL);
    delete mServices[type]; mServices[type] = NULL;
}
// 0x832378D8
void ServiceHubImpl::SetManager(ServiceHubImpl::ManagerType type, Manager *manager)
{
    FESL_VERIFY(mManagers[type] == NULL);
    mManagers[type] = manager;
}
// 0x83237988
void ServiceHubImpl::DeallocateManager(ServiceHubImpl::ManagerType type)
{
    FESL_VERIFY(mManagers[type] != NULL);
    delete mManagers[type]; mManagers[type] = NULL;
}








/// The platform name the title parameters give.
// 0x83237A98
const char *ServiceHubImpl::GetPlatform() const
{
    return static_cast<const TitleInfoImpl *>(GetTitleParameters()->GetTitleInfo())->GetPlatformOverrideString();
}
/// The domain partition the naming service gives (NULL before the FESL connection is set up).
// 0x83237B08
const DomainPartition *ServiceHubImpl::GetDefaultDomainPartition() const
{
    if (mFeslNaming != NULL)
    {
        return mFeslNaming->GetDefaultDomainPartition();
    }
    return NULL;
}
// 0x83237B68
unsigned int ServiceHubImpl::GetLocalIPAddress() const
{
    return NetConnStatus('addr', 0, NULL, 0);
}





/// Adds an idler to the first free slot.
// 0x83237BA8
void ServiceHubImpl::AddIdler(Idler *fi)
{
    for (int i = 0; i < kMaxIdlers; i++)
    {
        if (mIdlers[i] == NULL)
        {
            mIdlers[i] = fi;
            return;
        }
    }
    FESL_VERIFY(false && "Out of space for Idlers");
}


// 0x83237C88
void ServiceHubImpl::RemoveIdler(Idler *fi)
{
    for (int i = 0; i < kMaxIdlers; i++)
    {
        if (mIdlers[i] == fi)
        {
            mIdlers[i] = NULL;
            return;
        }
    }
    FESL_VERIFY(false && "Idler not found");
}
/// Runs the delayed dispatches, then every idler, under the Fesl lock.
// 0x83237D70
void ServiceHubImpl::Idle()
{
    Threads::Instance()->Enter();

    unsigned long curMillis = Threads::Instance()->GetCurMillis();
    FESL_VERIFY(curMillis >= mLastCurMillis);
    unsigned long elapsed = curMillis - mLastCurMillis;

    if ((elapsed > kIdleStarvedMillis) && (mLastCurMillis > 0))
    {
        Debug::Instance()->Logf(0, "ServiceHubImpl::Idle starved - %d ms\n", elapsed);
    }
    mLastCurMillis = curMillis;

    FlushDelayedDispatchQueue();

    // Each idler gets the time it is called at.
    for (int i = 0; i < kMaxIdlers; i++)
    {
        if (mIdlers[i] != NULL)
        {
            curMillis = Threads::Instance()->GetCurMillis();
            mIdlers[i]->Idle(curMillis);
        }
    }

    Threads::Instance()->Leave();
}
/// Queues a functor for the next Idle (the queue is fixed-size).
// 0x83237F80
void ServiceHubImpl::AddDelayedDispatch(DelayedFunctor &fn)
{


    FESL_VERIFY(mDelayedDispatchQueue.size() < mDelayedDispatchQueue.capacity());

    mDelayedDispatchQueue.push_back(fn);
}

// 0x83238038
void ServiceHubImpl::FlushDelayedDispatchQueue()
{
    const DelayedFunctor *itend = mDelayedDispatchQueue.end();
    for (DelayedFunctor *it = mDelayedDispatchQueue.begin(); it != itend; ++it)
    {
        DelayedFunctor &fn = *it;
        fn.Execute();
    }

    mDelayedDispatchQueue.clear();
}






/// Makes the naming service and the FESL connection with its transactor (once).
// 0x832380D0
void ServiceHubImpl::SetUpFeslConn()
{
    if (mFeslNaming != NULL)
    {
        return;
    }

    mFeslNaming = Naming::Create(this);


    const FrameworkParameters *frameworkParams = GetTitleParameters()->GetFrameworkParameters();
    mFeslConn = AriesConn::Create(frameworkParams->GetPacketFragmentationSize());
    mFeslConn->UseActivityTimeout(0);
    mFeslConnTransactor = new TransactorImpl(this);
    mFeslConn->SetListener(mFeslConnTransactor);
    mFeslConnTransactor->SetTransport(mFeslConn);
    mFeslConnTransactor->SetPacketize(TransactorPacketizeFeslConnInstance());
    AddIdler(mFeslConnTransactor);
}
// 0x83238298
void ServiceHubImpl::TearDownFeslConn()
{
    if (mFeslConn == NULL)
        return;

    RemoveIdler(mFeslConnTransactor);
    delete mFeslConnTransactor; mFeslConnTransactor = NULL;
    delete mFeslConn; mFeslConn = NULL;
    delete mFeslNaming; mFeslNaming = NULL;

}
/// client, locale and environment); NameLookupCompleteFeslCb connects.
// 0x83238428
void ServiceHubImpl::FeslConnect()
{
    // The MAC address names this machine to the server.
    const char *addr = NetConnMAC();
    strncpy(mMacAddr, addr, sizeof(mMacAddr) - 1);


    GetConnectService()->Preconnect();


    ChangeFeslConnState(kFeslConnLookingUp, NULL);


    const ServerInfoImpl *serverInfo = static_cast<const ServerInfoImpl *>(GetTitleParameters()->GetServerInfo());
    const char *feslHostOverride = serverInfo->GetFeslHostOverride();
    int feslPort = serverInfo->GetFeslPort();

    Functor2<int, int> namingCb;
    if (feslHostOverride[0] != '\0')
    {
        MakeFunctor(namingCb, this, &ServiceHubImpl::NameLookupCompleteFeslCb);
        mFeslNaming->GetAddress(feslHostOverride, feslPort, namingCb);
    }
    else
    {
        MakeFunctor(namingCb, this, &ServiceHubImpl::NameLookupCompleteFeslCb);

        ConnectionImpl *connImpl = static_cast<ConnectionImpl *>(HubSingle::ConnInstance());
        const char *locale = connImpl->GetConnectionParameters()->GetLocale();

        mFeslNaming->GetFeslConnHost(serverInfo->GetClientString(), locale, serverInfo->GetFeslEnvironmentString(), feslPort, namingCb);
    }
}
// 0x83238638
void ServiceHubImpl::NameLookupCompleteFeslCb(int port, int address)
{
    if (address != 0)
    {

        mFeslConnAddress.SetAddress(address);
        mFeslConnAddress.SetPort(static_cast<unsigned short>(port));

        ChangeFeslConnState(kFeslConnConnecting, NULL);

        // No SSL on this platform.
        bool useSSL = false;





        int err = mFeslConn->ConnectSocket(&mFeslConnAddress, useSSL);
        if (err != 0)
        {
            ErrorEvent ee(err);
            ChangeFeslConnState(kFeslConnDisconnected, &ee);
        }
    }
    // The name lookup failed.
    else
    {




        ErrorEvent ee(CONN_ERR_NAME_LOOKUP_FAILED);
        ChangeFeslConnState(kFeslConnDisconnected, &ee);
    }

}
// 0x83238750
void ServiceHubImpl::ChangeFeslConnState(int state, void *eventData)
{
    TransactorImpl *ti = GetFeslConnTransactorImpl();
    ti->GetStateMachine()->ChangeState(state, eventData);
}








/// Makes the messenger connection, its transactor, the messenger service and its Xbox 360 interceptor (once).
// 0x832387C0
void ServiceHubImpl::SetUpMessenger()
{
    if (GetMessengerServiceBase() != NULL)
    {
        return;
    }

    mMessengerConn = AriesConn::Create(kAriesFragmentationSize);
    mMessengerConnTransactor = new TransactorImpl(this);
    mMessengerConn->SetListener(mMessengerConnTransactor);
    mMessengerConnTransactor->SetTransport(mMessengerConn);
    mMessengerConnTransactor->SetPacketize(TransactorPacketizeMessengerConnInstance());
    AddIdler(mMessengerConnTransactor);

    SetService(SERVICE_TYPE_MESSENGER, CreateMessengerService(this));

    // Xbox 360: the interceptor handles the messenger service's transactions with Xbox LIVE.

    mXB360MessengerInterceptor = new XB360MessengerInterceptor(static_cast<MessengerService *>(mServices[SERVICE_TYPE_MESSENGER]));





}
// 0x83238970
void ServiceHubImpl::TearDownMessenger()
{
    if (GetMessengerServiceBase() == NULL)
    {
        return;
    }


    delete mXB360MessengerInterceptor; mXB360MessengerInterceptor = NULL;






    DeallocateService(SERVICE_TYPE_MESSENGER);

    RemoveIdler(mMessengerConnTransactor);
    delete mMessengerConnTransactor; mMessengerConnTransactor = NULL;
    delete mMessengerConn; mMessengerConn = NULL;
}
/// the naming service's messenger host); NameLookupCompleteMessengerCb connects.
// 0x83238B10
void ServiceHubImpl::MessengerConnect()
{
    SetUpMessenger();

    TransactorImpl *ti = GetMessengerConnTransactorImpl();
    ti->GetStateMachine()->ChangeState(kFeslConnLookingUp, NULL);

    const ServerInfo *serverInfo = GetTitleParameters()->GetServerInfo();
    const char *messengerHostOverride = serverInfo->GetMessengerHostOverride();
    int messengerPort = serverInfo->GetMessengerPortOverride();

    Functor2<int, int> namingCb;
    if (messengerHostOverride[0] != '\0')
    {
        if (messengerPort <= 0)
            messengerPort = kDefaultMessengerPort;

        MakeFunctor(namingCb, this, &ServiceHubImpl::NameLookupCompleteMessengerCb);
        mFeslNaming->GetAddress(messengerHostOverride, messengerPort, namingCb);
    }
    else
    {
        MakeFunctor(namingCb, this, &ServiceHubImpl::NameLookupCompleteMessengerCb);

        ConnectionImpl *connImpl = static_cast<ConnectionImpl *>(HubSingle::ConnInstance());
        const char *locale = connImpl->GetConnectionParameters()->GetLocale();
        mFeslNaming->GetMessengerConnHost(serverInfo->GetClientString(), locale, messengerPort, namingCb);
    }

    // Xbox 360: the interceptor watches the messenger transactor.

    mXB360MessengerInterceptor->Tap(ti);





}
// 0x83238D18
void ServiceHubImpl::NameLookupCompleteMessengerCb(int port, int address)
{
    if (address != 0)
    {
        TransactorImpl *ti = GetMessengerConnTransactorImpl();
        ti->GetStateMachine()->ChangeState(kFeslConnConnecting, NULL);



        mMessengerConnAddress.SetAddress(address);
        mMessengerConnAddress.SetPort(static_cast<unsigned short>(port));
        mMessengerConn->ConnectSocket(&mMessengerConnAddress, false);
    }
    else
    {
        // The name lookup failed.

        ErrorEvent ee(CONN_ERR_NAME_LOOKUP_FAILED);
        TransactorImpl *ti = GetMessengerConnTransactorImpl();
        ti->GetStateMachine()->ChangeState(kFeslConnDisconnected, &ee);
    }

}
// 0x83238E50
void ServiceHubImpl::MessengerDisconnect(int err)
{
    TransactorImpl *ti = GetMessengerConnTransactorImpl();
    if (ti != NULL)
    {
        ErrorEvent ee(err);
        ti->GetStateMachine()->ChangeState(kFeslConnDisconnected, &ee);
        mMessengerConn->DisconnectSocket();
    }

    TearDownMessenger();
}







/// Makes the theater connection, its transactor and the theater service (once).
// 0x83238F18
void ServiceHubImpl::SetUpTheater()
{
    if (GetTheaterServiceBase() != NULL)
    {
        return;
    }

    mTheaterConn = AriesConn::Create(kAriesFragmentationSize);
    mTheaterConn->UseActivityTimeout(0);
    mTheaterConnTransactor = new TransactorImpl(this);
    mTheaterConn->SetListener(mTheaterConnTransactor);
    mTheaterConnTransactor->SetTransport(mTheaterConn);
    mTheaterConnTransactor->SetPacketize(TransactorPacketizeTheaterConnInstance());
    AddIdler(mTheaterConnTransactor);

    SetService(SERVICE_TYPE_THEATER, CreateTheaterService(this));
}
// 0x832390A0
void ServiceHubImpl::TearDownTheater()
{
    if (GetTheaterServiceBase() == NULL)
    {
        return;
    }

    DeallocateService(SERVICE_TYPE_THEATER);

    RemoveIdler(mTheaterConnTransactor);
    delete mTheaterConnTransactor; mTheaterConnTransactor = NULL;
    delete mTheaterConn; mTheaterConn = NULL;
}
// 0x832391F0
void ServiceHubImpl::TheaterConnect()
{
    SetUpTheater();

    TransactorImpl *ti = GetTheaterConnTransactorImpl();
    ti->GetStateMachine()->ChangeState(kFeslConnLookingUp, NULL);

    const ServerInfo *serverInfo = GetTitleParameters()->GetServerInfo();
    const char *theaterHostOverride = serverInfo->GetTheaterHostOverride();
    int theaterPort = serverInfo->GetTheaterPortOverride();

    if (theaterHostOverride[0] != '\0')
    {
        Functor2<int, int> namingCb;
        MakeFunctor(namingCb, this, &ServiceHubImpl::NameLookupCompleteTheaterCb);

        if (theaterPort <= 0)
            theaterPort = kDefaultTheaterPort;

        mFeslNaming->GetAddress(theaterHostOverride, theaterPort, namingCb);
    }
    else
    {
        Functor2<int, int> namingCb;
        MakeFunctor(namingCb, this, &ServiceHubImpl::NameLookupCompleteTheaterCb);

        ConnectionImpl *connImpl = static_cast<ConnectionImpl *>(HubSingle::ConnInstance());
        const char *locale = connImpl->GetConnectionParameters()->GetLocale();
        mFeslNaming->GetTheaterConnHost(serverInfo->GetClientString(), locale, theaterPort, namingCb);
    }
}
/// The theater server's address is known (address 0: the lookup failed): connects its socket.
// 0x832393F0
void ServiceHubImpl::NameLookupCompleteTheaterCb(int port, int address)
{
    if (address != 0)
    {

        TransactorImpl *ti = GetTheaterConnTransactorImpl();
        ti->GetStateMachine()->ChangeState(kFeslConnConnecting, NULL);

        mTheaterConnAddress.SetAddress(address);
        mTheaterConnAddress.SetPort(static_cast<unsigned short>(port));
        mTheaterConn->ConnectSocket(&mTheaterConnAddress, false);
    }
    else
    {
        // The name lookup failed.

        ErrorEvent ee(CONN_ERR_NAME_LOOKUP_FAILED);
        TransactorImpl *ti = GetTheaterConnTransactorImpl();
        ti->GetStateMachine()->ChangeState(kFeslConnDisconnected, &ee);
    }

}





/// Closes the FESL, theater and messenger connections that exist (error CONN_ERR_DISCONNECTED).
// 0x83239528
void ServiceHubImpl::DisconnectTransactors()
{
    TransactorImpl *ti;
    ErrorEvent ee(CONN_ERR_DISCONNECTED);

    ti = GetFeslConnTransactorImpl();
    if (ti != NULL)
    {
        ti->GetStateMachine()->ChangeState(kFeslConnDisconnected, &ee);
        mFeslConn->DisconnectSocket();
    }

    ti = GetTheaterConnTransactorImpl();
    if (ti != NULL)
    {
        ti->GetStateMachine()->ChangeState(kFeslConnDisconnected, &ee);
        mTheaterConn->DisconnectSocket();
    }
    ti = GetMessengerConnTransactorImpl();
    if (ti != NULL)
    {
        ti->GetStateMachine()->ChangeState(kFeslConnDisconnected, &ee);
        mMessengerConn->DisconnectSocket();
    }
}






/// Makes the profanity filter service and its Xbox 360 interceptor (once).
// 0x832396B8
void ServiceHubImpl::AllocateProfanityFilterService()
{
    if (GetProfanityFilterServiceBase() == NULL)
    {
        SetService(SERVICE_TYPE_PROFANITY_FILTER, CreateProfanityFilterService(this));

        // Xbox 360: the interceptor filters through Xbox LIVE.

        mXb360ProfanityFilterInterceptor = new Xb360ProfanityFilterInterceptor(static_cast<ProfanityFilterService *>(mServices[SERVICE_TYPE_PROFANITY_FILTER]));
    }

}
// 0x83239758
void ServiceHubImpl::DeallocateProfanityFilterService()
{
    if (GetProfanityFilterServiceBase() != NULL)
    {
        // Xbox 360: the interceptor goes first.

        delete mXb360ProfanityFilterInterceptor;
        mXb360ProfanityFilterInterceptor = NULL;


        DeallocateService(SERVICE_TYPE_PROFANITY_FILTER);
    }
}






Manager::~Manager() {}  // 0x83239800

} // namespace Fesl
