// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SimUnlockableLocationMan: the simulation's unlockable locations (lock status, collision volumes).

#ifndef SIM_UNLOCKABLE_SIMUNLOCKABLELOCATIONMAN_H
#define SIM_UNLOCKABLE_SIMUNLOCKABLELOCATIONMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "unlockable/unlockablelocationman.h"
#include "xcore/impl/assert.h"
namespace Sk8 {

/// The simulation's unlockable location manager: sets each location's lock from the challenge
/// progression and adds or removes the locations' instances in the physics world (the queued
/// variants are the presentation's only).
class SimUnlockableLocationMan : public UnlockableLocationMan
{
public:
    SimUnlockableLocationMan();
    virtual ~SimUnlockableLocationMan();
    virtual void Init();
    void UpdateLocationsLocksStatus();
    virtual void AddToWorld(pegasus::tInstance *pInstance);

    // 0x82FC2FA0 AddToWorldQueue, 0x82FC2FE8 FlushWorldQueue (asserts on lines 25 and 26)
#line 25
    virtual void AddToWorldQueue(pegasus::tInstance *pInstance) { XCORE_ASSERT(0); }
    virtual void FlushWorldQueue() { XCORE_ASSERT(0); }

    virtual void RemFromWorld(pegasus::tInstance *pInstance);
};

} // namespace Sk8

#endif // SIM_UNLOCKABLE_SIMUNLOCKABLELOCATIONMAN_H
