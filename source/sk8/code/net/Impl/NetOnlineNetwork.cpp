// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::OnlineNetwork: the INetwork of online games, exchanging each frame's commands and
/// sync checksums with the other peers.

#include "netonlinenetwork.h"

#include "be/be.h"
#include "be/be_players.h"
#include "net/net.h"
#include "net/NetUtil.h"
#include "rw/core/stdc/string.h"
#include "rw/core/timer/detail/inlines.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "EASTL/algorithm.h"

#include <stdio.h>
#include <utility>
#include <winnt.h>
#include <xtl.h>

// Not const: both are in .data and the binary loads them from memory (tuning values).
/// The capacity of the command and checksum queues.
static unsigned int kMaxSyncCommands = 60;
/// The longest the local peer stays silent before it sends a heartbeat, in seconds (2 frames).
static float kHeartBeatInterval = 0.0333333351f;

namespace Sk8 {
namespace Net {

/// The singleton of the online layer.
typedef SingletonHolder<Network, DynamicMemorySingletonTypeTraits<Network> > TheNetwork;

/// Destination ids of NetworkImpl::SendMessage besides a peer's id.
enum
{
    kSendToAllPeers = -1,   ///< Every other peer of the game (OutboundMessageQueue::QueueMessage).
    kSendToServer = -2      ///< Guess: the game server; FlushQueue sends it although no player has the id.
};

/**
  \brief Makes the online network: the queues and debug strings, the server address string when
         the game has a connection, and the players' command queues (OnReset).
  \param level  How much the sync checker logs.
*/
// 0x82D01D78
OnlineNetwork::OnlineNetwork(Sk8::SyncLog::SyncLevel level)
    : mSyncChecker(level, kMaxSyncCommands)
    , mStats()
    , mSpeedControl(kMaxSyncCommands)
    , mLocalID(GetLocalPeerID())
    , mCatchup(false)
    , mResetInProgress(false)
    , mWaitingForQueueRemoval(false)
    , mHeartBeatTimer(rw::core::timer::Stopwatch::UnitsSeconds)
    , mHostIp(NULL)
    , mDebugQOS(NULL)
    , mDebugCommandLatency(NULL)
{
    mHeartBeatTimer.Restart();
    mDebugQOS.Reset("QOS: ");

    Fesl::GameManagerGame *game = GetGame();
    if (game != NULL)
    {
        const Fesl::GameManagerConnectionInfo *connectionInfo = game->GetConnectionInfo();
        if (connectionInfo != NULL)
        {
            mHostIp.Reset("Server: ");
            char value[128];
            rw::core::stdc::Snprintf(value, sizeof(value), "%s:%d", game->GetGameBrowserGameName(), connectionInfo->GetRemoteAddress()->GetPort());
            mHostIp.SetValue(value);
        }
    }

    TheNetwork::Get().RegisterListener(this);
    OnReset();
}

/**
  \brief Stops listening to the network and drops the command queues.
*/
// 0x82D00338
OnlineNetwork::~OnlineNetwork()
{
    TheNetwork::Get().UnregisterListener(this);
    CleanUp();
}

/**
  \brief Per-frame update: recalculates the statistics, drops the queues of removed players that
         have drained, paces the simulation from the queue sizes and the ping, and sends a heartbeat
         when the local peer has been silent for kHeartBeatInterval. Without a local queue (an
         observer) it decides whether to catch up instead.
*/
// 0x82D03C70
void OnlineNetwork::Update()
{
#line 72
    PROFILE_FUNCTION();
    mStats.Update();

    const unsigned int localCount = mLocalQueue ? mLocalQueue->GetSize() : 0;

    // The shortest remote queue (-1: no remote queue).
    unsigned int remoteCount = static_cast<unsigned int>(-1);
    mWaitingForQueueRemoval = false;
    for (CommandQueueMap::iterator it = mCommandQueueMap.begin(); it != mCommandQueueMap.end(); )
    {
        Ptr<CommandQueue> queue = it->second;
        if (queue.get() != mLocalQueue.get())
        {
            mWaitingForQueueRemoval = mWaitingForQueueRemoval || queue->IsQueuedForRemoval();
            if (queue->CanBeRemoved())
            {
                it = mCommandQueueMap.erase(it);
                continue;
            }

            remoteCount = eastl::min_alt(remoteCount, queue->GetSize());
        }
        ++it;
    }

    const unsigned int ping = mQOSInfo ? mQOSInfo->mAvgPing + mQOSInfo->mJitter + mStats.GetPing() : mStats.GetPing();
    mSpeedControl.Update(ping, localCount, (remoteCount != static_cast<unsigned int>(-1)) ? remoteCount : kMaxSyncCommands, mCommandQueueMap.size(), mLocalQueue);

    if (!mLocalQueue)
    {
        // Catch up while the remote queues run ahead: start when they overflow, stop once they are
        // back within the target.
        if (mCatchup)
            mCatchup = mSpeedControl.GetTargetQueueSize() >= remoteCount;
        else
            mCatchup = kMaxSyncCommands < remoteCount;
    }

    if (mLocalQueue && mHeartBeatTimer.GetElapsedTimeFloat() >= kHeartBeatInterval)
    {
        AutoPtr<Message_GameRequest> heartBeatMsg;
        heartBeatMsg->mRequest = Request_Heartbeat;
        TheNetwork::Get().SendMessage(heartBeatMsg, kSendToServer, false);
        mHeartBeatTimer.Restart();
    }
}

/**
  \brief Sends a frame's commands with the frame's sync checksum and queues them locally, while
         fewer than the target number of frames are in flight; otherwise sends a heartbeat when due.
  \param frame     The frame the commands are for.
  \param commands  The local player's commands.
  \return          Whether the commands were sent (false: the caller retries next frame).
*/
// 0x82D042C0
bool OnlineNetwork::SendCommands(unsigned int frame, const eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands)
{
    // Frames to keep in flight: what the speed control's local queue target leaves free, at least 2.
    unsigned int targetSize = kMaxSyncCommands - eastl::min_alt(kMaxSyncCommands - 1, mSpeedControl.GetTargetLocalQueueSize());
    targetSize = eastl::max_alt(targetSize, 2u);
    const unsigned int freeCount = mSyncChecker.GetFreeChecksumCount();
#line 137
    XCORE_ASSERT(targetSize && targetSize <= kMaxSyncCommands);

    if (freeCount > targetSize || mSyncChecker.NeedLocalChecksum())
    {
        AutoPtr<Message_GameSync> syncMsg;
        syncMsg->mFrame = frame;
        syncMsg->mCheckSum = mSyncChecker.GetFreeChecksum();
        syncMsg->mGameCommands = commands;

        if (mLocalQueue)
        {
            TheNetwork::Get().SendMessage(syncMsg, kSendToAllPeers, true);
            mLocalQueue->AddCommands(frame, commands);
            mHeartBeatTimer.Restart();
        }
        return true;
    }

    if (mLocalQueue && mHeartBeatTimer.GetElapsedTimeFloat() >= kHeartBeatInterval)
    {
        AutoPtr<Message_GameRequest> heartBeatMsg;
        heartBeatMsg->mRequest = Request_Heartbeat;
        TheNetwork::Get().SendMessage(heartBeatMsg, kSendToServer, false);
        mHeartBeatTimer.Restart();
    }
    return false;
}

/**
  \brief Collects every player's commands for a frame, when all of them have arrived and the speed
         control lets the frame run; then checks the frame's checksums.
  \param frame         The frame to simulate.
  \param commands      Receives the frame's commands of every player (appended).
  \param visualUpdate  Whether the caller is the visual update (see SpeedControl::CanSimulate).
  \return              Whether the frame can be simulated.
*/
// 0x82D01410
bool OnlineNetwork::GetCommands(unsigned int frame, eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands, bool visualUpdate)
{
    if (mSyncChecker.GetLocalChecksumCount() == 0 || (!mSpeedControl.CanSimulate(visualUpdate) && !mWaitingForQueueRemoval))
        return false;

    for (CommandQueueMap::iterator it = mCommandQueueMap.begin(); it != mCommandQueueMap.end(); ++it)
    {
        Ptr<CommandQueue> queue = it->second;
        if (!queue->GetCommands(frame, commands))
            return false;
    }

    mSyncChecker.DoSyncChecking(frame);
    mSpeedControl.OnSimulate();
    if (mLocalQueue)
        mDebugCommandLatency.SetValue(static_cast<int>(mLocalQueue->GetCommandLatency() * 1000.0f), "ms");
    return true;
}

/**
  \brief A frame was simulated: drops its commands from every queue and generates its checksum.
  \param frame  The simulated frame.
*/
// 0x82CEC910
void OnlineNetwork::OnSimulate(unsigned int frame)
{
    for (CommandQueueMap::iterator it = mCommandQueueMap.begin(); it != mCommandQueueMap.end(); ++it)
    {
        Ptr<CommandQueue> queue = it->second;
        queue->ClearCommands(frame);
    }

    mSyncChecker.GenerateChecksum(frame);
}

/**
  \brief Whether every player's queue holds commands.
*/
// 0x82CD7D80
bool OnlineNetwork::HasUpdate() const
{
    for (CommandQueueMap::const_iterator it = mCommandQueueMap.begin(); it != mCommandQueueMap.end(); ++it)
    {
        Ptr<CommandQueue> queue = it->second;
        if (queue->GetSize() == 0)
            return false;
    }
    return true;
}

/**
  \brief Whether the peers' checksums have all matched so far.
*/
// 0x82CC1928
bool OnlineNetwork::IsInSync() const
{
    return mSyncChecker.IsInSync();
}

/**
  \brief Network events: when the local player has left the game, drops every other player's
         queue.
  \param event  The event.
*/
// 0x82CE9C18
void OnlineNetwork::OnEvent(const OutputEvent &event)
{
    if (event.mType == OE_GameLeft)
    {
        for (CommandQueueMap::iterator it = mCommandQueueMap.begin(); it != mCommandQueueMap.end(); )
        {
            if (it->first == mLocalID)
                ++it;
            else
                it = mCommandQueueMap.erase(it);
        }
    }
}

/**
  \brief Messages from the other peers: frame commands and checksums (kept for later while a
         reset is in progress), game resets, removed players and the quality of service figures.
  \param message  The message.
  \param srcId    The id of the peer that sent it.
*/
// 0x82D005A8
void OnlineNetwork::OnMessage(const Ptr<Message> &message, __int64 srcId)
{
    switch (message->GetType())
    {
        case MT_GameSync:
        {
            CastPtr<Message_GameSync> syncCmd(message);
            if (mResetInProgress)
            {
#line 286
                XCORE_SPAM("Backing up Sync Msg [%d] from [%s]\n", syncCmd->mFrame, GetPeerName(srcId));
                MissedSync sync = { syncCmd, srcId };
                mMissedSyncs.push_back(sync);
            }
            else
            {
                CommandQueueMap::iterator it = mCommandQueueMap.find(srcId);
                if (it != mCommandQueueMap.end())
                    it->second->AddCommands(syncCmd->mFrame, syncCmd->mGameCommands);
                mSyncChecker.AddChecksum(srcId, syncCmd->mCheckSum);
            }
            break;
        }

        case MT_GameReset:
            // Sync messages that arrive before the reset is done are replayed by OnReset.
            mMissedSyncs.clear();
            mResetInProgress = true;
            break;

        case MT_GameRemovePlayer:
        {
            CastPtr<Message_GameRemovePlayer> removeMsg(message);
            CommandQueueMap::iterator it = mCommandQueueMap.find(removeMsg->mUserId);
            if (it != mCommandQueueMap.end())
                it->second->OnRemove(removeMsg->mLastFrame);
            mSyncChecker.RmvPeer(removeMsg->mUserId);
            break;
        }

        case MT_GameQOSInfo:
        {
            mQOSInfo = CastPtr<Message_GameQOSInfo>(message);
            char buffer[64];
            _snprintf(buffer, sizeof(buffer), "%d,%d,%d", mQOSInfo->mAvgPing, mQOSInfo->mWorstPing, mQOSInfo->mJitter);
            mDebugQOS.SetValue(buffer);
            break;
        }

        default:
            break;
    }
}

/**
  \brief Starts the game over: makes a command queue for every human player (the local one is
         mLocalQueue, the others are sync checker peers) and replays the sync messages that came
         in during the reset.
*/
// 0x82D01770
void OnlineNetwork::OnReset()
{
    CleanUp();

    const Sk8::BE::PlayersBackEnd *playersBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    for (unsigned int i = 0; i < MAX_GAME_PLAYERS; ++i)
    {
        if (playersBackEnd->GetPlayerType(i) == Sk8::BE::PT_Human)
        {
#line 350
            XCORE_ASSERT(playersBackEnd->GetPlayerPeerID(i) != INVALID_PEERID);
            Ptr<CommandQueue> queuePtr(new CommandQueue());
            mCommandQueueMap.insert(eastl::make_pair(playersBackEnd->GetPlayerPeerID(i), queuePtr));
            if (playersBackEnd->GetPlayerPeerID(i) == mLocalID)
                mLocalQueue = queuePtr;
            else
                mSyncChecker.AddPeer(playersBackEnd->GetPlayerPeerID(i));
        }
    }

    if (mLocalQueue)
        mDebugCommandLatency.Reset("Command Latency");

    if (mResetInProgress)
    {
        mResetInProgress = false;
        for (MissedSyncs::iterator it = mMissedSyncs.begin(), itEnd = mMissedSyncs.end(); it != itEnd; ++it)
            OnMessage(it->sync, it->from);
        mMissedSyncs.clear();
    }
}

/**
  \brief Drops every command queue and checksum.
*/
// 0x82CFC738
void OnlineNetwork::CleanUp()
{
    mSyncChecker.Reset();
    mCommandQueueMap.clear();
    mLocalQueue.reset(NULL);
    mDebugCommandLatency.Reset(NULL);
}

/**
  \brief Whether the simulation should run frames as fast as it can to catch up with the remote
         queues (only without a local queue).
*/
// 0x82CCE930
bool OnlineNetwork::ShouldCatchup() const
{
    if (mLocalQueue)
        return false;
    return mCatchup;
}

} // namespace Net
} // namespace Sk8
