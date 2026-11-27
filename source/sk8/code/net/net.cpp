// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::Network and NetworkImpl: start-up and shut-down of the online layer (DirtySock, Plasma, the
/// HTTP and network file devices) and the handling of the game's online input events.

#include "net.h"

#include "dirtydefs.h"
#include "netachievements.h"
#include "netconn.h"
#include "nethttpfile.h"
#include "netjuice.h"
#include "NetUtil.h"
#include "fe/fe.h"
#include "fe/localize/languagemanager.h"
#include "fe/systemhud.hpp"
#include "fesl/achievementmanager/achievementmanager.h"
#include "fesl/alloc.h"
#include "fesl/associationmanager/associationlist.h"
#include "fesl/associationmanager/associationmanager.h"
#include "fesl/attributemap.h"
#include "fesl/communicator/commlist.h"
#include "fesl/communicator/communicator.h"
#include "fesl/communicator/commuser.h"
#include "fesl/debug.h"
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/gamebrowser/gamebrowserlobby.h"
#include "fesl/owner.h"
#include "fesl/titleparameters.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/modules/gamemodule.h"
#include "net/xbox2/netutil.h"
#include "netdriver/dirtysockconnection.h"
#include "netdriver/netdriver.h"
#include "rw/core/stdc/string.h"
#include "rw/core/timer/detail/inlines.h"
#include "scaffold/core/confman/inifile.h"
#include "scaffold/util/singletonholder.h"
#include "fesl/feslgeneral.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "EASTL/algorithm.h"

#include <string.h>
#include <utility>
#include <winnt.h>
#include <winsockx.h>
#include <xtl.h>

/// Plasma and DirtySock debug output that is not worth printing (matched by prefix).
static const char *const kIgnoreStrings[5] = { "GM: Could not enter Critical Section. Unsafe allowed.", "voipconnection:", "netgamelink: error 0 sending packet", "netgamelink: processing missed event", "commudp: send overflow" };
/// How often the presence stack commits the user's rich presence, in seconds.
static const float kPresenceUpdateTime = 8.0f;

namespace {

/// The title parameters' SKU, client version and client string.
const char *kJunkSKU = "1829831";
const char *kVersion = "1.0";
const char *kClientString = "skate-360";

typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorHolder;

enum
{
    /// Fesl::ALLOCATION_TYPE_TEMPORARY_USE (PlasmaSDK's internal allocimpl.h): the allocation type
    /// PlasmaAlloc serves from temporary (low) memory.
    kPlasmaAllocationTypeTemporaryUse = 2,
    /// The Xbox 360 title id of skate.
    kXb360TitleId = 0x45410813,
    /// The port of the Plasma (FESL) server.
    kFeslPort = 18410,
    /// The thread priority boost while the main thread pumps Plasma (Idle).
    kPlasmaIdlePriorityBoost = 2,
    /// The Xbox 360 key registrations DirtySock needs.
    kXNetKeyRegMax = 4,
    /// OutputEvent_Error codes of DoConnect: the signed-in user is a guest, the network cable is
    /// unplugged.
    kConnectErrorGuestUser = 3,
    kConnectErrorNoEthernetLink = 6,
};

/// Destination of a message to the game host (OutboundMessageQueue sends it to the host player).
const __int64 kGameHostDestID = -2;

/// Holds the Fesl lock (Fesl::Threads) for its scope.
struct AutoFeslLock
{
    AutoFeslLock();

    ~AutoFeslLock();
};

/// Raises the calling thread's priority for its scope.
struct AutoThreadBoost
{
    int mPriority;

    AutoThreadBoost(int boost);

    ~AutoThreadBoost();
};

/**
  \brief The allocate function of PlasmaSDK (Fesl::Allocator): online memory, temporary allocations from
         low memory.
  \param size    The size in bytes (0: no allocation).
  \param reason  The allocation's debug name.
  \param at      The Fesl allocation type.
  \return        The block, NULL for size 0.
*/
// 0x82CD64C0
void *PlasmaAlloc(unsigned int size, const char *reason, unsigned int at)
{
    if (size == 0)
    {
        return NULL;
    }

    if (at != kPlasmaAllocationTypeTemporaryUse)
    {
        return XAllocatorHolder::Get().GetCoreAllocator(kMemCategory_Online).Alloc(size, reason, EA::Allocator::MEM_PERM);
    }

    return XAllocatorHolder::Get().GetCoreAllocator(kMemCategory_Online).Alloc(size, reason, EA::Allocator::MEM_TEMP);
}

/**
  \brief The free function of PlasmaSDK.
*/
// 0x82CD65C0
void PlasmaFree(void *ptr, unsigned int at)
{
    XAllocatorHolder::Get().GetCoreAllocator(kMemCategory_Online).Free(ptr, 0);
}

/**
  \brief PlasmaSDK's assert handler: fails an xcore assert.
*/
// 0x82CBEA20
void PlasmaAsserter(const char *expr, const char *file, long line)
{
    xcore::FailAssert(expr, file, line);
    DebugBreak();
}

/**
  \brief Whether a Plasma or DirtySock debug message starts with one of kIgnoreStrings.
*/
// 0x82CBEA50
bool IsIgnored(const char *msg)
{
    for (int i = 0; i < (int)(sizeof(kIgnoreStrings) / sizeof(kIgnoreStrings[0])); ++i)
    {
        if (rw::core::stdc::StringnCompare(msg, kIgnoreStrings[i], rw::core::stdc::StringLength(kIgnoreStrings[i])) == 0)
        {
            return true;
        }
    }

    return false;
}

/**
  \brief DirtySock's debug output hook: prints the text on the Plasma channel unless it is ignored.
*/
// 0x82CBEAD0
int DirtyDebugLogger(void *formal, const char *pText)
{
    if (!IsIgnored(pText))
    {
#line 161
        XCORE_PRINT("Plasma", "%s", pText);
    }

    return 0;
}

/**
  \brief PlasmaSDK's logger: prints the message on the Plasma channel unless it is ignored.
*/
// 0x82CBEB58
void PlasmaLogger(void *data, const char *msg)
{
    if (!IsIgnored(msg))
    {
#line 172
        XCORE_PRINT("Plasma", msg);
    }
}

/**
  \brief The allocate function of the online code (OnlineAlloc): online memory.
*/
// 0x82CD6668
void *Sk8NetAlloc(unsigned int size, const char *debugName)
{
    return XAllocatorHolder::Get().GetCoreAllocator(kMemCategory_Online).Alloc(size, debugName, EA::Allocator::MEM_PERM);
}

/**
  \brief The free function of the online code (OnlineFree).
*/
// 0x82CD6700
void Sk8NetFree(void *ptr)
{
    XAllocatorHolder::Get().GetCoreAllocator(kMemCategory_Online).Free(ptr, 0);
}

// 0x82CBEBD8
AutoFeslLock::AutoFeslLock()
{
    Fesl::Threads::Instance()->Enter();
}

// 0x82CBEC28
AutoFeslLock::~AutoFeslLock()
{
    Fesl::Threads::Instance()->Leave();
}

/**
  \brief Raises the thread's priority by boost until the destructor restores it.
*/
// 0x82CBEC68
AutoThreadBoost::AutoThreadBoost(int boost)
    : mPriority(EA::Thread::GetThreadPriority())
{
    EA::Thread::SetThreadPriority(mPriority + boost);
}

// 0x82CBECC8
AutoThreadBoost::~AutoThreadBoost()
{
    EA::Thread::SetThreadPriority(mPriority);
}

/**
  \brief The Plasma locale of the game's language (US English for English and anything unknown).
*/
// 0x82CBECD8
const char *GetCurrentLocale()
{
    const char *locale;
    switch (Sk8::FE::LanguageManager::GetCurrentLanguage())
    {
        case Sk8::FE::LanguageManager::eLANGUAGE_ENGLISH:
            locale = Fesl::FeslLocale::ENGLISH_US;
            break;
        case Sk8::FE::LanguageManager::eLANGUAGE_FRENCH:
            locale = Fesl::FeslLocale::FRENCH;
            break;
        case Sk8::FE::LanguageManager::eLANGUAGE_GERMAN:
            locale = Fesl::FeslLocale::GERMAN;
            break;
        case Sk8::FE::LanguageManager::eLANGUAGE_ITALIAN:
            locale = Fesl::FeslLocale::ITALIAN;
            break;
        case Sk8::FE::LanguageManager::eLANGUAGE_SPANISH:
            locale = Fesl::FeslLocale::SPANISH;
            break;
        default:
            locale = Fesl::FeslLocale::ENGLISH_US;
            break;
    }

    return locale;
}

} // namespace

