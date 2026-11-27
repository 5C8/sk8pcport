// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceHook: the game's interface to the Juice console. Connects to the Juice server, runs the
/// managers' message loop and update (also from its own update thread), and passes the game's
/// coverage, logging, replay, thread, remote file, FE and memory calls on to the managers.

#include "coverage/juicecoverage.h"
#include "error/juiceerrormanager.h"
#include "fe/juicefemanager.h"
#include "jobmanager/jobmanager.h"
#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juiceextension.h"
#include "juicecore/juicenetwork.h"
#include "juicepad/juicepadconfigmanager.h"
#include "logging/juicelogging.h"
#include "memmetrics/juicememmetrics.h"
#include "monitoring/juicemonitoring.h"
#include "online/juiceonlineplaymgr.h"
#include "replay/juicereplaymanager.h"
#include "screenshot/juicescreenshotmgr.h"
#include "scripting/juicerpcmanager.h"
#include "system/juicesystemmanager.h"
#include "threading/juicethreadmanager.h"
#include "fileio/juiceremotefilemanager.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <stdio.h>
#include <xtl.h>

/// The unhandled-exception filter and the crash report (juiceexceptionxenon.cpp).
long __stdcall JuiceTrapHandlerXenon(_EXCEPTION_POINTERS *ExceptionInfo);
void ExceptionHook(void *exceptionInfo);

/// The JuiceHook's asserts test as if (expr) {} else Break().
#define JUICEHOOK_ASSERT(expr) if (expr) {} else Juice::DebugSystem::Break()

namespace Juice {

JuiceHook *(*JuiceHook::Instance)() = JuiceHook::InternalInstanceFunc;
int JuiceHook::mJuiceChannels[16][32] = { { 1 } };

} // namespace Juice

/// The hook PreInitialize was given (another module's).
static Juice::JuiceHook *sExternalJuiceHook;

