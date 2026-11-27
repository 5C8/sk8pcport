// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ServiceHubImpl: ServiceHub's implementation (services, managers, idlers, server connections).

#ifndef FESL_INTERNAL_SERVICEHUBIMPL_H
#define FESL_INTERNAL_SERVICEHUBIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "titleparametersimpl.h"
#include "eastl/fixed_vector.h"
#include "fesl/servicehub.h"
#include "fesl/debug.h"
#include "fesl/internal/transactorimpl.h"
#include <stddef.h>

namespace Fesl {

class AccountService;
class AchievementService;
class AssociationService;
class ClubService;
class ConnectService;
class AccountServiceInternal;
class AriesConn;
class DomainPartition;
class GameBrowser;
class GameBrowserImpl;
class GameManager;
class GameManagerImpl;
class Idler;
class Manager;
class MessengerService;
class Naming;
class PlasmaUserManager;
class PlayNowService;
class Service;
class TheaterService;
class Transactor;
class TransactorImpl;
class XB360MessengerInterceptor;
class Xb360ProfanityFilterInterceptor;
class Xb360SessionHandler;

/// The one ServiceHub (Create, HubSingle::Instance); services and managers by ServiceType/ManagerType.
class ServiceHubImpl : public ServiceHub, public HeapStore
{
public:
    enum ServiceType
    {
        SERVICE_TYPE_ACCOUNT = 0,
        SERVICE_TYPE_ACHIEVEMENT = 1,
        SERVICE_TYPE_ASSOCIATION = 2,
        SERVICE_TYPE_BLOB = 3,
        SERVICE_TYPE_CHUNK = 4,
        SERVICE_TYPE_CLUB = 5,
        SERVICE_TYPE_CONNECT = 6,
        SERVICE_TYPE_CONTENT = 7,
        SERVICE_TYPE_EXTENSIBLE_MESSAGE = 8,
        SERVICE_TYPE_FEEDBACK = 9,
        SERVICE_TYPE_FIND_PLAYER = 10,
        SERVICE_TYPE_GAMESUMMARY = 11,
        SERVICE_TYPE_HTTPFILE = 12,
        SERVICE_TYPE_MESSENGER = 13,
        SERVICE_TYPE_PLAYNOW = 14,
        SERVICE_TYPE_PRESENCE = 15,
        SERVICE_TYPE_PROFANITY_FILTER = 16,
        SERVICE_TYPE_RANKING = 17,
        SERVICE_TYPE_RECORD = 18,
        SERVICE_TYPE_SUBSCRIPTION = 19,
        SERVICE_TYPE_THEATER = 20,
        SERVICE_TYPE_MAX = 21,
    };
    enum ManagerType
    {
        MANAGER_TYPE_ACHIEVEMENT_MANAGER = 0,
        MANAGER_TYPE_ASSOCIATION_MANAGER = 1,
        MANAGER_TYPE_CLUB_MANAGER = 2,
        MANAGER_TYPE_COMMUNICATOR = 3,
        MANAGER_TYPE_GAMEBROWSER = 4,
        MANAGER_TYPE_GAME_MANAGER = 5,
        MANAGER_TYPE_PLASMA_USER_MANAGER = 6,
        MANAGER_TYPE_PLAYGROUP_MANAGER = 7,
        MANAGER_TYPE_TELEMETRY_MANAGER = 8,
        MANAGER_TYPE_MAX = 9,
    };
    typedef plasma_eastl::fixed_vector<DelayedFunctor,8,1> DelayedDispatchQueue;
private:
    static ServiceHubImpl *gInstance;
    Naming *mFeslNaming;
    Idler *mIdlers[16];
    char mMacAddr[32];
    unsigned long mLastCurMillis;
    Service *mServices[21];
    Manager *mManagers[9];
    Xb360SessionHandler *mXb360SessionHandler;
    XB360MessengerInterceptor *mXB360MessengerInterceptor;
    Xb360ProfanityFilterInterceptor *mXb360ProfanityFilterInterceptor;
    AriesConn *mFeslConn;
    TransactorImpl *mFeslConnTransactor;
    InternetAddress mFeslConnAddress;
    AriesConn *mMessengerConn;
    TransactorImpl *mMessengerConnTransactor;
    InternetAddress mMessengerConnAddress;
    AriesConn *mTheaterConn;
    TransactorImpl *mTheaterConnTransactor;
    InternetAddress mTheaterConnAddress;
    plasma_eastl::fixed_vector<DelayedFunctor,8,1> mDelayedDispatchQueue;

public:




























    static ServiceHubImpl *Create();
    static void Destroy();

    static ServiceHubImpl *Instance() { return ServiceHubImpl::gInstance; }  // 0x8325DDD8



    static void SetInstance(ServiceHubImpl *instance) { ServiceHubImpl::gInstance = instance; }  // 0x832E4E60




    virtual ~ServiceHubImpl();
    static void *operator new(unsigned int, void *);
    static void *operator new(unsigned int size) { return HeapStore::newObject(size, "ServiceHubImpl"); }  // 0x8326DF08



