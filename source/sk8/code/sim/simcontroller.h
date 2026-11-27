// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SimController: the simulation's frame and command controller.

#ifndef SIM_SIMCONTROLLER_H
#define SIM_SIMCONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/scoped_ptr.h"
#include "eventsys/runtime/hermes.h"
#include "interfaces/icommandproxy.h"
#include "interfaces/inetwork.h"
#include "entity/Entity.h"           // SimulationFlags
#include "xcore/impl/thread.h"       // xcore::StopWatch
#include "generated/eventsys/messages/cmsgteleport.h"
namespace Sk8 {

class IStreamerController;
class Simulation;

} // namespace Sk8

class cMsgTeleport;

namespace Sk8 {

/// Runs the simulation's game frames: collects the frame's commands (local, network and ghost replay commands) as the
/// command proxy, generates the sync commands and drives the streamer controller (paused for a few frames after a
/// teleport, ReceiveTeleportMsg).
class SimController : public ICommandProxy
{
public:
    enum NetType
    {
        NT_None = 0,
        NT_SP = 1,
        NT_MP = 2,
        NT_Ghost = 3,
    };

private:
    Hermes::SmartHandle mTeleportHandle;
    Simulation &mSimulation;
    eastl::scoped_ptr<INetwork,eastl::smart_ptr_deleter<INetwork> > mNetwork;
    SimController::NetType mNetType;
    unsigned int mNextGenFrame;
    eastl::fixed_vector<Command,10,1,eastl::allocator> mCommands;
    eastl::fixed_vector<Command,10,1,eastl::allocator> mGhostCommands;
    eastl::fixed_vector<Command,10,1,eastl::allocator> mExecGhostCommands;
    bool mValidGhostCommand;
    xcore::StopWatch mTimeSinceLastUpdate;
    IStreamerController *mStreamerController;
    unsigned int mStreamPauseTick;
    xcore::StopWatch mJuiceStopWatch;

public:
    SimController(Simulation &sim);

    virtual ~SimController();

    bool NeedsUpdate();

    bool GenerateSyncCommand();

    void Reset();

    SimulationFlags Update(SimulationFlags submitMask);

    virtual void DoCommand(const Command &command);

    // 0x82FC9558
    virtual void Tick()
    {
    }

    // 0x82A665B0
    void DoGhostCommand(const Command &command)
    {
        mGhostCommands.push_back(command);
    }

    // 0x82BF3FE8
    INetwork *GetNetwork() const
    {
        return mNetwork.get();
    }

    unsigned int GetNextGenFrame() const;

    bool IsSimulationStalled();

    bool IsAllowingStreamerUpdate();

private:
    void PauseStreamerController();

    // 0x82FC48E8
    void ReceiveTeleportMsg(const cMsgTeleport &msg)
    {
        mStreamPauseTick = mNextGenFrame + 3;
    }
};

} // namespace Sk8

#endif // SIM_SIMCONTROLLER_H