namespace Juice {

/// Set by DisableJuice: the update thread ends.
volatile bool gKillUpdateThread;

ReplayManager *JuiceMgrAccess::pJuiceReplayMgr;
PadConfigManager *JuiceMgrAccess::pJuicePadConfigMgr;
RemoteFileManager *JuiceMgrAccess::pJuiceRemoteFileMgr;
ThreadManager *JuiceMgrAccess::pJuiceThreadMgr;
MonitorManager *JuiceMgrAccess::pJuiceMonitorMgr;
LoggingManager *JuiceMgrAccess::pJuiceLoggingMgr;
JuiceScreenshotMgr *JuiceMgrAccess::pJuiceScreenshotMgr;
SystemManager *JuiceMgrAccess::pJuiceSystemMgr;
CoverageManager *JuiceMgrAccess::pJuiceCoverageMgr;
RemoteProcedureManager *JuiceMgrAccess::pJuiceRPCMgr;
JuiceOnlinePlayMgr *JuiceMgrAccess::pJuiceOnlineMgr;
ErrorManager *JuiceMgrAccess::pJuiceErrorMgr;
FEManager *JuiceMgrAccess::pJuiceFeMgr;
MemMetricsMgr *JuiceMgrAccess::pMemMetricsMgr;
JobManager *JuiceMgrAccess::pJuiceJobMonitorMgr;

/// The managers' places in mProcessors: manager n handles the message IDs n * 100 to n * 100 + 99.
enum
{
    kSystemProcessor,
    kMonitorProcessor,
    kLoggingProcessor,
    kCoverageProcessor,
    kReplayProcessor,
    kRPCProcessor,
    kOnlineProcessor,
    kErrorProcessor,
    kPadConfigProcessor,
    kThreadProcessor,
    kRemoteFileProcessor,
    kScreenshotProcessor,
    kFeProcessor,
    kMemMetricsProcessor,
    kJobMonitorProcessor
};

/// Message IDs per manager (a message goes to mProcessors[ID / kMessageIdsPerProcessor]).
enum { kMessageIdsPerProcessor = 100 };

/// mJuiceChannels: channel groups and channels per group.
enum { kChannelGroups = 16, kChannelsPerGroup = 32 };

/// What JuiceSessionID returns when there is no session.
enum { kNoSessionID = 0 };

/// The session ID Connect registers with: a negative ID registers as a new connection (the server
/// assigns the session; JuiceResume registers again with the ID it got).
enum { kNewSessionID = -2 };

/**
  \brief Uses another module's hook, extension and network objects from now on (Instance()
         returns hook).
  \param hook       The JuiceHook to use.
  \param extension  The IExtension to use.
  \param network    The INetwork to use.
*/
// 0x8370D388
void JuiceHook::PreInitialize(void *hook, void *extension, void *network)
{
    sExternalJuiceHook = static_cast<JuiceHook *>(hook);
    IExtension::sCurrentExtension = static_cast<IExtension *>(extension);
    INetwork::sCurrentNetExtention = static_cast<INetwork *>(network);
    Instance = ExternalInstanceFunc;
}

/**
  \brief Starts disabled and unconnected, with the shared mutex and every channel at level 1.
*/
// 0x8370D3E0
JuiceHook::JuiceHook()
    : mEnabled(0),
      mFrame(0),
      mInitialConnectionSucceeded(0),
      mPaused(0),
      mTrapInit(0),
      mHookConnected(0)
{
    static JuiceMutex mutex;

    mpMutex = &mutex;
    mpMutex->Create();
    InitializeChannels();
}

/**
  \brief Returns this module's hook. The first call creates the error, logging, system, remote
         file and screenshot managers, then lets the extension create the others (the standard
         set without an extension).
*/
// 0x8370D4C0
JuiceHook *JuiceHook::InternalInstanceFunc()
{
    static JuiceHook game;
    static bool mHaveMgrsInitialized = false;

    if (!mHaveMgrsInitialized)
    {
        mHaveMgrsInitialized = true;
        ErrorManager::Activate();
        LoggingManager::Activate();
        SystemManager::Instance();
        RemoteFileManager::Activate();
        JuiceScreenshotMgr::Instance();

        if (IExtension::ActiveExtension() == NULL)
        {
            CoverageManager::Activate();
            MonitorManager::Activate();
            JuiceOnlinePlayMgr::Activate();
            ReplayManager::Instance();
            RemoteProcedureManager::Instance();
            PadConfigManager::Activate();
            FEManager::Instance();
        }
        else
        {
            IExtension::ActiveExtension()->JuiceMgrInitialization();
        }
    }

    return &game;
}

/**
  \brief Returns the hook PreInitialize was given.
*/
// 0x8370D648
JuiceHook *JuiceHook::ExternalInstanceFunc()
{
    return sExternalJuiceHook;
}

/**
  \brief Disconnects, stops the update thread, disables every manager and forgets them all.
*/
// 0x8370D658
void JuiceHook::DisableJuice()
{
    DisconnectJuice();
    gKillUpdateThread = true;

    for (int i = 0; i < kTotalProcessors; ++i)
    {
        Processor *processor = static_cast<Processor *>(mProcessors[i]);
        if (processor != NULL)
        {
            processor->Disable();
            processor = NULL;   // only the local copy: mProcessors keeps the manager
        }
    }

    JuiceMgrAccess::pJuiceReplayMgr = NULL;
    JuiceMgrAccess::pJuicePadConfigMgr = NULL;
    JuiceMgrAccess::pJuiceRemoteFileMgr = NULL;
    JuiceMgrAccess::pJuiceThreadMgr = NULL;
    JuiceMgrAccess::pJuiceMonitorMgr = NULL;
    JuiceMgrAccess::pJuiceLoggingMgr = NULL;
    JuiceMgrAccess::pJuiceScreenshotMgr = NULL;
    JuiceMgrAccess::pJuiceSystemMgr = NULL;
    JuiceMgrAccess::pJuiceCoverageMgr = NULL;
    JuiceMgrAccess::pJuiceRPCMgr = NULL;
    JuiceMgrAccess::pJuiceOnlineMgr = NULL;
    JuiceMgrAccess::pJuiceErrorMgr = NULL;
    JuiceMgrAccess::pJuiceFeMgr = NULL;
    JuiceMgrAccess::pMemMetricsMgr = NULL;
    JuiceMgrAccess::pJuiceJobMonitorMgr = NULL;
    mEnabled = 0;
}

/**
  \brief Returns the level of a channel.
  \param group    The channel group (0 to 15).
  \param channel  The channel in the group (0 to 31).
  \return         The level; -1 when group or channel is out of range.
*/
// 0x8370D7F8
int JuiceHook::CheckChannel(const int group, const int channel)
{
    if (group >= 0 && group < kChannelGroups && channel >= 0 && channel < kChannelsPerGroup)
        return mJuiceChannels[group][channel];

    return -1;
}

/**
  \brief Sets every channel to level 1.
*/
// 0x8370D860
void JuiceHook::InitializeChannels()
{
    for (int i = 0; i < kChannelGroups; ++i)
    {
        for (int j = 0; j < kChannelsPerGroup; ++j)
            mJuiceChannels[i][j] = 1;
    }
}

/**
  \brief Sets the level of a channel.
  \param group    The channel group (0 to 15).
  \param channel  The channel in the group (0 to 31).
  \param level    The new level.
  \return         1; 0 (nothing set) when group or channel is out of range.
*/
// 0x8370D8E0
int JuiceHook::SetChannel(const int group, const int channel, const int level)
{
    if (group >= 0 && group < kChannelGroups && channel >= 0 && channel < kChannelsPerGroup)
    {
        mJuiceChannels[group][channel] = level;
        return 1;
    }

    return 0;
}

/**
  \brief Disconnects the communicator; the hook is no longer connected.
*/
// 0x8370D958
void JuiceHook::DisconnectJuice()
{
    if (mJuiceCom != NULL)
        mJuiceCom->Disconnect();

    mHookConnected = 0;
}

/**
  \brief Returns nonzero while the hook is connected to the server.
*/
// 0x8370D9A0
const int JuiceHook::IsConnected()
{
    return mHookConnected;
}

/**
  \brief Sets whether the hook counts as connected.
  \param connected  Nonzero for connected.
*/
// 0x8370D9B0
void JuiceHook::SetConnected(int connected)
{
    mHookConnected = connected;
}

/**
  \brief Connects to the Juice server and initializes the managers.

  Needs an extension and a network object, and does nothing while the communicator is connected
  already (unless the server redirects the console to another server). Unless redirected, tries
  the extension's server, then its backup server, each GetInitialConnectionAttempts() times. Once
  connected it registers with the server (which assigns the session), initializes every manager
  (an absent manager's _MGR_DISABLE message tells the server it is missing), and handles messages
  until all managers have finished initializing, the server redirects, or the extension's
  initialization time-out passes (then it disconnects). A redirect connects again to the new
  server.
*/
// 0x8370D9C8
void JuiceHook::Connect()
{
    mEnabled = 1;

    int comActive = 0;
    if (mJuiceCom != NULL)
    {
        comActive = mJuiceCom->IsConnected();
    }

    if (IExtension::ActiveExtension() != NULL
        && INetwork::ActiveNetExtension() != NULL
        && (comActive != 1 || SystemManager::Instance()->IsRedirecting()))
    {
        static cJuiceCom juiceCom;
        mJuiceCom = &juiceCom;

        if (IExtension::ActiveExtension()->IsOkToConnect() != 1)
        {
            mEnabled = 0;
            mInitialConnectionSucceeded = 0;
        }

        bool hasAttemptedToConnect = false;
        if (mEnabled != 0 && !JuiceMgrAccess::pJuiceSystemMgr->IsRedirecting())
        {
            int connectAttempts = IExtension::ActiveExtension()->GetInitialConnectionAttempts();
            hasAttemptedToConnect = true;

            while (!juiceCom.IsConnected() && connectAttempts-- != 0)
            {
                juiceCom.Connect(IExtension::ActiveExtension()->GetServerIP(),
                                 IExtension::ActiveExtension()->GetServerPort());
            }

            connectAttempts = IExtension::ActiveExtension()->GetInitialConnectionAttempts();

            while (!juiceCom.IsConnected() && connectAttempts-- != 0)
            {
                juiceCom.Connect(IExtension::ActiveExtension()->GetBackupServerIP(),
                                 IExtension::ActiveExtension()->GetBackupServerPort());
            }

            SystemManager::Instance()->setRedirecting(false);
        }

        mInitialConnectionSucceeded = juiceCom.IsConnected();

        if (juiceCom.IsConnected())
        {
            SystemManager::Instance()->RegisterWithServer(kNewSessionID, &juiceCom);

            if (!juiceCom.IsConnected())
            {
                DebugSystem::WinPrint("[WARNING!] - Juice disabled\n");
                return;
            }

            mProcessors[kSystemProcessor] = JuiceMgrAccess::pJuiceSystemMgr;
            mProcessors[kMonitorProcessor] = JuiceMgrAccess::pJuiceMonitorMgr;
            mProcessors[kLoggingProcessor] = JuiceMgrAccess::pJuiceLoggingMgr;
            mProcessors[kCoverageProcessor] = JuiceMgrAccess::pJuiceCoverageMgr;
            mProcessors[kReplayProcessor] = JuiceMgrAccess::pJuiceReplayMgr;
            mProcessors[kRPCProcessor] = JuiceMgrAccess::pJuiceRPCMgr;
            mProcessors[kOnlineProcessor] = JuiceMgrAccess::pJuiceOnlineMgr;
            mProcessors[kErrorProcessor] = JuiceMgrAccess::pJuiceErrorMgr;
            mProcessors[kPadConfigProcessor] = JuiceMgrAccess::pJuicePadConfigMgr;
            mProcessors[kThreadProcessor] = JuiceMgrAccess::pJuiceThreadMgr;
            mProcessors[kRemoteFileProcessor] = JuiceMgrAccess::pJuiceRemoteFileMgr;
            mProcessors[kScreenshotProcessor] = JuiceMgrAccess::pJuiceScreenshotMgr;
            mProcessors[kFeProcessor] = JuiceMgrAccess::pJuiceFeMgr;
            mProcessors[kMemMetricsProcessor] = JuiceMgrAccess::pMemMetricsMgr;
            mProcessors[kJobMonitorProcessor] = JuiceMgrAccess::pJuiceJobMonitorMgr;

            for (int i = 0; i < kTotalProcessors; ++i)
            {
                Processor *processor = static_cast<Processor *>(mProcessors[i]);
                if (processor != NULL)
                {
                    processor->Initialize(&juiceCom);
                }
                else
                {
                    // The last ID of the manager's block is its _MGR_DISABLE message.
                    Command cmd = static_cast<Command>(i * kMessageIdsPerProcessor + SYSTEM_MGR_DISABLE);
                    juiceCom.NewMsg(cmd);
                    juiceCom.EndMsg();
                    juiceCom.Send();
                }
            }

            juiceCom.Send();

            // A connection made during the game: a replay cannot start in the middle of it.
            if (mFrame > 0 && mProcessors[kReplayProcessor] != NULL)
            {
                ReplayManager *r = static_cast<ReplayManager *>(mProcessors[kReplayProcessor]);
                r->DisableReplayMgr();
            }

            unsigned int timeToWait = IExtension::ActiveExtension()->GetInitializationTimeOut();
            unsigned int startTime = SystemManager::Instance()->GetCurrentSystemTime();
            unsigned int timeDiff = 0;

            while (mEnabled != 0
                   && !AllInitialized()
                   && !SystemManager::Instance()->IsRedirecting()
                   && timeDiff < timeToWait)
            {
                juiceCom.Read();

                if (juiceCom.HasUnprocessedMsg())
                {
                    DebugSystem::WinPrint("reading in initialization loop...\n");
                    juiceCom.GetMsgLength();
                    Command cmd = juiceCom.GetMsgID();
                    const int index = cmd / kMessageIdsPerProcessor;
                    JUICEHOOK_ASSERT(index >= 0 && index < kTotalProcessors);
                    Processor *processor = static_cast<Processor *>(mProcessors[index]);
                    if (processor != NULL)
                        processor->ProcessMessage(cmd);
                }

                timeDiff += SystemManager::Instance()->GetTimeElapsed(startTime);

                if (!juiceCom.IsConnected() && !SystemManager::Instance()->IsRedirecting())
                {
                    mEnabled = 0;
                    mInitialConnectionSucceeded = 0;
                }
            }

            if (!AllInitialized() && timeDiff >= timeToWait)
            {
                juiceCom.Disconnect();
                mEnabled = 0;
                mInitialConnectionSucceeded = 0;
            }

            if (SystemManager::Instance()->IsRedirecting())
                Connect();

            if (juiceCom.IsConnected())
                mHookConnected = 1;

            if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
                JuiceMgrAccess::pJuiceReplayMgr->Begin();
        }
        else
        {
            if (hasAttemptedToConnect)
                juiceCom.TearDownComLayer();

            mEnabled = 0;
        }

        if (juiceCom.IsConnected())
        {
            IExtension::ActiveExtension()->InstantiateScriptExt();
            juiceCom.NewMsg(RPC_INIT_COMPLETE);
            juiceCom.EndMsg();
            juiceCom.Send();
        }
    }
    else
    {
        if (IExtension::ActiveExtension() == NULL)
            DebugSystem::WinPrint("[WARNING!] - Juice unable to initialize, no valid extension object was found\n");

        if (INetwork::ActiveNetExtension() == NULL)
            DebugSystem::WinPrint("[WARNING!] - Juice unable to initialize, no valid network object was found\n");

        if (comActive == 1)
            DebugSystem::WinPrint("[WARNING!] - Juice unabled to initalize, Juice is already connected to the server\n");
    }
}

/**
  \brief Flushes every manager, then sends what the communicator holds.
*/
// 0x8370E2F0
void JuiceHook::FlushAll()
{
    for (int i = 0; i < kTotalProcessors; ++i)
    {
        Processor *processor = static_cast<Processor *>(mProcessors[i]);
        if (processor != NULL)
            processor->Flush();
    }

    if (mJuiceCom != NULL)
        mJuiceCom->Send();
}

/**
  \brief Resumes after JuicePauseTeardownISP: brings the com layer up again, reconnects and
         registers with the server under the same session.
*/
// 0x8370E390
void JuiceHook::JuiceResumeBringUpISP()
{
    if (mInitialConnectionSucceeded != 0 && mPaused != 0)
    {
        mJuiceCom->InitComLayer();
        mJuiceCom->Reconnect();
        SystemManager::Instance()->RegisterWithServer(SystemManager::Instance()->GetGameSessionID(), mJuiceCom);
        mEnabled = 1;
        mPaused = 0;
    }
}

/**
  \brief Tells the system manager the game's language.
  \param lang  A JuiceLanguage.
*/
// 0x8370E458
void JuiceHook::SetLanguage(int lang)
{
    if (JuiceMgrAccess::pJuiceSystemMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceSystemMgr->SetLanguage(static_cast<JuiceLanguage>(lang));
}

/**
  \brief JuicePause that also tears down the com layer.
*/
// 0x8370E4D0
void JuiceHook::JuicePauseTeardownISP()
{
    if (mEnabled != 0 && mPaused == 0 && mHookConnected != 0 && JuiceMgrAccess::pJuiceSystemMgr != NULL)
    {
        mJuiceCom->NewMsg(JUICE_CONN_PAUSE);
        mJuiceCom->EndMsg();
        mJuiceCom->Send();
        mJuiceCom->Disconnect();
        mJuiceCom->TearDownComLayer();
        mEnabled = 0;
        mPaused = 1;
    }
}

/**
  \brief Reconnects the connection JuicePause paused and registers with the server again under
         the same session.
*/
// 0x8370E590
void JuiceHook::JuiceResume()
{
    if (mInitialConnectionSucceeded != 0 && mPaused != 0 && JuiceMgrAccess::pJuiceSystemMgr != NULL)
    {
        mJuiceCom->Reconnect();
        JuiceMgrAccess::pJuiceSystemMgr->RegisterWithServer(JuiceMgrAccess::pJuiceSystemMgr->GetGameSessionID(), mJuiceCom);
        mEnabled = 1;
        mPaused = 0;
    }
}

/**
  \brief Tells the server the connection pauses (JUICE_CONN_PAUSE) and disconnects.
*/
// 0x8370E670
void JuiceHook::JuicePause()
{
    if (mEnabled != 0 && mPaused == 0 && mHookConnected != 0 && JuiceMgrAccess::pJuiceSystemMgr != NULL)
    {
        mJuiceCom->NewMsg(JUICE_CONN_PAUSE);
        mJuiceCom->EndMsg();
        mJuiceCom->Send();
        mJuiceCom->Disconnect();
        mEnabled = 0;
        mPaused = 1;
    }
}

/**
  \brief JuiceUpdate, then counts the frame.
*/
// 0x8370E720
void JuiceHook::FrameUpdate()
{
    JuiceUpdate();
    ++mFrame;
}

/**
  \brief Hands every received message to its manager, then updates the managers.

  While the server holds the game paused, it keeps reading messages (and checks the threads for
  hangs) without returning. A message may disable Juice (no system manager any more), which ends
  the loop.
*/
// 0x8370E760
void JuiceHook::JuiceUpdate()
{
    if (mHookConnected != 0 && JuiceMgrAccess::pJuiceSystemMgr != NULL)
    {
        mpMutex->Lock();
        INetwork::ActiveNetExtension()->MaintainConn();

        do
        {
            mJuiceCom->Read();

            while (mJuiceCom->HasUnprocessedMsg())
            {
                mJuiceCom->GetMsgLength();
                int cmd = mJuiceCom->GetMsgID();
                JuiceMgrAccess::pJuiceSystemMgr->FilterCommands(cmd);
                const int index = cmd / kMessageIdsPerProcessor;
                JUICEHOOK_ASSERT(index >= 0 && index < kTotalProcessors);
                Processor *const processor = static_cast<Processor *>(mProcessors[index]);
                if (processor != NULL)
                    processor->ProcessMessage(cmd);
                else
                    printf("bad mgr!\n");
            }

            if (JuiceMgrAccess::pJuiceSystemMgr == NULL)
                break;

            JuiceMgrAccess::pJuiceSystemMgr->SendFrameUpdate();

            if (JuiceMgrAccess::pJuiceSystemMgr == NULL)
                break;

            if (JuiceMgrAccess::pJuiceSystemMgr->IsGamePaused() && JuiceMgrAccess::pJuiceThreadMgr != NULL)
                JuiceMgrAccess::pJuiceThreadMgr->CheckThreadsForHangs();
        }
        while (JuiceMgrAccess::pJuiceSystemMgr->IsGamePaused());

        for (int i = 0; i < kTotalProcessors; ++i)
        {
            Processor *processor = static_cast<Processor *>(mProcessors[i]);
            if (processor != NULL)
                processor->Update();
        }

        INetwork::ActiveNetExtension()->MaintainConn();
        mpMutex->Unlock();
        IExtension::ActiveExtension()->PostJuiceUpdate();
    }
}

/**
  \brief Returns the number of frames FrameUpdate has counted.
*/
// 0x8370EA78
int JuiceHook::GetFrameNumber()
{
    return mFrame;
}

/**
  \brief Returns nonzero while JuicePause (or JuicePauseTeardownISP) holds the connection.
*/
// 0x8370EA88
int JuiceHook::IsConnectionPaused()
{
    return mPaused;
}

/**
  \brief Returns the game session ID the server gave (kNoSessionID while not connected).
*/
// 0x8370EA98
int JuiceHook::JuiceSessionID()
{
    int sessionID = kNoSessionID;

    if (JuiceMgrAccess::pJuiceSystemMgr != NULL && mHookConnected != 0)
        sessionID = SystemManager::Instance()->GetGameSessionID();

    return sessionID;
}

/**
  \brief Coverage: an asset was hit once (not sent while a replay plays back).
  \param category  The asset's category.
  \param name      The asset's name.
*/
// 0x8370EB10
void JuiceHook::AssetHit(const char *category, const char *name)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceCoverageMgr->SendAsset(category, name, "", 1);
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->SendAsset(category, name, "", 1);
        }
    }
}