    static void *operator new[](unsigned int);
    void SetUpFeslConn();
    void TearDownFeslConn();
    void FeslConnect();

    TransactorImpl *GetFeslConnTransactorImpl() { return mFeslConnTransactor; }  // 0x8326F598
    Transactor *GetFeslConnTransactor() { return mFeslConnTransactor; }  // 0x832557A8
    void ChangeFeslConnState(int state, void *eventData);
    void SetUpMessenger();
    void TearDownMessenger();
    void MessengerConnect();
    void MessengerDisconnect(int err);

    TransactorImpl *GetMessengerConnTransactorImpl() { return mMessengerConnTransactor; }  // 0x8326F5F8
    Transactor *GetMessengerConnTransactor() { return mMessengerConnTransactor; }  // 0x83269190
    void SetUpTheater();
    void TearDownTheater();
    void TheaterConnect();

    TransactorImpl *GetTheaterConnTransactorImpl() { return mTheaterConnTransactor; }  // 0x8326F658
    Transactor *GetTheaterConnTransactor() { return mTheaterConnTransactor; }  // 0x83273288
    InternetAddress *GetTheaterConnAddress() { return &mTheaterConnAddress; }  // 0x833318C8






    void DisconnectTransactors();
    void Idle();
    void AddIdler(Idler *fi);
    void RemoveIdler(Idler *fi);

    virtual const TitleParametersImpl *GetTitleParameters() const { return TitleParametersImpl::Instance(); }  // 0x8326DF40
    TitleParametersImpl *GetTitleParameters() { return TitleParametersImpl::Instance(); }  // 0x8325DA70






    virtual const DomainPartition *GetDefaultDomainPartition() const;

    const char *GetMacAddr() const { return mMacAddr; }  // 0x83253F80
    Naming *GetNaming() { return mFeslNaming; }  // 0x8325E778






    const char *GetPlatform() const;
    unsigned int GetLocalIPAddress() const;
    void SetService(ServiceHubImpl::ServiceType type, Service *service);
    void DeallocateService(ServiceHubImpl::ServiceType type);
    void SetManager(ServiceHubImpl::ManagerType type, Manager *manager);
    void DeallocateManager(ServiceHubImpl::ManagerType type);


    // Get<Service>() verifies the service exists and returns it as its class (Service is its first base, so
    // the cast keeps the pointer); Get<Service>Base() returns the slot. One per line: verify reports __LINE__.
    #define FESL_SERVICEHUBIMPL_SERVICE(ServiceClass, serviceType) \
        virtual ServiceClass *Get##ServiceClass() { FESL_VERIFY(mServices[serviceType] != NULL && #ServiceClass" is NULL!"); return (ServiceClass *)mServices[serviceType]; } \
        Service *Get##ServiceClass##Base() const { return mServices[serviceType]; }
    FESL_SERVICEHUBIMPL_SERVICE(AccountService, SERVICE_TYPE_ACCOUNT)                       // 0x8326DF70, 0x8328E378
    FESL_SERVICEHUBIMPL_SERVICE(AchievementService, SERVICE_TYPE_ACHIEVEMENT)               // 0x8326E018, 0x8328E3A8
    FESL_SERVICEHUBIMPL_SERVICE(AssociationService, SERVICE_TYPE_ASSOCIATION)               // 0x8326E0C0, 0x8328E3D8
    FESL_SERVICEHUBIMPL_SERVICE(BlobService, SERVICE_TYPE_BLOB)                             // 0x8326E168, 0x8328E408
    FESL_SERVICEHUBIMPL_SERVICE(ChunkService, SERVICE_TYPE_CHUNK)                           // 0x8326E210, 0x8328E438
    FESL_SERVICEHUBIMPL_SERVICE(ClubService, SERVICE_TYPE_CLUB)                             // 0x8326E2B8, 0x8328E468
    FESL_SERVICEHUBIMPL_SERVICE(ConnectService, SERVICE_TYPE_CONNECT)                       // 0x8326E360, 0x8328E498
    FESL_SERVICEHUBIMPL_SERVICE(ContentService, SERVICE_TYPE_CONTENT)                       // 0x8326E408
    FESL_SERVICEHUBIMPL_SERVICE(ExtensibleMessageService, SERVICE_TYPE_EXTENSIBLE_MESSAGE)  // 0x8326E4B0, 0x8328E4C8
    FESL_SERVICEHUBIMPL_SERVICE(FeedbackService, SERVICE_TYPE_FEEDBACK)                     // 0x8326E558, 0x8328E4F8
    FESL_SERVICEHUBIMPL_SERVICE(FindPlayerService, SERVICE_TYPE_FIND_PLAYER)                // 0x8326E600, 0x8328E528
    FESL_SERVICEHUBIMPL_SERVICE(GameSummaryService, SERVICE_TYPE_GAMESUMMARY)               // 0x8326E6A8, 0x8328E558
    FESL_SERVICEHUBIMPL_SERVICE(HTTPFileService, SERVICE_TYPE_HTTPFILE)                     // 0x8326E750
    FESL_SERVICEHUBIMPL_SERVICE(MessengerService, SERVICE_TYPE_MESSENGER)                   // 0x8326E7F8, 0x8326F5C8
    FESL_SERVICEHUBIMPL_SERVICE(PlayNowService, SERVICE_TYPE_PLAYNOW)                       // 0x8326E8A0, 0x8328E588
    FESL_SERVICEHUBIMPL_SERVICE(PresenceService, SERVICE_TYPE_PRESENCE)                     // 0x8326E948, 0x8328E5B8
    FESL_SERVICEHUBIMPL_SERVICE(ProfanityFilterService, SERVICE_TYPE_PROFANITY_FILTER)      // 0x8326E9F0, 0x8326F688
    FESL_SERVICEHUBIMPL_SERVICE(RankingService, SERVICE_TYPE_RANKING)                       // 0x8326EA98, 0x8328E5E8
    FESL_SERVICEHUBIMPL_SERVICE(RecordService, SERVICE_TYPE_RECORD)                         // 0x8326EB40, 0x8328E618
    FESL_SERVICEHUBIMPL_SERVICE(SubscriptionService, SERVICE_TYPE_SUBSCRIPTION)             // 0x8326EBE8, 0x8328E648
    FESL_SERVICEHUBIMPL_SERVICE(TheaterService, SERVICE_TYPE_THEATER)                       // 0x8326EC90, 0x8326F628
    #undef FESL_SERVICEHUBIMPL_SERVICE

