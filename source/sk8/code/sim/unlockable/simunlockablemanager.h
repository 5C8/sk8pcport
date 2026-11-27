// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The simulation's unlockables manager: the unlockable locations, re-evaluated when the prerequisite
/// activities change.

#ifndef SIM_UNLOCKABLE_SIMUNLOCKABLEMANAGER_H
#define SIM_UNLOCKABLE_SIMUNLOCKABLEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "SimUnlockableLocationMan.h"
#include "eventsys/runtime/hermes.h"
#include "generated/eventsys/messages/cmsgreevaluateprereqactivities.h"
class cMsgReevaluatePrereqActivities;

namespace Sk8 {

/// Simulation side of the unlockables: owns the unlockable location manager and listens for
/// cMsgReevaluatePrereqActivities.
class SimUnlockableManager
{
    SimUnlockableLocationMan mUnlockableLocationMan;
    Hermes::SmartHandle mReevaluatePrereqActivitiesHandle;

public:
    SimUnlockableManager();

    ~SimUnlockableManager();

    void Init();

    void DeInit();

    // 0x82DF2A48 (const), 0x82BECDA8: the PDB puts the const overload on line 24, the other on 25.
#line 24
    const SimUnlockableLocationMan &GetUnlockableLocationMan() const { return mUnlockableLocationMan; }
    SimUnlockableLocationMan &GetUnlockableLocationMan() { return mUnlockableLocationMan; }

private:
    void ReceiveReevaluatePrereqActivitiesMsg(const cMsgReevaluatePrereqActivities &msg);
};

} // namespace Sk8

#endif // SIM_UNLOCKABLE_SIMUNLOCKABLEMANAGER_H