/**
  \brief Coverage: an asset was hit (not sent while a replay plays back).
  \param category  The asset's category.
  \param name      The asset's name.
  \param hits      How often it was hit.
*/
// 0x8370EC20
void JuiceHook::AssetHit(const char *category, const char *name, int hits)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceCoverageMgr->SendAsset(category, name, "", hits);
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->SendAsset(category, name, "", hits);
        }
    }
}

/**
  \brief Coverage: a version of an asset was hit (not sent while a replay plays back).
  \param category  The asset's category.
  \param name      The asset's name.
  \param version   The asset's version.
  \param hits      How often it was hit.
*/
// 0x8370ED38
void JuiceHook::AssetHit(const char *category, const char *name, const char *version, int hits)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceCoverageMgr->SendAsset(category, name, version, hits);
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->SendAsset(category, name, version, hits);
        }
    }
}

/**
  \brief Coverage: a game statistic (not sent while a replay plays back).
  \param level     A GameLevel.
  \param category  The statistic's category.
  \param name      The statistic's name.
  \param val       Its value.
*/
// 0x8370EE48
void JuiceHook::LogStat(const int level, const char *category, const char *name, const int val)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceCoverageMgr->SendGameStat(static_cast<GameLevel>(level), category, name, val);
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->SendGameStat(static_cast<GameLevel>(level), category, name, val);
        }
    }
}

/**
  \brief Coverage: a game statistic with a text value (not sent while a replay plays back).
  \param level     A GameLevel.
  \param category  The statistic's category.
  \param name      The statistic's name.
  \param val       Its value.
*/
// 0x8370EF58
void JuiceHook::LogStat(const int level, const char *category, const char *name, const char *val)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceCoverageMgr->SendGameStat(static_cast<GameLevel>(level), category, name, val);
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->SendGameStat(static_cast<GameLevel>(level), category, name, val);
        }
    }
}

/**
  \brief Coverage: a game statistic with a float value (not sent while a replay plays back).
  \param level     A GameLevel.
  \param category  The statistic's category.
  \param name      The statistic's name.
  \param val       Its value.
*/
// 0x8370F068
void JuiceHook::LogStat(const int level, const char *category, const char *name, const float val)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceCoverageMgr->SendGameStat(static_cast<GameLevel>(level), category, name, val);
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->SendGameStat(static_cast<GameLevel>(level), category, name, val);
        }
    }
}