    // The managers, likewise (each has Manager as its first base, so the cast does not move the
    // pointer). Only the getters PlasmaSDK calls were compiled into the binary: the addresses on
    // each line. The verify reports __LINE__ 254..262.
    #define FESL_SERVICEHUBIMPL_MANAGER(ManagerClass, managerType) \
        virtual ManagerClass *Get##ManagerClass() { FESL_VERIFY(mManagers[managerType] != NULL && #ManagerClass" is NULL!"); return (ManagerClass *)mManagers[managerType]; } \
        Manager *Get##ManagerClass##Base() const { return mManagers[managerType]; }

    FESL_SERVICEHUBIMPL_MANAGER(AchievementManager, MANAGER_TYPE_ACHIEVEMENT_MANAGER)       // 0x8326ED38
    FESL_SERVICEHUBIMPL_MANAGER(AssociationManager, MANAGER_TYPE_ASSOCIATION_MANAGER)       // 0x8326EDE0
    FESL_SERVICEHUBIMPL_MANAGER(ClubManager, MANAGER_TYPE_CLUB_MANAGER)                     // 0x8326EE88
    FESL_SERVICEHUBIMPL_MANAGER(Communicator, MANAGER_TYPE_COMMUNICATOR)                    // 0x8326EF30, 0x832A9198
    FESL_SERVICEHUBIMPL_MANAGER(GameBrowser, MANAGER_TYPE_GAMEBROWSER)                      // 0x8326EFD8, 0x832A91C8
    FESL_SERVICEHUBIMPL_MANAGER(GameManager, MANAGER_TYPE_GAME_MANAGER)                     // 0x8326F080, 0x832C82C0
    FESL_SERVICEHUBIMPL_MANAGER(PlasmaUserManager, MANAGER_TYPE_PLASMA_USER_MANAGER)        // 0x8326F128
    FESL_SERVICEHUBIMPL_MANAGER(PlayGroupManager, MANAGER_TYPE_PLAYGROUP_MANAGER)           // 0x8326F1D0, 0x8326A260
    FESL_SERVICEHUBIMPL_MANAGER(TelemetryManager, MANAGER_TYPE_TELEMETRY_MANAGER)           // 0x8326F278, 0x83270740
    #undef FESL_SERVICEHUBIMPL_MANAGER

    void AllocateProfanityFilterService();
    void DeallocateProfanityFilterService();
    AccountServiceInternal *GetAccountServiceInternal() { return (AccountServiceInternal *)GetAccountServiceBase(); }  // 0x832A8450
    GameManagerImpl *GetGameManagerImpl() const { return (GameManagerImpl *)GetGameManagerBase(); }  // 0x832C8290
    GameBrowserImpl *GetGameBrowserImpl() const { return (GameBrowserImpl *)GetGameBrowserBase(); }  // 0x833335C8







    Xb360SessionHandler *GetXb360SessionHandler() const { return mXb360SessionHandler; }  // 0x8333A828
    XB360MessengerInterceptor *GetXB360MessengerInterceptor() const { return mXB360MessengerInterceptor; }  // 0x833774E8



    AriesConn *GetFeslConn() { return mFeslConn; }  // 0x8325E7A8
    AriesConn *GetMessengerConn() { return mMessengerConn; }  // 0x832E4E00
    AriesConn *GetTheaterConn() { return mTheaterConn; }  // 0x832C8260

    void AddDelayedDispatch(DelayedFunctor &fn);

private:
    ServiceHubImpl();

    void NameLookupCompleteFeslCb(int port, int address);

    void NameLookupCompleteTheaterCb(int port, int address);

    void NameLookupCompleteMessengerCb(int port, int address);

    void FlushDelayedDispatchQueue();
};

} // namespace Fesl

#endif // FESL_INTERNAL_SERVICEHUBIMPL_H