namespace Sk8 {
namespace Net {

/**
  \brief Starts the online layer: the memory hooks, the Juice Plasma test API, Plasma's debug hooks,
         DirtySock and the HTTP file device, then the Plasma title parameters and services, the main menu
         presence, the offline achievements, and the Plasma hub with its listeners.
  \param net  The Network that owns this object.
*/
// 0x82CFEA88
NetworkImpl::NetworkImpl(Network *net)
    : DefConnectionListener(this),
      mNet(net),
      mConfig(),
      mListeners(),
      mPresenceManager(this),
      mPresenceStack(mPresenceManager, kPresenceUpdateTime),
      mAssociationManagerListener(this),
      mGameManagerListener(this),
      mMessageQueue(),
      mPlayNowManager(mConfig.GetPlayNowSettings(), this),
      mTransactionManager(this),
      mAchievementManagerListener(this),
      mTimer(rw::core::timer::Stopwatch::UnitsSeconds),
      mPresenceHandler(),
      mMassive(),
      mIsConnectionReady(false),
      mGameInvite(),
      mNetworkConnection(NULL),
      mNetworkFileDriver(NULL),
      mIsBootFlowCompleted(false)
{
    gNetworkImpl = this;

    OnlineInit(Sk8NetAlloc, Sk8NetFree);
    Fesl::Allocator::Init(PlasmaAlloc, PlasmaFree);
    SingletonHolder<JuicePlasma, DynamicMemorySingletonTypeTraits<JuicePlasma> >::CreateInstance();
    Fesl::Debug::Init();
    Fesl::Debug::Instance()->SetLogger(NULL, PlasmaLogger);
    Fesl::Debug::Instance()->SetAsserter(PlasmaAsserter);

    InitDirty();
    InitHttpFileDevice();
    mConfig.LoadLocalSettings();

    Fesl::TitleParameters *titleParams = Fesl::TitleParameters::GetXb360(kJunkSKU, kVersion, kXb360TitleId, kClientString, kFeslPort, mConfig.GetConnectionSettings().mServerEnvironment);
    Fesl::FrameworkParameters *frameworkParams = titleParams->GetFrameworkParameters();
    Fesl::GameManagerParameters *gameManagerParams = titleParams->GetGameManagerParams();
    Fesl::ServiceRegistrar *serviceRegistrar = titleParams->GetServiceRegistrar();

    // The game starts DirtySock itself (InitDirty) and prints its output through DirtyDebugLogger.
    frameworkParams->SetOptions(Fesl::FrameworkParameters::OPTION_DIRTYSOCK_NO_AUTO_INIT | Fesl::FrameworkParameters::OPTION_DIRTYSOCK_NO_CAPTURE_DEBUG_OUTPUT);
    frameworkParams->SetPS3SysutilCallback(true, 3);
    frameworkParams->SetVoipCodec(Fesl::FrameworkParameters::VOIP_CODEC_DEFAULT);
    gameManagerParams->SetDisableTunnelingOverride(false);
    gameManagerParams->SetEnableUnsafeGamePacketDelivery(true);
    gameManagerParams->SetMaxPossibleGamePlayerCount(MAX_NET_PLAYERS);
    gameManagerParams->SetGameNetworkQueueLength(192, 64);

    serviceRegistrar->RegisterBlobService();
    serviceRegistrar->RegisterGameSummaryService();
    serviceRegistrar->RegisterHttpFileService();
    serviceRegistrar->RegisterPresenceService();
    serviceRegistrar->RegisterRankingService();
    serviceRegistrar->RegisterRecordService();
    serviceRegistrar->RegisterAssociationManager();
    serviceRegistrar->RegisterCommunicator();
    serviceRegistrar->RegisterGameManager();
    serviceRegistrar->RegisterTelemetryManager();

    mPresenceHandler = PushPresence("NetWorkingCore");
    mPresenceHandler->SetPresence(NP_InMainMenu);

    // The achievements Plasma grants offline: award id, group and Xbox 360 achievement id of each.
    Fesl::AchievementManagerParameters *achievementParams = titleParams->GetAchievementManagerParams();
    Fesl::OfflineAwardIdTuple achievements[AT_Count];
    for (int type = 0; type < AT_Count; ++type)
    {
        achievements[type].SetAchievementId(GetAchievementId((AchievementType)type));
        achievements[type].SetGroupId(GetAchievementGroup((AchievementType)type));
        achievements[type].SetXbox360Id(GetAchievementPlatformId((AchievementType)type));
    }
    achievementParams->SetOfflineAwardIdTuples(achievements, AT_Count);
    serviceRegistrar->RegisterAchievementManager();

#line 399
    XCORE_ASSERT(Fesl::HubSingle::Init( titleParams ) == Fesl::ERR_OK);
    Fesl::HubSingle::ConnInstance()->AddListener(this);
    if (GetAchievementManager() != NULL)
    {
        GetAchievementManager()->AddListener(&mAchievementManagerListener);
    }
    Fesl::HubSingle::Idle();

    mTimer.Reset();
    mTimer.Start();
}

/**
  \brief Shuts the online layer down at once (fatal error): drops the listeners, leaves the game and
         disconnects, pumping Plasma until both are done, then shuts DirtySock down. The Fesl lock is
         taken and never released.
*/
// 0x82CD67A8
void NetworkImpl::PanicExit()
{
    Fesl::Threads::Instance()->Enter();
    mListeners.clear();
    Fesl::HubSingle::ConnInstance()->RemoveListener(this);

    Fesl::GameManagerGame *game = GetGame();
    if (game != NULL)
    {
        game->LeaveGame();
        while (GetGame() != NULL)
        {
            Fesl::HubSingle::Idle();
        }
    }

    if (IsConnected())
    {
        Fesl::HubSingle::ConnInstance()->Disconnect(Fesl::GOODBYE_CLIENT_NORMAL, "");
        while (IsConnected())
        {
            Fesl::HubSingle::Idle();
        }
    }

    NetConnShutdown(0);
}

/**
  \brief Destroys the Plasma hub, its debug hooks and allocator, and releases the presence handle.
*/
// 0x82CFFA50
NetworkImpl::~NetworkImpl()
{
    Fesl::HubSingle::Destroy();
    Fesl::Debug::Destroy();
    Fesl::Allocator::Destroy();
    mPresenceHandler = NULL;
    gNetworkImpl = NULL;
}

/**
  \brief Starts Xbox 360 networking (without security, for DirtySock) and DirtySock with its debug
         output hook.
*/
// 0x82CBEDC8
void NetworkImpl::InitDirty()
{
    XNetStartupParams XNetParams;
    memset(&XNetParams, 0, sizeof(XNetParams));
    XNetParams.cfgSizeOfStruct = sizeof(XNetStartupParams);
    XNetParams.cfgKeyRegMax = kXNetKeyRegMax;
    XNetParams.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
    if (XNetStartup(&XNetParams) != 0)
    {
#line 482
        XCORE_ASSERT(0);
    }

    NetPrintfHook(DirtyDebugLogger, (void *)"dirty sock");   // VC8 converted the literal to void * implicitly
    NetConnStartup(NULL);
}

/**
  \brief Registers the "http:" file device and, when netdriver.ini names a host, connects to that
         network file server and makes its "remote:" device the current directory.
*/
// 0x82CD6960
void NetworkImpl::InitHttpFileDevice()
{
    rw::core::filesys::Manager *fileManager = rw::core::filesys::Manager::GetInstance();
    fileManager->RegisterDevice(new ("HttpFileDevice") HttpFileDevice(XAllocatorHolder::Get().GetCoreAllocator(kMemCategory_Online), 0x8000), 0);

    cIniFile iniFile;
    if (iniFile.Read("netdriver.ini"))
    {
        const char *hostIp = iniFile.GetString("NetDriver", "HostIp");
        const char *hostDir = iniFile.GetString("NetDriver", "HostDir");
        int port = 0;
        iniFile.GetInt("NetDriver", "HostPort", port);

        if (hostIp != NULL && hostDir != NULL && port != 0)
        {
            xcore::ConsolePrintFunction("NetDriver: Ip: %s:%d, Dir: %s\n", hostIp, port, hostDir);
            mNetworkConnection = new (kMemCategory_System, "NetworkConn", EA::Allocator::MEM_PERM) rw::core::filesys::DirtysockConnection();
            mNetworkConnection->Connect(hostIp, port);
#line 530
            XCORE_ASSERT(mNetworkConnection->IsConnected());
            mNetworkFileDriver = new (kMemCategory_System, "NetworkDriver", EA::Allocator::MEM_PERM) rw::core::filesys::NetFileDeviceDriver("remote:", hostDir, mNetworkConnection);
            fileManager->RegisterDevice(mNetworkFileDriver, 0);
            fileManager->AddSearchLocation(mNetworkFileDriver->GetName(), 1);
            fileManager->SetCWD(mNetworkFileDriver->GetName());
        }
    }
}

// 0x82CBEE88
const Config &NetworkImpl::GetConfig() const
{
    return mConfig;
}

/**
  \brief Per-frame update, skipped when another thread holds the Fesl lock: sends the queued messages,
         pumps Plasma (main thread only, at a raised priority), delivers the received messages and
         updates the presence stack.
*/
// 0x82D02D58
void NetworkImpl::Idle()
{
    if (Fesl::Threads::Instance()->TryEnter())
    {
        mMessageQueue.Flush();

        if (Sk8::SK8App->GetMainThreadId() == EA::Thread::GetThreadId())
        {
            AutoThreadBoost boost(kPlasmaIdlePriorityBoost);
            Fesl::HubSingle::Idle();
        }

        mGameManagerListener.Flush();
        mPresenceStack.Update(mTimer.GetElapsedTimeFloat());
        mTimer.Restart();

        Fesl::Threads::Instance()->Leave();
    }
}

// 0x82D00028
void NetworkImpl::UpdatePresentation(float dT)
{
    mMassive.Update(dT);
}

// 0x82CBEE98
void NetworkImpl::EnablePresentation(bool enable)
{
    mMassive.Enable(enable);
}

/**
  \brief Sends the queued messages now and restarts the presence timer.
  \return The result of OutboundMessageQueue::Flush.
*/
// 0x82D02E90
int NetworkImpl::Flush()
{
    AutoFeslLock lock;
    mTimer.Restart();
    return mMessageQueue.Flush();
}

// 0x82CBEEA8
GameInvite *NetworkImpl::GetGameInvite()
{
    return &mGameInvite;
}

/**
  \brief Whether a game invite is waiting for the boot flow to finish.
*/
// 0x82CBEEB8
bool NetworkImpl::HasPendingGameInvite()
{
    if (mIsBootFlowCompleted)
    {
        return mGameInvite.mUserIndex != -1;
    }

    return false;
}

/**
  \brief Asks the front end to confirm the pending game invite.
*/
// 0x82CEC6D0
void NetworkImpl::HandleGameInvite()
{
    Flow::Manager &flowMan = Sk8::SK8App->GetFlowMan();
    flowMan.SendMessage(new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Flow::StateMessage_FE_ConfirmGameInvite(mGameInvite));
}

// 0x82CBEEF0
void NetworkImpl::ClearPendingGameInvite()
{
    mGameInvite.Reset();
}

// 0x82CBEF18
void NetworkImpl::SetBootFlowCompleted(bool isCompleted)
{
    mIsBootFlowCompleted = isCompleted;
}

/**
  \brief Sends an output event to one registered listener or to all of them.
  \param event     The event.
  \param listener  The listener (ignored when not registered), NULL for all.
*/
// 0x82CFFD20
void NetworkImpl::BroadcastEvent(const OutputEvent &event, IEventListener *listener)
{
    AutoFeslLock lock;

    if (listener != NULL)
    {
        if (eastl::find(mListeners.begin(), mListeners.end(), listener) != mListeners.end())
        {
            listener->OnEvent(event);
        }
    }
    else
    {
        // A copy: listeners may unregister while they handle the event.
        EventListeners temp(mListeners);
        for (EventListeners::iterator it = temp.begin(), itEnd = temp.end(); it != itEnd; ++it)
        {
            (*it)->OnEvent(event);
        }
    }
}

/**
  \brief Sends a received message to all registered listeners.
  \param message  The message.
  \param srcId    The sender's peer id.
*/
// 0x82CFFEA0
void NetworkImpl::BroadcastMessage(const Ptr<Message> &message, __int64 srcId)
{
    AutoFeslLock lock;

    // A copy: listeners may unregister while they handle the message.
    EventListeners temp(mListeners);
    for (EventListeners::iterator it = temp.begin(), itEnd = temp.end(); it != itEnd; ++it)
    {
        (*it)->OnMessage(message, srcId);
    }
}

// 0x82CFC2F8
int NetworkImpl::StartTransaction(const Ptr<ITransaction> &transaction, IEventListener *listener)
{
    AutoFeslLock lock;
    return mTransactionManager.StartTransaction(transaction, listener);
}

// 0x82CFB108
void NetworkImpl::CancelTransaction(int transactionId)
{
    AutoFeslLock lock;
    mTransactionManager.CancelTransaction(transactionId);
}

/**
  \brief Queues a message for a peer, and sends the queues at once when flush is set.
*/
// 0x82D02F90
void NetworkImpl::SendMessage(const Ptr<Message> &message, __int64 destId, bool flush)
{
    AutoFeslLock lock;
#line 675
    XCORE_ASSERT(message.get() != NULL);
    mMessageQueue.QueueMessage(message, destId);
    if (flush)
    {
        mMessageQueue.Flush();
    }
}

/**
  \brief Pushes a rich presence request on the presence stack.
*/
// 0x82CFB190
Ptr<IPresenceHandle> NetworkImpl::PushPresence(const char *debugName)
{
    AutoFeslLock lock;
    return mPresenceStack.Push(debugName);
}

/**
  \brief Handles an input event of the game (Network::PostEvent) under the Fesl lock.
*/
// 0x82D03078
void NetworkImpl::HandleEvent(const InputEvent &event)
{
    AutoFeslLock lock;

    switch (event.mType)
    {
        case IE_CreateAccount:
            DoCreateAccount(static_cast<const InputEvent_CreateAccount &>(event));
            break;
        case IE_Connect:
            DoConnect(static_cast<const InputEvent_Connect &>(event));
            break;
        case IE_Disconnect:
            DoDisconnect(static_cast<const InputEvent_Disconnect &>(event));
            break;
        case IE_EnumGames:
            DoEnumGames(static_cast<const InputEvent_EnumGames &>(event));
            break;
        case IE_JoinGame:
            DoJoinGame(static_cast<const InputEvent_JoinGame &>(event));
            break;
        case IE_JoinGame_UserId:
            DoJoinGame_UserId(static_cast<const InputEvent_JoinGame_UserId &>(event));
            break;
        case IE_LeaveGame:
            DoLeaveGame(static_cast<const InputEvent_LeaveGame &>(event));
            break;
        case IE_SetVoiceEnable:
            DoSetVoiceEnable(static_cast<const InputEvent_SetVoiceEnable &>(event));
            break;
        case IE_StartGame:
            DoStartGame(static_cast<const InputEvent_StartGame &>(event));
            break;
        case IE_GetFriendList:
            DoGetFriendList(static_cast<const InputEvent_GetFriendList &>(event));
            break;
        case IE_GetSkatingWith:
            DoGetSkatingWith(static_cast<const InputEvent_GetSkatingWith &>(event));
            break;
        case IE_ShowPlayerReview:
            DoShowPlayerReview(static_cast<const InputEvent_ShowPlayerReview &>(event));
            break;
        case IE_ShowFriendsRequest:
            DoShowFriendsRequest(static_cast<const InputEvent_ShowFriendsRequest &>(event));
            break;
        case IE_ShowGamerCard:
            DoShowGamerCard(static_cast<const InputEvent_ShowGamerCard &>(event));
            break;
        case IE_ShowMessageCompose:
            DoShowMessageCompose(static_cast<const InputEvent_ShowMessageCompose &>(event));
            break;
        case IE_ShowGameInvite:
            DoShowGameInvite(static_cast<const InputEvent_ShowGameInvite &>(event));
            break;
        case IE_PlayNow:
            DoPlayNow(static_cast<const InputEvent_PlayNow &>(event));
            break;
        case IE_CancelPlayNow:
            DoCancelPlayNow(static_cast<const InputEvent_CancelPlayNow &>(event));
            break;
        case IE_GetRecentSkatersList:
            DoGetRecentSkatersList(static_cast<const InputEvent_GetRecentSkatersList &>(event));
            break;
        case IE_AddRecentPlayersToList:
            DoAddRecentPlayersToList(static_cast<const InputEvent_AddRecentPlayersToList &>(event));
            break;
        case IE_RemoveRecentPlayersFromList:
            DoRemoveRecentPlayersFromList(static_cast<const InputEvent_RemoveRecentPlayersFromList &>(event));
            break;
        case IE_DeleteAllRecentPlayers:
            DoDeleteAllRecentPlayers(static_cast<const InputEvent_DeleteAllRecentPlayers &>(event));
            break;
        case IE_JoinGame_GameInvite:
            DoJoinGame_GameInvite(static_cast<const InputEvent_JoinGame_GameInvite &>(event));
            break;
        case IE_LookupGame:
            DoLookupGame(static_cast<const InputEvent_LookupGame &>(event));
            break;
        case IE_GrantAchievement:
            DoGrantAchievement(static_cast<const InputEvent_GrantAchievement &>(event));
            break;
        case IE_RemoveAchievement:
            DoRemoveAchievement(static_cast<const InputEvent_RemoveAchievement &>(event));
            break;
        case IE_LookupProgression:
            DoLookupProgression(static_cast<const InputEvent_LookupProgression &>(event));
            break;
        default:
#line 734
            XCORE_ASSERT(0);
            break;
    }
}

// 0x82CF47F8
void NetworkImpl::RegisterListener(IEventListener *listener)
{
    AutoFeslLock lock;
    mListeners.push_back(listener);
}

/**
  \brief Removes a registered listener (asserts that it was registered).
*/
// 0x82CE99F8
void NetworkImpl::UnregisterListener(IEventListener *listener)
{
    AutoFeslLock lock;
    EventListeners::iterator it = eastl::remove(mListeners.begin(), mListeners.end(), listener);
#line 749
    XCORE_ASSERT(it != mListeners.end());
    mListeners.erase(it, mListeners.end());
}

/**
  \brief Starts the creation of a Plasma account with the user's e-mail choices.
*/
// 0x82CCD968
void NetworkImpl::DoCreateAccount(const InputEvent_CreateAccount &event)
{
    Fesl::CreateAccountParameters params(NULL, NULL, NULL, NULL, NULL, NULL, NULL, event.mAllowEAEmail, event.mAllow3rdEmail, false, NULL, 0);
    Fesl::HubSingle::ConnInstance()->CreateAccount(&params);
}

/**
  \brief Connects to Plasma, or finishes a connection already under way: guest users and an
         unplugged cable fail with an error event, an unauthenticated connection authenticates and a
         ready one reports OE_Connected again.
*/
// 0x82CD6C70
void NetworkImpl::DoConnect(const InputEvent_Connect &event)
{
    if (XenonSystemHudMonitor::IsCurrentUserSignedIn(false) && IsUserGuest(XenonSystemHudMonitor::GetUserIndex()))
    {
        BroadcastEvent(OutputEvent_Error(OE_ERROR_CONNECTION_FAILED, kConnectErrorGuestUser), NULL);
    }
    else if ((XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) != 0)
    {
        const Fesl::ConnectionParameters::LoginMode loginMode = event.mSilent ? Fesl::ConnectionParameters::SILENT_LOGIN : Fesl::ConnectionParameters::REQUIRES_LOGIN;
        const int controllerPort = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().GetLockedControllerPort();
        Fesl::ConnectionParameters connectionParams(GetCurrentLocale(), loginMode, controllerPort < 0 ? 0 : controllerPort, NULL);

        switch (Fesl::HubSingle::ConnInstance()->GetStatus())
        {
            case Fesl::CONNECTION_STARTED:
            case Fesl::CONNECTION_CONNECTING:
            case Fesl::CONNECTION_CONNECTED:
                // Under way.
                break;
            case Fesl::CONNECTION_NON_AUTH_READY:
                Fesl::HubSingle::ConnInstance()->Authenticate();
                break;
            case Fesl::CONNECTION_READY:
                BroadcastEvent(OutputEvent_Connected(NULL), NULL);
                break;
            default:
                Fesl::HubSingle::ConnInstance()->Connect(&connectionParams);
                break;
        }
    }
    else
    {
        BroadcastEvent(OutputEvent_Error(OE_ERROR_CONNECTION_FAILED, kConnectErrorNoEthernetLink), NULL);
    }
}

// 0x82CBEF28
void NetworkImpl::DoDisconnect(const InputEvent_Disconnect &event)
{
    Fesl::HubSingle::ConnInstance()->Disconnect(Fesl::GOODBYE_CLIENT_NORMAL, "");
}

/**
  \brief Updates the game list of the first lobby (filtered by one attribute when the event names
         one); without lobbies, requests the lobby list and reports an empty game list.
*/
// 0x82CE53B0
void NetworkImpl::DoEnumGames(const InputEvent_EnumGames &event)
{
    Fesl::GameBrowser *gameBrowser = GetGameBrowser();
    if (gameBrowser != NULL)
    {
        if (gameBrowser->GetLobbyCount() <= 0)
        {
            gameBrowser->UpdateLobbyList(false, false, false, true, 0, NULL, NULL, NULL, NULL, 0, NULL, 0);
            BroadcastEvent(OutputEvent_GameList(), NULL);
        }
        else
        {
            Fesl::GameBrowserLobby *lobby = gameBrowser->GetLobbyByIndex(0);
#line 827
            XCORE_ASSERT(lobby);
            const int maxGames = GetInternalConfig().GetPlayNowSettings().mMaxGamesSkateTV;

            if (event.mAttributeKey[0] != '\0')
            {
                Fesl::AttributeMap *attributes = Fesl::AttributeMap::Create(1, MAX_ATTRIBUTE_NAME_SIZE, MAX_ATTRIBUTE_VALUE_SIZE);
                attributes->SetString(event.mAttributeKey, event.mAttributeValue);
                lobby->UpdateGameList(false, !event.mAllowFull, false, true, 0, attributes, NULL, NULL, NULL, 0, NULL, 0, maxGames, 0);
                Fesl::AttributeMap::Destroy(attributes);
            }
            else
            {
                lobby->UpdateGameList(false, !event.mAllowFull, false, true, 0, NULL, NULL, NULL, NULL, 0, NULL, 0, maxGames, 0);
            }
        }
    }
}

/**
  \brief Joins a game of a lobby as participant or observer.
*/
// 0x82CBEF78
void NetworkImpl::DoJoinGame(const InputEvent_JoinGame &event)
{
    Fesl::GameManager *gameManager = Fesl::HubSingle::Instance()->GetGameManager();
    Fesl::GamePlayerType playerType;

    if (event.mIsParticipant)
    {
#line 873
        XCORE_PRINT("Plasma", "INFO: net.cpp join game as participant \n");
        playerType = Fesl::GAME_PLAYER_TYPE_PARTICIPANT;
    }
    else
    {
#line 878
        XCORE_PRINT("Plasma", "INFO: net.cpp join game as observer \n");
        playerType = Fesl::GAME_PLAYER_TYPE_OBSERVER;
    }

    gameManager->JoinGame(event.mLobby, event.mGame, NULL, playerType);
}

/**
  \brief Joins the game a user is in, as participant or observer.
*/
// 0x82CBF088
void NetworkImpl::DoJoinGame_UserId(const InputEvent_JoinGame_UserId &event)
{
    Fesl::GameManager *gameManager = GetGameManager();
    if (gameManager != NULL)
    {
        Fesl::GamePlayerType playerType;

        if (event.mIsParticipant)
        {
#line 891
            XCORE_PRINT("Plasma", "INFO: net.cpp join game as participant \n");
            playerType = Fesl::GAME_PLAYER_TYPE_PARTICIPANT;
        }
        else
        {
#line 896
            XCORE_PRINT("Plasma", "INFO: net.cpp join game as observer \n");
            playerType = Fesl::GAME_PLAYER_TYPE_OBSERVER;
        }

        gameManager->JoinGame(event.mUserId, NULL, playerType);
    }
}

/**
  \brief Joins the game of an accepted invite (by the inviter's XUID) as participant.
*/
// 0x82CBF1C0
void NetworkImpl::DoJoinGame_GameInvite(const InputEvent_JoinGame_GameInvite &event)
{
    Fesl::GameManager *gameManager = GetGameManager();
    if (gameManager != NULL)
    {
        gameManager->JoinGame(event.mGameInvite.mXUID, NULL, Fesl::GAME_PLAYER_TYPE_PARTICIPANT);
    }
}

/**
  \brief Looks up the game a user is in.
*/
// 0x82CBF260
void NetworkImpl::DoLookupGame(const InputEvent_LookupGame &event)
{
    Fesl::GameBrowser *gameBrowser = GetGameBrowser();
    if (gameBrowser != NULL)
    {
        gameBrowser->LookupGame(event.mUserId);
    }
}

/**
  \brief Not implemented: only prints the request.
*/
// 0x82CBF2F8
void NetworkImpl::DoSetVoiceEnable(const InputEvent_SetVoiceEnable &event)
{
#line 929
    XCORE_SPAM("TODO: SetVoiceEnable .... userId:%d, enable/disable:%d\n", event.mUserId, event.mIsEnable);
}

/**
  \brief Leaves the current game: the host destroys its hosted game, a client leaves.
*/
// 0x82CBF368
void NetworkImpl::DoLeaveGame(const InputEvent_LeaveGame &event)
{
    Fesl::GameManager *gameManager = GetGameManager();
    if (gameManager != NULL)
    {
        if (gameManager->GetHostedGame() != NULL)
        {
            gameManager->GetHostedGame()->DestroyGame();
        }
        else if (gameManager->GetGame() != NULL)
        {
            gameManager->GetGame()->LeaveGame();
        }
    }
}

/**
  \brief Starts the game: the host of a hosted game starts it, the game host of a peer game asks the
         host (message) to start it.
*/
// 0x82D02A98
void NetworkImpl::DoStartGame(const InputEvent_StartGame &event)
{
    Fesl::GameManager *gameManager = GetGameManager();
    if (gameManager != NULL && gameManager->GetHostedGame() != NULL)
    {
        gameManager->GetHostedGame()->StartGame();
    }
    else if (IsLocalPlayerHost())
    {
        AutoPtr<Message_GameRequest> ptr;
        ptr->mRequest = Request_StartGame;
        mMessageQueue.QueueMessage(ptr, kGameHostDestID);
    }
}

/**
  \brief Reports the user's friends (with their presence), or an error without a communicator.
*/
// 0x82CF48B8
void NetworkImpl::DoGetFriendList(const InputEvent_GetFriendList &event)
{
    Fesl::Communicator *communicator = GetCommunicator();
    if (communicator != NULL)
    {
        Fesl::CommFriendList *commFriends = communicator->GetFriendList();
        int friendCount = 0;
        if (commFriends != NULL)
        {
            friendCount = commFriends->GetCount();
        }
        if (friendCount < 0)
        {
            friendCount = 0;
        }

        OutputEvent_FriendList friendList;
        friendList.mFriendList.resize(friendCount);

        for (int i = 0; i < friendCount; ++i)
        {
            Fesl::CommFriend *commFriend = commFriends->GetByIndex(i);
            if (commFriend != NULL)
            {
                NetUserData &data = friendList.mFriendList[i];
                data.index = i;
                PopulateNetFriendData(data, commFriend->GetUser());
                mPresenceManager.GetPresence(commFriend->GetUser(), data);
            }
        }

        BroadcastEvent(friendList, NULL);
    }
    else
    {
        BroadcastEvent(OutputEvent_Error(OE_ERROR_COMMUNICATOR_NOT_EXIST, 0), NULL);
    }
}

/**
  \brief Reports the other players of the current game (participants and observers, with their
         presence), or an error without a game.
*/
// 0x82CF4AE8
void NetworkImpl::DoGetSkatingWith(const InputEvent_GetSkatingWith &event)
{
    Fesl::GameManager *gameManager = GetGameManager();
    if (gameManager != NULL && gameManager->GetGame() != NULL && GetUserManager() != NULL)
    {
        OutputEvent_PlayersSkatingWith playerList;
        const int playerCount = gameManager->GetGame()->GetPlayerCount();

        int otherCount = 0;
        for (int i = 0; i < playerCount; ++i)
        {
            Fesl::GameManagerPlayer *player = gameManager->GetGame()->GetPlayerByIndex(i);
            if (!IsSamePlayer(GetUserManager()->GetLocalUser(), player->GetUser()))
            {
                ++otherCount;
            }
        }

        playerList.mPlayerList.resize(otherCount);

        unsigned int index = 0;
        for (int i = 0; i < playerCount; ++i)
        {
            Fesl::GameManagerPlayer *player = gameManager->GetGame()->GetPlayerByIndex(i);
            if (!IsSamePlayer(GetUserManager()->GetLocalUser(), player->GetUser()))
            {
                NetUserData &data = playerList.mPlayerList[index];
                data.index = index;
                PopulateNetFriendData(data, player->GetUser());
                data.userInGameStatus = (player->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_OBSERVER) ? UIGS_Observer : UIGS_Participant;
                mPresenceManager.GetPresence(player->GetUser(), data);
                ++index;
            }
        }

        BroadcastEvent(playerList, NULL);
    }
    else
    {
        BroadcastEvent(OutputEvent_Error(OE_ERROR_NO_GAME_OR_GAME_MANAGER, 0), NULL);
    }
}

// 0x82CCDA18
void NetworkImpl::DoShowPlayerReview(const InputEvent_ShowPlayerReview &event)
{
    XShowPlayerReviewUI(XenonSystemHudMonitor::GetUserIndex(), event.mPlatFormData.xuid);
}

// 0x82CCDA38
void NetworkImpl::DoShowFriendsRequest(const InputEvent_ShowFriendsRequest &event)
{
    ShowFriendsRequest(event.mPlatFormData.xuid);
}

// 0x82CCDA48
void NetworkImpl::DoShowGamerCard(const InputEvent_ShowGamerCard &event)
{
    ShowGamerCard(event.mPlatFormData.xuid);
}

/**
  \brief Opens the system's message composer for the event's players.
*/
// 0x82CCDA58
void NetworkImpl::DoShowMessageCompose(const InputEvent_ShowMessageCompose &event)
{
    unsigned __int64 xuids[MAX_NUMBER_OF_INVITABLE_PLAYERS];
    for (int i = 0; i < event.mNumberOfPlayers; ++i)
    {
        xuids[i] = event.mPlatFormData[i].xuid;
    }

    XShowMessageComposeUI(XenonSystemHudMonitor::GetUserIndex(), xuids, event.mNumberOfPlayers, NULL);
}

/**
  \brief Opens the system's game invite interface for the event's players.
*/
// 0x82CCDAE0
void NetworkImpl::DoShowGameInvite(const InputEvent_ShowGameInvite &event)
{
    unsigned __int64 xuids[MAX_NUMBER_OF_INVITABLE_PLAYERS];
    for (int i = 0; i < event.mNumberOfPlayers; ++i)
    {
        xuids[i] = event.mPlatFormData[i].xuid;
    }

    XShowGameInviteUI(XenonSystemHudMonitor::GetUserIndex(), xuids, event.mNumberOfPlayers, NULL);
}

// 0x82CFB208
void NetworkImpl::DoPlayNow(const InputEvent_PlayNow &event)
{
    mPlayNowManager.StartPlayNow(event.mProcotol, event.mPlayNowType, event.mPlayNowFilters, event.mPlayNowIntegerPrefs, event.mPlayNowStringPrefs, event.mMaxPlayers);
}

// 0x82CE56C0
void NetworkImpl::DoCancelPlayNow(const InputEvent_CancelPlayNow &event)
{
    mPlayNowManager.CancelPlayNow();
}

/**
  \brief Subscribes to the recent players list, or reports that it could not be loaded.
*/
// 0x82CBF470
void NetworkImpl::DoGetRecentSkatersList(const InputEvent_GetRecentSkatersList &event)
{
#line 1125
    XCORE_PRINT("Plasma", "INFO: GetRecentPlayerList\n");
    if (GetAssociationManager() != NULL)
    {
        GetAssociationManager()->SubscribeList(event.mAssociationListType);
    }
    else
    {
        BroadcastEvent(OutputEvent_RecentSkatersListUpdated(OutputEvent_RecentSkatersListUpdated::AET_Loaded, -1), NULL);
    }
}

/**
  \brief Adds users to the recent players list, or reports that they could not be added.
*/
// 0x82CBF598
void NetworkImpl::DoAddRecentPlayersToList(const InputEvent_AddRecentPlayersToList &event)
{
    if (event.mNumberOfPlayers > 0 && GetAssociationManager() != NULL && GetAssociationManager()->GetAssociationListByIndex(0) != NULL)
    {
        Fesl::AssociationList *recentPlayers = GetAssociationManager()->GetAssociationListByIndex(0);
        Fesl::Owner owners[MAX_NUM_RECENT_SKATERS];
        for (int i = 0; i < event.mNumberOfPlayers; ++i)
        {
            owners[i].SetType(Fesl::kOwnerTypeUser);
            owners[i].SetId(event.mUserIds[i]);
        }
        recentPlayers->Add(owners, event.mNumberOfPlayers);
    }
    else
    {
        BroadcastEvent(OutputEvent_RecentSkatersListUpdated(OutputEvent_RecentSkatersListUpdated::AET_Added, -1), NULL);
    }
}

/**
  \brief Removes users from the recent players list, or reports that they could not be removed.
*/
// 0x82CBF710
void NetworkImpl::DoRemoveRecentPlayersFromList(const InputEvent_RemoveRecentPlayersFromList &event)
{
    if (event.mNumberOfPlayers > 0 && GetAssociationManager() != NULL && GetAssociationManager()->GetAssociationListByIndex(0) != NULL)
    {
        Fesl::AssociationList *recentPlayers = GetAssociationManager()->GetAssociationListByIndex(0);
        Fesl::Owner owners[MAX_NUM_RECENT_SKATERS];
        for (int i = 0; i < event.mNumberOfPlayers; ++i)
        {
            owners[i].SetType(Fesl::kOwnerTypeUser);
            owners[i].SetId(event.mUserIds[i]);
        }
        recentPlayers->Delete(owners, event.mNumberOfPlayers);
    }
    else
    {
        BroadcastEvent(OutputEvent_RecentSkatersListUpdated(OutputEvent_RecentSkatersListUpdated::AET_Deleted, -1), NULL);
    }
}

/**
  \brief Empties the recent players list, or reports that it could not be emptied.
*/
// 0x82CBF888
void NetworkImpl::DoDeleteAllRecentPlayers(const InputEvent_DeleteAllRecentPlayers &event)
{
    if (GetAssociationManager() != NULL && GetAssociationManager()->GetAssociationListByIndex(0) != NULL)
    {
        GetAssociationManager()->GetAssociationListByIndex(0)->DeleteAll();
    }
    else
    {
        BroadcastEvent(OutputEvent_RecentSkatersListUpdated(OutputEvent_RecentSkatersListUpdated::AET_Deleted, -1), NULL);
    }
}

// 0x82CCDB68
void NetworkImpl::DoGrantAchievement(const InputEvent_GrantAchievement &event)
{
    GrantAchievement(event.mAchievementType, 0);
}

// 0x82CCDB80
void NetworkImpl::DoRemoveAchievement(const InputEvent_RemoveAchievement &event)
{
    RemoveAchievement(event.mAchievementType);
}

// 0x82D00CF8
void NetworkImpl::DoLookupProgression(const InputEvent_LookupProgression &event)
{
    mAchievementManagerListener.DoLookup(event.mUserIds, event.mCount);
}

/**
  \brief Connected: registers the Plasma listeners, requests the lobby list, loads the remote
         settings and reports OE_Connected.
*/
// 0x82D00038
void NetworkImpl::OnConnectionReady(const Fesl::PersistedLoginInfo *persistedLoginInfo)
{
    mIsConnectionReady = true;
    Fesl::HubSingle::Instance()->GetGameBrowser()->AddListener(&mPlayNowManager);
    Fesl::HubSingle::Instance()->GetGameManager()->AddListener(&mGameManagerListener);
    Fesl::HubSingle::Instance()->GetCommunicator()->AddListener(&mPresenceManager);
    Fesl::HubSingle::Instance()->GetAssociationManager()->AddListener(&mAssociationManagerListener);

    Fesl::GameBrowser *gameBrowser = GetGameBrowser();
    if (gameBrowser != NULL)
    {
        gameBrowser->UpdateLobbyList(false, false, false, true, 0, NULL, NULL, NULL, NULL, 0, NULL, 0);
    }

    mConfig.Init();
    mConfig.LoadRemoteSettings();
    DefConnectionListener::OnConnectionReady(persistedLoginInfo);
}

/**
  \brief An accepted Xbox 360 game invite: keeps it as the pending invite (HasPendingGameInvite).
  \param userIndex  The local user who accepted it.
  \param toJoin     The XUID of the user whose game to join.
*/
// 0x82CFF2F0
void NetworkImpl::OnXb360ConnectionGameInviteAccepted(int userIndex, const unsigned __int64 *toJoin)
{
#line 1370
    XCORE_PRINT("Plasma", "Net: OnXb360ConnectionGameInviteAccepted\n");
    mGameInvite.mUserIndex = userIndex;
    mGameInvite.mUserId = -1;
    mGameInvite.mXUID = *toJoin;
    XUserGetName(userIndex, mGameInvite.mToUserName, sizeof(mGameInvite.mToUserName));
#line 1375
    XCORE_PRINT("Plasma", "Net: game invite was sent from xuid:%d, to user idx:%d, name:%s\n", mGameInvite.mXUID, mGameInvite.mUserIndex, mGameInvite.mToUserName);
}

/**
  \brief Disconnected: drops the transactions and progression lookups, then reports it.
*/
// 0x82CFF698
void NetworkImpl::OnConnectionDisconnect()
{
    mTransactionManager.OnDisconnect();
    mAchievementManagerListener.ClearLookups();
    DefConnectionListener::OnConnectionDisconnect();
}

/**
  \brief Connection lost: drops the transactions and progression lookups, then reports it.
*/
// 0x82CFF720
void NetworkImpl::OnConnectionLost(int err)
{
    mTransactionManager.OnDisconnect();
    mAchievementManagerListener.ClearLookups();
    DefConnectionListener::OnConnectionLost(err);
}

// 0x82D00218
Network::Network()
{
    mImpl = new (kMemCategory_Online, "NetworkImpl", EA::Allocator::MEM_PERM) NetworkImpl(this);
}

// 0x82CBF9D8
Network::~Network()
{
    delete mImpl;
    mImpl = NULL;
}

// 0x82D03410
void Network::Idle()
{
    mImpl->Idle();
}

// 0x82CBFA40
void Network::EnablePresentation(bool enable)
{
    mImpl->EnablePresentation(enable);
}

// 0x82D002A0
void Network::UpdatePresentation(float dT)
{
    mImpl->UpdatePresentation(dT);
}

// 0x82D03420
int Network::Flush()
{
    return mImpl->Flush();
}

// 0x82D03430
void Network::PostEvent(const InputEvent &event)
{
    mImpl->HandleEvent(event);
}

// 0x82D03440
void Network::SendMessage(const Ptr<Message> &message, __int64 destId, bool flush)
{
    mImpl->SendMessage(message, destId, flush);
}

// 0x82CF5020
void Network::RegisterListener(IEventListener *listener)
{
    mImpl->RegisterListener(listener);
}

// 0x82CE9AC0
void Network::UnregisterListener(IEventListener *listener)
{
    mImpl->UnregisterListener(listener);
}

// 0x82CFC370
int Network::StartTransaction(const Ptr<ITransaction> &transaction, IEventListener *listener)
{
    return mImpl->StartTransaction(transaction, listener);
}

// 0x82CFB230
void Network::CancelTransaction(int trasactionId)
{
    mImpl->CancelTransaction(trasactionId);
}

// 0x82CFB2B8
Ptr<IPresenceHandle> Network::PushPresence(const char *debugName)
{
    return mImpl->PushPresence(debugName);
}

// 0x82CD6F20
void Network::PanicExit()
{
    mImpl->PanicExit();
}

/**
  \brief Whether DirtySock's network connection is open.
*/
// 0x82CBFA50
bool Network::IsInited()
{
    return NetConnStatus('open', 0, NULL, 0) != 0;
}

} // namespace Net
} // namespace Sk8