/**
  \brief Coverage: the cycle of a level moves on (not sent while a replay plays back).
  \param level  A GameLevel.
*/
// 0x8370F178
void JuiceHook::AdvanceCycle(const int level)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceCoverageMgr->AdvanceCycle(static_cast<GameLevel>(level));
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->AdvanceCycle(static_cast<GameLevel>(level));
        }
    }
}

/**
  \brief Coverage: the cycle of a level starts over (not sent while a replay plays back).
  \param level  A GameLevel.
*/
// 0x8370F268
void JuiceHook::ResetCycle(const int level)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceCoverageMgr->ResetCycle(static_cast<GameLevel>(level));
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->ResetCycle(static_cast<GameLevel>(level));
        }
    }
}

/**
  \brief Coverage: a game event with its outcome, stamped with the extension's game time (not
         sent while a replay plays back).
  \param category       The event's category.
  \param event          The event.
  \param outcomeString  Its outcome.
  \param intValue       An integer result.
  \param floatResult    A float result.
  \param stringResult   A text result.
  \param imageName      An image of the event.
  \param coordinates    Where it happened.
*/
// 0x8370F358
void JuiceHook::GameEvent(const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, const char *coordinates)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
            {
                JuiceMgrAccess::pJuiceCoverageMgr->SendEvent(category, event, outcomeString, intValue, floatResult, stringResult,
                                                             imageName, coordinates, IExtension::ActiveExtension()->GetGameTime());
            }
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->SendEvent(category, event, outcomeString, intValue, floatResult, stringResult,
                                                         imageName, coordinates, IExtension::ActiveExtension()->GetGameTime());
        }
    }
}

/**
  \brief Coverage: a tracked game object (not sent while a replay plays back).
  \param trackerObject   The object.
  \param additionalInfo  What else to record.
  \param imageName       An image of it.
  \param coordinates     Where it is.
*/
// 0x8370F4E8
void JuiceHook::GameTracker(const char *trackerObject, const char *additionalInfo, const char *imageName, const char *coordinates)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceCoverageMgr->SendTracker(trackerObject, additionalInfo, imageName, coordinates);
        }
        else
        {
            JuiceMgrAccess::pJuiceCoverageMgr->SendTracker(trackerObject, additionalInfo, imageName, coordinates);
        }
    }
}

/**
  \brief Formats a log line (printf style) and sends it to the server's log.
  \param format  The format string.
*/
// 0x8370F5F8
void JuiceHook::LogPrintf(const char *format, ...)
{
    if (JuiceMgrAccess::pJuiceLoggingMgr != NULL && mHookConnected != 0)
    {
        va_list arglist;
        va_start(arglist, format);
        LogVarArgList(format, arglist);
        va_end(arglist);
    }
}

/**
  \brief Formats a log line (at most 767 characters) and sends it to the server's log.
  \param format   The format string.
  \param arglist  Its arguments.
*/
// 0x8370F680
void JuiceHook::LogVarArgList(const char *format, va_list arglist)
{
    if (JuiceMgrAccess::pJuiceLoggingMgr != NULL && mHookConnected != 0)
    {
        char tempstr[768];
        vsnprintf(tempstr, sizeof(tempstr), format, arglist);
        tempstr[sizeof(tempstr) - 1] = '\0';
        JuiceMgrAccess::pJuiceLoggingMgr->SendLogDebugOutput(tempstr);
    }
}

/**
  \brief Sends a string to the server's log.
  \param string  The text.
*/
// 0x8370F718
void JuiceHook::LogText(const char *string)
{
    if (JuiceMgrAccess::pJuiceLoggingMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceLoggingMgr->SendLogDebugOutput(string);
}

/**
  \brief Runs the pad input through the extension's Juice pad (scripted and monkey input, replay).
  \param input  The game's pad input.
*/
// 0x8370F790
void JuiceHook::UpdatePad(void *input)
{
    if (mHookConnected != 0)
        IExtension::ActiveExtension()->UpdatePad(input);
}

/**
  \brief As UpdatePad(input), for one pad.
  \param input   The game's pad input.
  \param padnum  An eJuicePadNum.
*/
// 0x8370F7E8
void JuiceHook::UpdatePad(void *input, int padnum)
{
    if (mHookConnected != 0)
        IExtension::ActiveExtension()->UpdatePad(input, static_cast<eJuicePadNum>(padnum));
}

/**
  \brief Replay: records data while capturing, replaces it with the recorded value while playing
         back (in as many bits as its value needs).
  \param data        The value.
  \param channel     A ReplayChannel.
  \param fileName    Source file of the value (for desync reports).
  \param lineNumber  Source line of the value.
  \return            data.
*/
// 0x8370F848
int JuiceHook::ReplayData(int &data, const int channel, const char *fileName, int lineNumber)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
    {
        data = JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(data, CalculateUsedBytes(data) * 8, static_cast<ReplayChannel>(channel),
                                                             fileName, lineNumber);
    }

    return data;
}

/// \copydoc ReplayData(int &, const int, const char *, int)
// 0x8370F900
unsigned int JuiceHook::ReplayData(unsigned int &data, const int channel, const char *fileName, int lineNumber)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
    {
        data = JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(data, CalculateUsedBytes(data) * 8, static_cast<ReplayChannel>(channel),
                                                             fileName, lineNumber);
    }

    return data;
}

/// \copydoc ReplayData(int &, const int, const char *, int)
// 0x8370F9B8
short JuiceHook::ReplayData(short &data, const int channel, const char *fileName, int lineNumber)
{
    unsigned int temp = data;

    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
    {
        data = static_cast<short>(JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(temp, CalculateUsedBytes(temp) * 8,
                                                                                static_cast<ReplayChannel>(channel), fileName, lineNumber));
    }

    return data;
}

/// \copydoc ReplayData(int &, const int, const char *, int)
// 0x8370FA80
unsigned short JuiceHook::ReplayData(unsigned short &data, const int channel, const char *fileName, int lineNumber)
{
    unsigned int temp = data;

    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
    {
        data = static_cast<unsigned short>(JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(temp, CalculateUsedBytes(temp) * 8,
                                                                                         static_cast<ReplayChannel>(channel), fileName, lineNumber));
    }

    return data;
}

/// \copydoc ReplayData(int &, const int, const char *, int)
// 0x8370FB40
char JuiceHook::ReplayData(char &data, const int channel, const char *fileName, int lineNumber)
{
    unsigned int temp = data;

    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
    {
        data = static_cast<char>(JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(temp, CalculateUsedBytes(temp) * 8,
                                                                               static_cast<ReplayChannel>(channel), fileName, lineNumber));
    }

    return data;
}

/// \copydoc ReplayData(int &, const int, const char *, int)
// 0x8370FC08
unsigned char JuiceHook::ReplayData(unsigned char &data, const int channel, const char *fileName, int lineNumber)
{
    unsigned int temp = data;

    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
    {
        data = static_cast<unsigned char>(JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(temp, CalculateUsedBytes(temp) * 8,
                                                                                        static_cast<ReplayChannel>(channel), fileName, lineNumber));
    }

    return data;
}

/// \copydoc ReplayData(int &, const int, const char *, int)
// 0x8370FCC8
float JuiceHook::ReplayData(float &data, const int channel, const char *fileName, int lineNumber)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        data = JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(data, static_cast<ReplayChannel>(channel), fileName, lineNumber);

    return data;
}

/**
  \brief Replay: records or plays back a double as its 8 bytes.
  \param data        The value.
  \param channel     A ReplayChannel.
  \param fileName    Source file of the value (for desync reports).
  \param lineNumber  Source line of the value.
  \return            data.
*/
// 0x8370FD68
double JuiceHook::ReplayData(double &data, const int channel, const char *fileName, int lineNumber)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
    {
        char *doubleMemory = reinterpret_cast<char *>(&data);
        Replay_AddOrGetBytes(doubleMemory, sizeof(double), channel, fileName, lineNumber);
    }

    return data;
}

/**
  \brief Returns how many low bytes (1 to 4) hold var.
  \param var  The value.
*/
// 0x8370FDE8
unsigned int JuiceHook::CalculateUsedBytes(unsigned int var)
{
    if ((var & 0xFFFFFF00) == 0)
        return 1;
    else if ((var & 0xFFFF0000) == 0)
        return 2;
    else if ((var & 0xFF000000) == 0)
        return 3;

    return 4;
}

/**
  \brief Replay: suspends the playback.
*/
// 0x8370FE48
void JuiceHook::SuspendReplay()
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0
        && JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
    {
        JuiceMgrAccess::pJuiceReplayMgr->Suspend();
    }
}

/**
  \brief Replay: resumes the playback SuspendReplay stopped.
*/
// 0x8370FEE8
void JuiceHook::ResumeReplay()
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0
        && JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
    {
        JuiceMgrAccess::pJuiceReplayMgr->Resume();
    }
}

