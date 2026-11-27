// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::GhostProxy: command proxy that plays a ghost into the simulation.

#ifndef GHOST_GHOSTPROXY_H
#define GHOST_GHOSTPROXY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ghost.h"
#include "interfaces/icommandproxy.h"

namespace Sk8 {

class Command;
class SimController;

/// Command proxy of a ghost (one skater of the simulation, selected by mSimPlayerIndex): DoCommand takes the commands for the
/// skater manager, Tick advances the ghost and CheckGhostState resynchronizes it ("Ghost: Resyncing Ghost").
class GhostProxy : public ICommandProxy
{
    SimController *mSimController;
    int mSimPlayerIndex;
    Ghost::State mLastState;

public:
    GhostProxy(SimController *simController, int simPlayerIndex);

    virtual void DoCommand(const Command &command);

    virtual void Tick();

private:
    void CheckGhostState();
};

} // namespace Sk8

#endif // GHOST_GHOSTPROXY_H
