// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::OnlineNetwork: the INetwork of online games.

#ifndef NET_IMPL_NETONLINENETWORK_H
#define NET_IMPL_NETONLINENETWORK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netcommandqueue.h"
#include "netspeedcontrol.h"
#include "netstats.h"
#include "netsyncchecker.h"
#include "EASTL/fixed_map.h"
#include "interfaces/inetwork.h"
#include "net/netinterfaces.h"
#include "netmessages.h"
#include "net/Impl/netdevnetwork.h"

namespace Sk8 {
namespace Net {

class OutputEvent;

/// Network of online games (an INetwork and a private IEventListener): keeps one CommandQueue per player
/// (mCommandQueueMap, the local player's own queue in mLocalQueue, local id mLocalID) and exchanges the commands of
/// each frame (SendCommands, GetCommands, OnSimulate); mSyncChecker compares the simulation checksums, mSpeedControl
/// lets the simulation run ahead according to the queue sizes, mStats is recalculated once per second in Update,
/// OnEvent and OnMessage take the network events and the messages of the other peers (sync messages that arrive early
/// are kept in mMissedSyncs).
class OnlineNetwork : public Sk8::INetwork, private IEventListener
{
public:
    /// A game sync message that could not be used yet, with the id of the peer it came from.
    struct MissedSync
    {
        Ptr<Message_GameSync> sync;
        __int64 from;
    };

    typedef eastl::fixed_map<__int64,Ptr<CommandQueue>,6,1,eastl::less<__int64>,eastl::allocator> CommandQueueMap;
    typedef eastl::fixed_vector<OnlineNetwork::MissedSync,256,1,eastl::allocator> MissedSyncs;
private:
    SyncChecker mSyncChecker;
    Stats mStats;
    SpeedControl mSpeedControl;
    const __int64 mLocalID;
    eastl::fixed_map<__int64,Ptr<CommandQueue>,6,1,eastl::less<__int64>,eastl::allocator> mCommandQueueMap;
    Ptr<CommandQueue> mLocalQueue;
    eastl::fixed_vector<OnlineNetwork::MissedSync,256,1,eastl::allocator> mMissedSyncs;
    bool mCatchup;
    bool mResetInProgress;
    bool mWaitingForQueueRemoval;
    xcore::StopWatch mHeartBeatTimer;
    Ptr<Message_GameQOSInfo> mQOSInfo;
    Sk8::DebugStringRef mHostIp;
    Sk8::DebugStringRef mDebugQOS;
    Sk8::DebugStringRef mDebugCommandLatency;

public:
    OnlineNetwork(Sk8::SyncLog::SyncLevel level);

    virtual ~OnlineNetwork();

private:
    virtual void Update();

    virtual bool SendCommands(unsigned int frame, const eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands);

    virtual bool GetCommands(unsigned int frame, eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands, bool visualUpdate);

    virtual void OnSimulate(unsigned int frame);

    virtual bool HasUpdate() const;

    virtual bool IsInSync() const;

    virtual void OnReset();

    virtual void OnEvent(const OutputEvent &event);

    virtual void OnMessage(const Ptr<Message> &message, __int64 srcId);

    virtual bool ShouldCatchup() const;

    void CleanUp();
};

} // namespace Net
} // namespace Sk8

#endif // NET_IMPL_NETONLINENETWORK_H