/**
  \brief Online play: an online session begins (not sent while a replay plays back).
  \param serverID         The game server's ID.
  \param port             Its port.
  \param serverIP         Its address.
  \param playerName       The player.
  \param userServerData   The game's data about the server.
  \param userSessionData  The game's data about the session.
*/
// 0x8370FF88
void JuiceHook::BeginOnlineSession(char *serverID, int port, char *serverIP, char *playerName, char *userServerData, char *userSessionData)
{
    if (JuiceMgrAccess::pJuiceOnlineMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceOnlineMgr->SessionBegin(serverID, port, serverIP, playerName, userServerData, userSessionData);
        }
        else
        {
            JuiceMgrAccess::pJuiceOnlineMgr->SessionBegin(serverID, port, serverIP, playerName, userServerData, userSessionData);
        }
    }
}

/**
  \brief Online play: the online session ends (not sent while a replay plays back).
*/
// 0x837100B0
void JuiceHook::EndOnlineSession()
{
    if (JuiceMgrAccess::pJuiceOnlineMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceOnlineMgr->SessionEnd();
        }
        else
        {
            JuiceMgrAccess::pJuiceOnlineMgr->SessionEnd();
        }
    }
}

/**
  \brief Online play: a game of the session begins (not sent while a replay plays back).
  \param onlineGameID    The game's ID.
  \param onlineGameType  A JuiceOnlineGameType.
*/
// 0x83710190
void JuiceHook::BeginOnlineGame(int onlineGameID, int onlineGameType)
{
    if (JuiceMgrAccess::pJuiceOnlineMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceOnlineMgr->GameBegin(onlineGameID, static_cast<JuiceOnlineGameType>(onlineGameType));
        }
        else
        {
            JuiceMgrAccess::pJuiceOnlineMgr->GameBegin(onlineGameID, static_cast<JuiceOnlineGameType>(onlineGameType));
        }
    }
}

/**
  \brief Online play: the game ends (not sent while a replay plays back).
*/
// 0x83710288
void JuiceHook::EndOnlineGame()
{
    if (JuiceMgrAccess::pJuiceOnlineMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceOnlineMgr->GameEnd();
        }
        else
        {
            JuiceMgrAccess::pJuiceOnlineMgr->GameEnd();
        }
    }
}

/**
  \brief Online play: the game's status (not sent while a replay plays back).
  \param gameStatus  The status text.
*/
// 0x83710368
void JuiceHook::SetOnlineGameStatus(char *gameStatus)
{
    if (JuiceMgrAccess::pJuiceOnlineMgr != NULL && mHookConnected != 0)
    {
        if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        {
            if (!JuiceMgrAccess::pJuiceReplayMgr->IsPlayingBackEnabled())
                JuiceMgrAccess::pJuiceOnlineMgr->SetGameStatus(gameStatus);
        }
        else
        {
            JuiceMgrAccess::pJuiceOnlineMgr->SetGameStatus(gameStatus);
        }
    }
}

/**
  \brief Replay: stops capturing (while recording is enabled).
*/
// 0x83710458
void JuiceHook::SuspendCapture()
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0
        && JuiceMgrAccess::pJuiceReplayMgr->IsRecordEnabled())
    {
        JuiceMgrAccess::pJuiceReplayMgr->StopCapturing();
    }
}

/**
  \brief Replay: starts capturing again (while recording is enabled).
*/
// 0x837104F8
void JuiceHook::ResumeCapture()
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0
        && JuiceMgrAccess::pJuiceReplayMgr->IsRecordEnabled())
    {
        JuiceMgrAccess::pJuiceReplayMgr->StartCapturing();
    }
}

/**
  \brief Installs the Juice unhandled-exception filter (once, when connected with an error
         manager).
*/
// 0x83710598
void JuiceHook::InitTrapHandler()
{
    if (mTrapInit == 0 && JuiceMgrAccess::pJuiceErrorMgr != NULL && mHookConnected != 0)
    {
        SetUnhandledExceptionFilter(JuiceTrapHandlerXenon);
        mTrapInit = 1;
    }
}

/**
  \brief Error manager: reports an exception.
  \param exceptionInfo  The _EXCEPTION_POINTERS the exception filter got.
*/
// 0x83710608
void JuiceHook::ExceptionLog(void *exceptionInfo)
{
    if (JuiceMgrAccess::pJuiceErrorMgr != NULL && mHookConnected != 0)
        ExceptionHook(exceptionInfo);
}

/**
  \brief Error manager: reports a crash with its call stack.
  \param errorType    The kind of crash.
  \param count        Number of entries in stackValues.
  \param stackValues  The call stack.
*/
// 0x83710658
void JuiceHook::ErrorLog(char *errorType, unsigned int count, unsigned int *stackValues)
{
    if (JuiceMgrAccess::pJuiceErrorMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceErrorMgr->HandleCrash(errorType, count, stackValues);
}

/**
  \brief Error manager: reports a function's address.
  \param funcAddress  The function's address.
  \param funcName     Its name.
*/
// 0x837106C8
void JuiceHook::VerifyFunction(int funcAddress, const char *funcName)
{
    if (JuiceMgrAccess::pJuiceErrorMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceErrorMgr->VerifyFunction(funcAddress, funcName);
}

/**
  \brief Error manager: reports a failed assertion.
  \param lineNumber    Source line of the assert.
  \param functionName  Function of the assert.
  \param fileName      Source file of the assert.
  \param condition     The asserted expression.
  \param message       The assert's message.
*/
// 0x83710730
void JuiceHook::AssertLog(int lineNumber, const char *functionName, const char *fileName, const char *condition, const char *message)
{
    if (JuiceMgrAccess::pJuiceErrorMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceErrorMgr->AssertLog(lineNumber, functionName, fileName, condition, message);
}

/**
  \brief Returns nonzero when every manager has finished initializing.
*/
// 0x837107B0
int JuiceHook::AllInitialized()
{
    for (int i = 0; i < kTotalProcessors; ++i)
    {
        const Processor *const processor = static_cast<const Processor *>(mProcessors[i]);
        if (processor != NULL && !processor->InitializeComplete())
            return 0;
    }

    return 1;
}

/**
  \brief Returns nonzero while the replay manager captures.
*/
// 0x83710840
const int JuiceHook::Replay_IsCapturing()
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        return JuiceMgrAccess::pJuiceReplayMgr->IsCapturing();

    return 0;
}

/**
  \brief Returns nonzero while the replay manager plays back.
*/
// 0x837108B8
const int JuiceHook::Replay_IsReplaying()
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        return JuiceMgrAccess::pJuiceReplayMgr->IsReplaying();

    return 0;
}

/**
  \brief Returns nonzero when the next recorded entry is on a channel.
  \param channel_num  A ReplayChannel.
*/
// 0x83710930
const int JuiceHook::Replay_CheckNextEntry(const int channel_num)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL)
        return JuiceMgrAccess::pJuiceReplayMgr->CheckNextEntry(static_cast<ReplayChannel>(channel_num));

    return 0;
}

/**
  \brief Replay: reads recorded bytes.
  \param data             Where the bytes go.
  \param data_size_bytes  How many.
  \param channel          A ReplayChannel.
*/
// 0x837109A0
void JuiceHook::Replay_GetData(void *data, const int data_size_bytes, const int channel)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceReplayMgr->GetData(data, data_size_bytes, static_cast<ReplayChannel>(channel));
}

/**
  \brief Replay: returns the next recorded value.
  \param data_size    Its size in bits.
  \param channel_num  A ReplayChannel.
  \return             The value; 0 while not connected.
*/
// 0x83710A28
const unsigned int JuiceHook::Replay_GetData(int data_size, const int channel_num)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        return JuiceMgrAccess::pJuiceReplayMgr->GetData(data_size, static_cast<ReplayChannel>(channel_num));
    else
        return 0;
}

/**
  \brief Replay: records a value.
  \param data         The value.
  \param data_size    Its size in bits.
  \param channel_num  A ReplayChannel.
*/
// 0x83710AB0
void JuiceHook::Replay_AddData(int data, int data_size, const int channel_num)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceReplayMgr->AddData(data, data_size, static_cast<ReplayChannel>(channel_num));
}

/**
  \brief Replay: records bytes.
  \param data             The bytes.
  \param data_size_bytes  How many.
  \param channel_num      A ReplayChannel.
*/
// 0x83710B38
void JuiceHook::Replay_AddData(const void *data, int data_size_bytes, const int channel_num)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceReplayMgr->AddData(data, data_size_bytes, static_cast<ReplayChannel>(channel_num));
}

/**
  \brief Replay: records a string while capturing, replaces it with the recorded one while
         playing back.
  \param string       The string.
  \param channel_num  A ReplayChannel.
  \param fileName     Source file of the value (for desync reports).
  \param lineNumber   Source line of the value.
  \return             string.
*/
// 0x83710BC0
char *JuiceHook::Replay_AddOrGetData(char *string, const int channel_num, const char *fileName, int lineNumber)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(string, static_cast<ReplayChannel>(channel_num), fileName, lineNumber);

    return string;
}

