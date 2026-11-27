// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutModule_StatsKeeper: the stats module of the physics output.

#ifndef PHYSICS_OUTPUT_MODULES_STATSKEEPER_H
#define PHYSICS_OUTPUT_MODULES_STATSKEEPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutmodule.h"
#include "physics/physdata.h"

namespace Sk8 {
namespace Physics {

/// Module of the physics output that owns a StatsKeeperData (mOutput); Update is empty in this build.
class PhysOutModule_StatsKeeper : public IPhysOutModule
{
    StatsKeeperData mOutput;

public:
    PhysOutModule_StatsKeeper();

    virtual void Update(Sk8::SimulationFlags updateMask);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_STATSKEEPER_H
