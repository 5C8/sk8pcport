// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SimUnlockableManager: the simulation's unlockables manager.

#include "simunlockablemanager.h"

#include "generated/eventsys/messages/cmsgreevaluateprereqactivities.h"
#include "sim/sim.h"

namespace Sk8 {

/**
  \brief Creates the manager and listens for cMsgReevaluatePrereqActivities on the sim's broadcaster.
*/
// 0x82FCD140
#line 7
SimUnlockableManager::SimUnlockableManager()
{


    mReevaluatePrereqActivitiesHandle = TheSimulation::Get().GetBroadcaster().AddHandler(this, &SimUnlockableManager::ReceiveReevaluatePrereqActivitiesMsg, 0);
}

// 0x82FC4B38
#line 14
SimUnlockableManager::~SimUnlockableManager()
{
}

// 0x82FC3048
#line 18
void SimUnlockableManager::Init()
{
    mUnlockableLocationMan.Init();
}

// 0x82FC3060
#line 23
void SimUnlockableManager::DeInit()
{
    mUnlockableLocationMan.DeInit();
}

/**
  \brief The prerequisite activities changed: re-evaluates the locations' locks and the
         environment instances that depend on them.
  \param msg  The message.
*/
// 0x82FC7598
#line 28
void SimUnlockableManager::ReceiveReevaluatePrereqActivitiesMsg(const cMsgReevaluatePrereqActivities &msg)
{
    mUnlockableLocationMan.UpdateLocationsLocksStatus();
    mUnlockableLocationMan.UpdateEnviroInstanceLocks();
}

} // namespace Sk8