/// \copydoc Replay_AddOrGetData(char *, const int, const char *, int)
// 0x83710C50
unsigned short *JuiceHook::Replay_AddOrGetData(unsigned short *string, const int channel_num, const char *fileName, int lineNumber)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(string, static_cast<ReplayChannel>(channel_num), fileName, lineNumber);

    return string;
}

/**
  \brief Replay: records bytes while capturing, replaces them with the recorded ones while playing
         back.
  \param data         The bytes.
  \param length       How many.
  \param channel_num  A ReplayChannel.
  \param fileName     Source file of the value (for desync reports).
  \param lineNumber   Source line of the value.
  \return             data.
*/
// 0x83710CE0
char *JuiceHook::Replay_AddOrGetBytes(char *data, int length, const int channel_num, const char *fileName, int lineNumber)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceReplayMgr->AddOrGetData(data, length, static_cast<ReplayChannel>(channel_num), fileName, lineNumber);

    return data;
}

/**
  \brief Replay: keeps file loading in step with the recording.

  While capturing, records whether the file had loaded. While playing back, takes the recorded
  state (checked against the actual one when verifying, used instead of it when overwriting) and,
  when the file had loaded in the recording, waits until it has loaded now.

  \param hasFileLoaded  Whether the file has loaded.
  \param fileHandle     The file (for the extension's HasFileLoaded).
  \param fileName       Source file of the call (for desync reports).
  \param lineNumber     Source line of the call.
  \return               Whether the file counts as loaded.
*/
// 0x83710D78
const int JuiceHook::LoadSync(int hasFileLoaded, void *fileHandle, const char *fileName, int lineNumber)
{
    if (JuiceMgrAccess::pJuiceReplayMgr != NULL && mHookConnected != 0)
    {
        ReplayManager *rm = JuiceMgrAccess::pJuiceReplayMgr;

        if (rm->IsReplaying() && rm->CheckPlaybackMask(REPLAY_CHANNEL_QUEUEDFILE_STATUS))
        {
            int temp_result = rm->GetData(8, REPLAY_CHANNEL_QUEUEDFILE_STATUS);
            int result = 0;
            if (hasFileLoaded)
                result = 1;

            if (rm->CheckVerifyMask(REPLAY_CHANNEL_QUEUEDFILE_STATUS))
            {
                int verify_res = 1;
                if (result != temp_result)
                    verify_res = 0;
                rm->HandleVerifyResult(fileName, lineNumber, verify_res, REPLAY_CHANNEL_QUEUEDFILE_STATUS, result, temp_result);
            }

            if (rm->CheckOverWriteMask(REPLAY_CHANNEL_QUEUEDFILE_STATUS))
                result = temp_result;

            int status = 0;
            if (result == 1)
                status = 1;

            if (status)
            {
                while (!IExtension::ActiveExtension()->HasFileLoaded(fileHandle))
                    IExtension::ActiveExtension()->FileSyncUpdate();
            }

            return status;
        }
        else if (rm->IsCapturing() && rm->CheckRecordMask(REPLAY_CHANNEL_QUEUEDFILE_STATUS))
        {
            if (hasFileLoaded)
                rm->AddData(1, 8, REPLAY_CHANNEL_QUEUEDFILE_STATUS);
            else
                rm->AddData(0, 8, REPLAY_CHANNEL_QUEUEDFILE_STATUS);
        }
    }

    return hasFileLoaded;
}

/**
  \brief Resets the console when automating with the crash reboot option on.
*/
// 0x83711040
void JuiceHook::RebootWhenAutomating()
{
    if (JuiceMgrAccess::pJuiceSystemMgr != NULL && JuiceMgrAccess::pJuiceSystemMgr->InAutomationMode()
        && JuiceMgrAccess::pJuiceSystemMgr->AutomationCrashReboot())
    {
        JuiceMgrAccess::pJuiceSystemMgr->ResetConsole();
    }
}

/**
  \brief Resets the console when automating with the disconnect reboot option on.
*/
// 0x83711100
void JuiceHook::DisconnectRebootWhenAutomating()
{
    if (JuiceMgrAccess::pJuiceSystemMgr != NULL && JuiceMgrAccess::pJuiceSystemMgr->InAutomationMode()
        && JuiceMgrAccess::pJuiceSystemMgr->AutomationDisconnectReboot())
    {
        JuiceMgrAccess::pJuiceSystemMgr->ResetConsole();
    }
}

/**
  \brief Creates the thread manager and, while thread monitoring is on, starts a new monitor.
*/
// 0x837111C0
void JuiceHook::ThreadMonitor()
{
    ThreadManager::Instance();

    if (JuiceMgrAccess::pJuiceThreadMgr != NULL && JuiceMgrAccess::pJuiceThreadMgr->ThreadMonitorEnabled())
        JuiceMgrAccess::pJuiceThreadMgr->NewThreadMonitor();
}

/**
  \brief Thread manager: updates the threads' information (while thread monitoring is on).
*/
// 0x83711268
void JuiceHook::ThreadInfoUpdate()
{
    if (JuiceMgrAccess::pJuiceThreadMgr != NULL && JuiceMgrAccess::pJuiceThreadMgr->ThreadMonitorEnabled())
        JuiceMgrAccess::pJuiceThreadMgr->ThreadInfoUpdate();
}

/**
  \brief Thread manager: registers the calling thread (while thread monitoring is on).
*/
// 0x837112F8
void JuiceHook::ThreadRegister()
{
    if (JuiceMgrAccess::pJuiceThreadMgr != NULL && JuiceMgrAccess::pJuiceThreadMgr->ThreadMonitorEnabled())
        JuiceMgrAccess::pJuiceThreadMgr->RegisterThread();
}

/**
  \brief Thread manager: releases the calling thread (while thread monitoring is on).
*/
// 0x83711388
void JuiceHook::ThreadRelease()
{
    if (JuiceMgrAccess::pJuiceThreadMgr != NULL && JuiceMgrAccess::pJuiceThreadMgr->ThreadMonitorEnabled())
        JuiceMgrAccess::pJuiceThreadMgr->ReleaseThread();
}

/**
  \brief Thread manager: the calling thread passed a checkpoint.
  \param type  The checkpoint.
*/
// 0x83711418
void JuiceHook::ThreadCheckPoint(char *type)
{
    if (JuiceMgrAccess::pJuiceThreadMgr != NULL && mHookConnected != 0
        && JuiceMgrAccess::pJuiceThreadMgr->ThreadMonitorEnabled())
    {
        JuiceMgrAccess::pJuiceThreadMgr->CheckPoint(type);
    }
}

/**
  \brief Returns the ID of the update thread (CreateUpdateThread).
*/
// 0x837114C0
unsigned int JuiceHook::SpawnUpdateThread()
{
    return CreateUpdateThread();
}

/**
  \brief Thread manager: activity of a game thread, after the delay and the monkey yield the
         server asked for.
  \param gameID  The game's ID of the thread.
*/
// 0x837114E8
void JuiceHook::GameActivityEvent(unsigned int gameID)
{
    if (JuiceMgrAccess::pJuiceThreadMgr != NULL && JuiceMgrAccess::pJuiceThreadMgr->ThreadMonitorEnabled())
    {
        if (JuiceMgrAccess::pJuiceThreadMgr->GetDelayForThread(gameID) > 0)
            IExtension::ActiveExtension()->ThreadYield(JuiceMgrAccess::pJuiceThreadMgr->GetDelayForThread(gameID));

        if (JuiceMgrAccess::pJuiceThreadMgr->GetThreadMonkeyState())
            IExtension::ActiveExtension()->ThreadYield(JuiceMgrAccess::pJuiceThreadMgr->GetMonkeyYieldValue());

        JuiceMgrAccess::pJuiceThreadMgr->GameActivityEvent(gameID);
    }
}

/**
  \brief Thread manager: registers a game thread (while thread monitoring is on).
  \param threadID  The thread.
  \return          The thread manager's result; 0 without thread monitoring.
*/
// 0x83711688
int JuiceHook::ThreadGameRegister(unsigned int threadID)
{
    if (JuiceMgrAccess::pJuiceThreadMgr != NULL && JuiceMgrAccess::pJuiceThreadMgr->ThreadMonitorEnabled())
        return JuiceMgrAccess::pJuiceThreadMgr->ThreadGameRegister(threadID);

    return 0;
}

/**
  \brief Thread manager: names a thread.
  \param dwThreadID    The thread.
  \param szThreadName  Its name.
*/
// 0x83711728
void JuiceHook::SetThreadName(unsigned int dwThreadID, char *szThreadName)
{
    if (JuiceMgrAccess::pJuiceThreadMgr != NULL)
        JuiceMgrAccess::pJuiceThreadMgr->SetThreadName(dwThreadID, szThreadName);
}

