// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SimUnlockableLocationMan: the simulation's unlockable locations.

#include "SimUnlockableLocationMan.h"

#include "challenge/progressionmanager.h"
#include "physics/physicsworld.h"
#include "scaffold/attrib/attribsysutils.h"
#include "sim/sim.h"

/// Attribute class key of the challenges class (Attrib::Gen::challenges::ClassKey(); the binary
/// uses the constant).
#define SIMUNLOCK_CHALLENGES_CLASS_KEY 0x8876E0B556740E36ull
/// Key of the challenges collection whose leaves are the unlockable location challenges (name
/// unknown).
#define SIMUNLOCK_LOCATION_CHALLENGES_KEY 0xBC5F68B2AE65F212ull

namespace Sk8 {

// 0x82FC2F50
#line 13
SimUnlockableLocationMan::SimUnlockableLocationMan()
{
}

// 0x82FC3030
#line 17
SimUnlockableLocationMan::~SimUnlockableLocationMan()
{
}

/**
  \brief Initializes the base and sets the locations' locks.
*/
// 0x82FCA380
#line 21
void SimUnlockableLocationMan::Init()
{
    UnlockableLocationMan::Init();

    UpdateLocationsLocksStatus();
}

/**
  \brief Sets each unlockable location's lock bit: locked unless the progression opens its
         challenge or the game is a network game.
*/
// 0x82FC7228
#line 29
void SimUnlockableLocationMan::UpdateLocationsLocksStatus()
{
    eastl::vector<unsigned __int64> unlockableChallengeKeys;
    AttribSysUtils::GetLeafCollections(SIMUNLOCK_CHALLENGES_CLASS_KEY, SIMUNLOCK_LOCATION_CHALLENGES_KEY, unlockableChallengeKeys);

    // One lock bit per location.
    const unsigned int numLocations = unlockableChallengeKeys.size();

    XCORE_ASSERT_MSG(numLocations <= kMaxUnlockableLocationChallenges, "Max number of unlockable locations is exceeded!\n");

    // Every location is open in a network game.
    const bool isNetworkGame = TheSimulation::Get().IsNetworkGame();
    for (unsigned int i = 0; i < numLocations; ++i)
    {
        const unsigned __int64 challengeKey = unlockableChallengeKeys[i];
        const bool isOpen = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().ShouldBeOpen(challengeKey);

        // Bit i set: location i is locked.
        mLocationsLockStatus.set(i, !isOpen && !isNetworkGame);
    }
}

/**
  \brief Adds a location instance's collision to the physics world.
  \param pInstance  The instance.
*/
// 0x82FC7458
#line 51
void SimUnlockableLocationMan::AddToWorld(pegasus::tInstance *pInstance)
{
    TheSimulation::Get().GetPhysicsWorld().AddVolume(pInstance);
}

/**
  \brief Removes a location instance's collision from the physics world.
  \param pInstance  The instance.
*/
// 0x82FC74F8
#line 57
void SimUnlockableLocationMan::RemFromWorld(pegasus::tInstance *pInstance)
{
    TheSimulation::Get().GetPhysicsWorld().RemoveVolume(pInstance);
}

} // namespace Sk8