/**
  \brief Thread manager: the hang time-out of every thread.
  \param timeOut  The time-out.
*/
// 0x83711798
void JuiceHook::SetHangTimeout(unsigned int timeOut)
{
    if (JuiceMgrAccess::pJuiceThreadMgr != NULL)
        JuiceMgrAccess::pJuiceThreadMgr->SetHangTimeout(timeOut);
}

/**
  \brief Thread manager: the hang time-out of one thread.
  \param threadID  The thread.
  \param timeOut   The time-out.
*/
// 0x83711800
void JuiceHook::SetHangTimeout(unsigned int threadID, unsigned int timeOut)
{
    if (JuiceMgrAccess::pJuiceThreadMgr != NULL)
        JuiceMgrAccess::pJuiceThreadMgr->SetHangTimeout(threadID, timeOut);
}

/**
  \brief RPC manager: registers an asynchronous script event.
  \param eventName    The event.
  \param eventScript  The script it runs.
*/
// 0x83711870
void JuiceHook::RegisterAsyncEvent(char *eventName, char *eventScript)
{
    if (JuiceMgrAccess::pJuiceRPCMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceRPCMgr->RegisterAsyncEvent(eventName, eventScript);
}

/**
  \brief RPC manager: unregisters an asynchronous script event.
  \param eventName  The event.
*/
// 0x837118F0
void JuiceHook::UnregisterAsyncEvent(char *eventName)
{
    if (JuiceMgrAccess::pJuiceRPCMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceRPCMgr->UnregisterAsyncEvent(eventName);
}

/**
  \brief RPC manager: triggers an asynchronous script event.
  \param eventName   The event.
  \param eventParam  Its parameter.
*/
// 0x83711968
void JuiceHook::TriggerAsyncEvent(char *eventName, char *eventParam)
{
    if (JuiceMgrAccess::pJuiceRPCMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceRPCMgr->TriggerAsyncEvent(eventName, eventParam);
}

/**
  \brief RPC manager: the delay between scripted button presses.
  \param delta  The delay.
*/
// 0x837119E8
void JuiceHook::SetScriptButtonDelta(int delta)
{
    if (JuiceMgrAccess::pJuiceRPCMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceRPCMgr->SetScriptButtonDelta(delta);
}

/**
  \brief RPC manager: stops the scripted button delay.
*/
// 0x83711A60
void JuiceHook::StopScriptButtonDelta()
{
    if (JuiceMgrAccess::pJuiceRPCMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceRPCMgr->StopScriptButtonDelta();
}

/**
  \brief Returns nonzero while the server runs the console in scripting mode.
*/
// 0x83711AD0
const int JuiceHook::InScriptingMode()
{
    if (JuiceMgrAccess::pJuiceSystemMgr != NULL && mHookConnected != 0)
        return JuiceMgrAccess::pJuiceSystemMgr->InScriptingMode();

    return 0;
}

/**
  \brief Returns nonzero while the server runs the console in automation mode.
*/
// 0x83711B48
const int JuiceHook::InAutomationMode()
{
    if (JuiceMgrAccess::pJuiceSystemMgr != NULL && mHookConnected != 0)
        return JuiceMgrAccess::pJuiceSystemMgr->InAutomationMode();

    return 0;
}

/**
  \brief Sets whether to reboot after a crash in automation mode.
  \param option  Nonzero to reboot.
*/
// 0x83711BC0
void JuiceHook::AutomationCrashRebootOption(int option)
{
    if (JuiceMgrAccess::pJuiceSystemMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceSystemMgr->SetAutomationCrashOption(option);
}

/**
  \brief Sets whether to reboot after a disconnection in automation mode.
  \param option  Nonzero to reboot.
*/
// 0x83711C38
void JuiceHook::AutomationDisconnectRebootOption(int option)
{
    if (JuiceMgrAccess::pJuiceSystemMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceSystemMgr->SetAutomationDisconnectOption(option);
}

/**
  \brief Returns the system time (0 without a system manager).
*/
// 0x83711CB0
unsigned int JuiceHook::GetCurrentSystemTime()
{
    if (JuiceMgrAccess::pJuiceSystemMgr != NULL)
        return SystemManager::GetCurrentSystemTime();

    return 0;
}

/**
  \brief Returns the time since start_time, which moves on to now (0 without a system manager).
  \param start_time  The start time.
*/
// 0x83711CF0
unsigned int JuiceHook::GetTimeElapsed(unsigned int &start_time)
{
    if (JuiceMgrAccess::pJuiceSystemMgr != NULL)
        return SystemManager::GetTimeElapsed(start_time);

    return 0;
}

/**
  \brief Remote files: opens a file on the server's machine.
  \param name  The file's name.
  \param mode  A JuiceFileMode.
  \param type  A JuiceFileType.
  \return      The file's handle; 0 while not connected.
*/
// 0x83711D38
int JuiceHook::RemoteFileOpen(char *name, int mode, int type)
{
    int ret = 0;

    if (JuiceMgrAccess::pJuiceRemoteFileMgr != NULL && mHookConnected != 0)
        ret = JuiceMgrAccess::pJuiceRemoteFileMgr->OpenFile(name, static_cast<JuiceFileMode>(mode), static_cast<JuiceFileType>(type));

    return ret;
}

/**
  \brief Remote files: writes to a file.
  \param handle  The file.
  \param length  How many bytes.
  \param data    The bytes.
*/
// 0x83711DB8
void JuiceHook::RemoteFileWrite(int handle, int length, char *data)
{
    if (JuiceMgrAccess::pJuiceRemoteFileMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceRemoteFileMgr->Write(handle, length, data);
}

/**
  \brief Remote files: flushes a file.
  \param handle  The file.
*/
// 0x83711E28
void JuiceHook::RemoteFileFlush(int handle)
{
    if (JuiceMgrAccess::pJuiceRemoteFileMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceRemoteFileMgr->FileFlush(handle);
}

/**
  \brief Remote files: flushes every file.
*/
// 0x83711E88
void JuiceHook::RemoteFileFlushAll()
{
    if (JuiceMgrAccess::pJuiceRemoteFileMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceRemoteFileMgr->FileFlushAll();
}

/**
  \brief Remote files: reads from a file.
  \param handle  The file.
  \param length  How many bytes.
  \param data    Where they go.
  \param offset  Where in the file.
  \return        A JuiceFileStatus; UNKNOWN while not connected.
*/
// 0x83711EE0
int JuiceHook::RemoteFileRead(int handle, int length, char *data, int offset)
{
    int ret = UNKNOWN;

    if (JuiceMgrAccess::pJuiceRemoteFileMgr != NULL && mHookConnected != 0)
        ret = JuiceMgrAccess::pJuiceRemoteFileMgr->Read(handle, data, length, offset);

    return ret;
}

/**
  \brief Remote files: closes a file.
  \param handle  The file.
*/
// 0x83711F68
void JuiceHook::RemoteFileClose(int handle)
{
    if (JuiceMgrAccess::pJuiceRemoteFileMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceRemoteFileMgr->Close(handle);
}

/**
  \brief Remote files: the state of a file.
  \param handle  The file.
  \param offset  Passed on to the remote file manager.
  \return        The file's state; UNKNOWN, UNKNOWN_MODE and INVALID while not connected.
*/
// 0x83711FC8
tJuiceRemoteFileInfo JuiceHook::RemoteFileUpdate(int handle, int offset)
{
    tJuiceRemoteFileInfo tempFileInfo;
    tempFileInfo.mRemoteFileMode = UNKNOWN_MODE;
    tempFileInfo.mRemoteFileSize = 0;
    tempFileInfo.mRemoteFileStatus = UNKNOWN;
    tempFileInfo.mRemoteFileType = INVALID;

    if (JuiceMgrAccess::pJuiceRemoteFileMgr != NULL && mHookConnected != 0)
        tempFileInfo = JuiceMgrAccess::pJuiceRemoteFileMgr->RemoteFileUpdateInfo(handle, offset);

    return tempFileInfo;
}

/**
  \brief Screenshot manager: the screenshot is finished.
*/
// 0x837120F8
void JuiceHook::FinishScreenshot()
{
    if (JuiceMgrAccess::pJuiceScreenshotMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceScreenshotMgr->FinishScreenshot();
}

/**
  \brief Screenshot manager: takes a screenshot.
  \param fileName  The file to save it to.
*/
// 0x83712168
void JuiceHook::TakeScreenshot(char *fileName)
{
    if (JuiceMgrAccess::pJuiceScreenshotMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceScreenshotMgr->TakeScreenshot(fileName);
}

/**
  \brief Returns nonzero when the first connection to the server succeeded.
*/
// 0x837121E0
int JuiceHook::InitialConnectionSucceded()
{
    return mInitialConnectionSucceeded;
}

/**
  \brief FE manager: the value of an attribute of the current front-end screen.
  \param attribute  The attribute.
  \param value      Its value.
*/
// 0x837121F0
void JuiceHook::FeSetAttributeValue(char *attribute, char *value)
{
    if (JuiceMgrAccess::pJuiceFeMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceFeMgr->SendAttributeValue(attribute, value);
}

/**
  \brief FE manager: an integer attribute value, sent as decimal text.
  \param attribute  The attribute.
  \param value      Its value.
*/
// 0x83712270
void JuiceHook::FeSetAttributeValue(char *attribute, int value)
{
    if (JuiceMgrAccess::pJuiceFeMgr != NULL && mHookConnected != 0)
    {
        static char val[10];
        char *pVal = val;
        sprintf(pVal, "%d", value);
        FeSetAttributeValue(attribute, pVal);
    }
}

/**
  \brief FE manager: a boolean attribute value, sent as "true" or "false".
  \param attribute  The attribute.
  \param value      Its value.
*/
// 0x837122F0
void JuiceHook::FeSetAttributeValue(char *attribute, bool value)
{
    if (JuiceMgrAccess::pJuiceFeMgr != NULL && mHookConnected != 0)
    {
        if (value)
            FeSetAttributeValue(attribute, "true");
        else
            FeSetAttributeValue(attribute, "false");
    }
}

/**
  \brief FE manager: the current front-end screen.
  \param category  The screen's category.
  \param name      The screen.
*/
// 0x83712378
void JuiceHook::FeSetContext(char *category, char *name)
{
    if (JuiceMgrAccess::pJuiceFeMgr != NULL && mHookConnected != 0)
        JuiceMgrAccess::pJuiceFeMgr->SetContext(category, name);
}

/**
  \brief Creates the memory metrics manager and starts it on a buffer.
  \param buff                  The buffer for the allocation records.
  \param size                  Its size.
  \param maxSendSize           The most bytes sent at once.
  \param callstackDepth        Call stack entries recorded per allocation.
  \param moduleName            The executable's name.
  \param preferredLoadAddress  The executable's preferred load address (for the map file).
*/
// 0x837123F8
void JuiceHook::InitMemoryMonitor(char *buff, unsigned int size, unsigned int maxSendSize, unsigned int callstackDepth, const char *moduleName, unsigned int preferredLoadAddress)
{
    MemMetricsMgr::Activate();

    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->InitMemoryMonitor(buff, size, maxSendSize, callstackDepth, moduleName, preferredLoadAddress);
}

/**
  \brief Memory metrics: moves to another buffer.
  \param buff         The buffer.
  \param size         Its size.
  \param maxSendSize  The most bytes sent at once.
*/
// 0x83712480
void JuiceHook::ChangeMemoryMonitorBuffer(char *buff, unsigned int size, unsigned int maxSendSize)
{
    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->ChangeBuffer(buff, size, maxSendSize);
}

/**
  \brief Memory metrics: defines a memory space.
  \param memSpaceName  Its name.
  \param address       Its start.
  \param size          Its size.
*/
// 0x837124E0
void JuiceHook::DefineRamSpace(const char *memSpaceName, unsigned int address, unsigned int size)
{
    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->DefineRamSpace(memSpaceName, address, size);
}

/**
  \brief Memory metrics: defines a heap in a memory space.
  \param memSpaceName  The memory space.
  \param heapName      The heap's name.
  \param address       The heap's address.
*/
// 0x83712540
void JuiceHook::DefineHeap(const char *memSpaceName, const char *heapName, unsigned int address)
{
    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->DefineHeap(memSpaceName, heapName, address);
}

/**
  \brief Memory metrics: removes a heap.
  \param memSpaceName  The memory space.
  \param address       The heap's address.
*/
// 0x837125A0
void JuiceHook::RemoveHeap(const char *memSpaceName, unsigned int address)
{
    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->RemoveHeap(memSpaceName, address);
}

/**
  \brief Memory metrics: clears a heap.
  \param memSpaceName  The memory space.
  \param address       The heap's address.
*/
// 0x837125F8
void JuiceHook::ClearHeap(const char *memSpaceName, unsigned int address)
{
    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->ClearHeap(memSpaceName, address);
}

/**
  \brief Memory metrics: an allocation.
  \param memSpaceName   The memory space.
  \param userTag        The allocation's tag.
  \param address        Its address.
  \param requestedSize  The size asked for.
  \param allocatedSize  The size allocated.
  \param alingmnet      Its alignment.
*/
// 0x83712650
void JuiceHook::Alloc(const char *memSpaceName, const char *userTag, unsigned int address, unsigned int requestedSize, unsigned int allocatedSize, unsigned int alingmnet)
{
    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->Alloc(memSpaceName, userTag, address, requestedSize, allocatedSize, alingmnet);
}

/**
  \brief Memory metrics: information on an allocation.
  \param memSpaceName  The memory space.
  \param address       The allocation's address.
  \param info          The information.
*/
// 0x837126C8
void JuiceHook::AllocInfo(const char *memSpaceName, unsigned int address, const char *info)
{
    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->AllocInfo(memSpaceName, address, info);
}

/**
  \brief Memory metrics: a free.
  \param memSpaceName  The memory space.
  \param address       The freed address.
*/
// 0x83712728
void JuiceHook::Free(const char *memSpaceName, unsigned int address)
{
    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->Free(memSpaceName, address);
}

/**
  \brief Memory metrics: a label in the allocation records.
  \param label  The label.
*/
// 0x83712780
void JuiceHook::SetLabel(const char *label)
{
    if (JuiceMgrAccess::pMemMetricsMgr != NULL)
        JuiceMgrAccess::pMemMetricsMgr->SetLabel(label);
}

/**
  \brief The update thread: updates the hook (FrameUpdate) and checks the threads for hangs once
         per Juice cycle, until DisableJuice sets gKillUpdateThread.
  \param lpParam  Unused.
  \return         0.
*/
// 0x837127D0
unsigned long __stdcall JuiceUpdateThreadFunc(void *lpParam)
{
    DebugSystem::WinPrint("Starting Juice Update Thread");
    ThreadManager::Instance()->SetThreadName(ThreadManager::Instance()->CurrentThreadID(), "JuiceUpdate");

    while (!gKillUpdateThread)
    {
        JuiceHook::Instance()->FrameUpdate();

        if (JuiceHook::Instance()->IsConnected())
            ThreadManager::Instance()->CheckThreadsForHangs();

        Sleep(ThreadManager::Instance()->GetJuiceCycle());
    }

    OutputDebugString("End Juice Update Thread");
    return 0;
}

/**
  \brief Creates the update thread once, with the extension's priority and hardware thread.
  \return  Its thread ID; 0 when it exists already or could not be created.
*/
// 0x83712908
unsigned int JuiceHook::CreateUpdateThread()
{
    unsigned int resultID = 0;

    if (!mHasCreatedUpdateThread)
    {
        mHasCreatedUpdateThread = true;

        DWORD dwThrdParam = 1;
        DWORD dwThreadId;
        HANDLE hThread = CreateThread(NULL, 0, JuiceUpdateThreadFunc, &dwThrdParam, CREATE_SUSPENDED, &dwThreadId);

        if (hThread == NULL)
        {
            DebugSystem::WinPrint("CreateThread failed.\r\n");
        }
        else
        {
            DebugSystem::WinPrint("CreateThread succeeded.\r\n");
            SetThreadPriority(hThread, IExtension::ActiveExtension()->GetJuiceThreadPriority());
            XSetThreadProcessor(hThread, IExtension::ActiveExtension()->GetJuiceUpdateProcessor());
            ResumeThread(hThread);
            CloseHandle(hThread);
            resultID = dwThreadId;
        }
    }

    return resultID;
}

/**
  \brief Not supported on this platform: prints a message.
*/
// 0x83712A18
void JuiceHook::JobManager()
{
    DebugSystem::WinPrint("JUICE: Platform does not support, JobManager()");
}

/**
  \brief Not supported on this platform: prints a message.
  \return  0.
*/
// 0x83712A48
unsigned int JuiceHook::JobSubmit(unsigned int jobAddr, const char *jobName, unsigned int jobType, unsigned int jobPriority, unsigned int jobDependencies, unsigned int jobDependents)
{
    unsigned int address = 0;
    DebugSystem::WinPrint("JUICE: Platform does not support, JobSubmit(%X, %s)", jobAddr, jobName);
    return address;
}

/**
  \brief Notes that the console is being reset.
*/
// 0x83712AA0
void JuiceHook::ActivateReset()
{
    mConsoleIsResetting = true;
}

/**
  \brief Does nothing on this platform.
*/
// 0x83712AB8
void JuiceHook::ResetConsole()
{
}

/**
  \brief Runs the extension's screenshot worker.
*/
// 0x83712AC0
void JuiceHook::TakeScreenshotWorker()
{
    IExtension::ActiveExtension()->JuiceScreenshotWorker();
}

/**
  \brief Turns DebugSystem printing on or off.
  \param enablePrint  Whether to print.
*/
// 0x83712B00
void JuiceHook::SetEnableDebugPrint(bool enablePrint)
{
    gIsPrintEnabled = enablePrint;
}

} // namespace Juice
