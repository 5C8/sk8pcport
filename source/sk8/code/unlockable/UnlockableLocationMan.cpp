// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::UnlockableLocationMan: the environment instances of the unlockable locations, shown or hidden
/// by each location's lock.

#include "unlockablelocationman.h"

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/challenges.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/profiling/impl/profileimpl.h"

/// Attribute class key of the challenges class (Attrib::Gen::challenges::ClassKey(); the binary
/// uses the constant).
#define UNLOCK_CHALLENGES_CLASS_KEY 0x8876E0B556740E36ull
/// Key of the challenges collection whose leaves are the unlockable location challenges (name
/// unknown; as SimUnlockableLocationMan.cpp).
#define UNLOCK_LOCATION_CHALLENGES_KEY 0xBC5F68B2AE65F212ull

namespace Sk8 {

/**
  \brief Creates the manager: no instances, every location unlocked.
*/
// 0x830A0038
#line 16
UnlockableLocationMan::UnlockableLocationMan()
{
    mLocationsLockStatus.reset();
}

// 0x8309FD88
#line 21
UnlockableLocationMan::~UnlockableLocationMan()
{
}

/**
  \brief Maps the environment instances of every unlockable location challenge: the geometry shown
         while the location is locked and the geometry shown once it is unlocked.
*/
// 0x830A0120
#line 25
void UnlockableLocationMan::Init()
{
    tUnlockableEnviroInstanceContext unlockableInstanceContext;
    eastl::vector<unsigned __int64> unlockableChallengeKeys;
    AttribSysUtils::GetLeafCollections(UNLOCK_CHALLENGES_CLASS_KEY, UNLOCK_LOCATION_CHALLENGES_KEY, unlockableChallengeKeys);

    // A location's challenge index is its bit in mLocationsLockStatus.
    const unsigned int numLocations = unlockableChallengeKeys.size();



    XCORE_ASSERT_MSG(numLocations <= kMaxUnlockableLocationChallenges, "Max number of unlockable locations is exceeded!\n");

    for (unsigned int i = 0; i < numLocations; ++i)
    {
        const Attrib::Gen::challenges unlockableChallenge(unlockableChallengeKeys[i], 0);
        unlockableInstanceContext.mChallengeIndex = static_cast<signed char>(i);

        // The geometry shown while the location is locked.
        unlockableInstanceContext.mIsUnlockedEnvInst = false;
        const unsigned int numLockedInstances = unlockableChallenge.Num_UnlockGeometryOnLocked();
        for (unsigned int j = 0; j < numLockedInstances; ++j)
        {
            mUnlockableEnviroInstanceContextMap[unlockableChallenge.UnlockGeometryOnLocked(j).ID] = unlockableInstanceContext;
        }









        // The geometry shown once it is unlocked.
        unlockableInstanceContext.mIsUnlockedEnvInst = true;
        const unsigned int numUnlockedInstances = unlockableChallenge.Num_UnlockGeometryOnUnlocked();

        for (unsigned int j = 0; j < numUnlockedInstances; ++j)
        {
            mUnlockableEnviroInstanceContextMap[unlockableChallenge.UnlockGeometryOnUnlocked(j).ID] = unlockableInstanceContext;
        }

    }
}

/**
  \brief Removes the instances from the world and forgets them; every location is unlocked again.
*/
// 0x830A0430
#line 72
void UnlockableLocationMan::DeInit()
{
    Flush();

    mUnlockableEnviroInstanceContextMap.clear();
    mLocationsLockStatus.reset();
}

/**
  \brief Removes every mapped instance that is in the world.
*/
// 0x8309FDA8
#line 80
void UnlockableLocationMan::Flush()
{

    tUnlockableEnviroInstanceContextMap::iterator it = mUnlockableEnviroInstanceContextMap.begin();
    tUnlockableEnviroInstanceContextMap::iterator end = mUnlockableEnviroInstanceContextMap.end();

    for (; it != end; ++it)
    {

        if (it->second.mpInstance != NULL && it->second.mIsInWorld)
        {
            RemEnviroInstance(it->second.mpInstance);
        }
    }
}

/**
  \brief Adds an environment instance to the world (see AddEnviroInstance(pInstance, addToQueue)).
  \param pInstance  The instance.
*/
// 0x8309FE80
#line 96
void UnlockableLocationMan::AddEnviroInstance(pegasus::tInstance *pInstance)
{
    AddEnviroInstance(pInstance, false);
}

/**
  \brief Queues an environment instance for the world (see AddEnviroInstance(pInstance, addToQueue)).
  \param pInstance  The instance.
*/
// 0x8309FE90
#line 101
void UnlockableLocationMan::AddEnviroInstanceToQueue(pegasus::tInstance *pInstance)
{
    AddEnviroInstance(pInstance, true);
}

/**
  \brief Adds an environment instance to the world, unless it is an unlockable location's instance
         its location's lock hides (the locked geometry of an unlocked location, or the other way).
  \param pInstance   The instance.
  \param addToQueue  Queue it (AddToWorldQueue) instead of adding it at once (AddToWorld).
*/
// 0x8309FA20
#line 106
void UnlockableLocationMan::AddEnviroInstance(pegasus::tInstance *pInstance, bool addToQueue)
{
    PROFILE_FUNCTION();
    if (pInstance == NULL)
    {   XCORE_ASSERT_MSG(false, "Environment asset does not exist in the asset registry\n");
        return;
    }


    bool addToWorld = true;
    tUnlockableEnviroInstanceContextMap::iterator unlockableEnviroInstIter = mUnlockableEnviroInstanceContextMap.find(pInstance->m_uiGuidLocal);
    if (unlockableEnviroInstIter != mUnlockableEnviroInstanceContextMap.end())
    {
        tUnlockableEnviroInstanceContext &context = unlockableEnviroInstIter->second;

        // The locked geometry shows while the location is locked, the unlocked geometry
        // otherwise.


        const bool isLocked = mLocationsLockStatus.test(context.mChallengeIndex);
        addToWorld = isLocked == !context.mIsUnlockedEnvInst;

        context.mpInstance = pInstance;
        context.mIsInWorld = addToWorld;
    }


    if (addToWorld)
    {
        if (addToQueue)
        {
            AddToWorldQueue(pInstance);
        }
        else
        {
            AddToWorld(pInstance);
        }
    }
}

/**
  \brief Adds the queued instances to the world.
*/
// 0x8309EB98
#line 146
void UnlockableLocationMan::FlushEnviroQueue()
{
    FlushWorldQueue();
}

/**
  \brief Removes an environment instance from the world (and marks a mapped one as out of it).
  \param pInstance  The instance.
*/
// 0x8309FBC8
#line 151
void UnlockableLocationMan::RemEnviroInstance(pegasus::tInstance *pInstance)
{
    PROFILE_FUNCTION();
    if (pInstance == NULL)
    {   XCORE_ASSERT_MSG(false, "Environment asset does not exist in the asset registry\n");
        return;
    }

    tUnlockableEnviroInstanceContextMap::iterator unlockableEnviroInstIter = mUnlockableEnviroInstanceContextMap.find(pInstance->m_uiGuidLocal);
    if (unlockableEnviroInstIter != mUnlockableEnviroInstanceContextMap.end())
    {
        tUnlockableEnviroInstanceContext &context = unlockableEnviroInstIter->second;

        context.mpInstance = NULL;
        context.mIsInWorld = false;
    }

    RemFromWorld(pInstance);
}

/**
  \brief Shows or hides the mapped instances in the world after the locations' locks changed.
*/
// 0x8309F270
#line 173
void UnlockableLocationMan::UpdateEnviroInstanceLocks()
{
    tUnlockableEnviroInstanceContextMap::iterator it = mUnlockableEnviroInstanceContextMap.begin();



    tUnlockableEnviroInstanceContextMap::iterator end = mUnlockableEnviroInstanceContextMap.end();
    for (; it != end; ++it)
    {
        tUnlockableEnviroInstanceContext &context = it->second;


        const bool isLocked = mLocationsLockStatus.test(context.mChallengeIndex);


        const bool shouldBeInWorld = isLocked == !context.mIsUnlockedEnvInst;

        if (context.mpInstance != NULL && context.mIsInWorld != shouldBeInWorld)
        {


            if (shouldBeInWorld)
            {
                AddToWorld(context.mpInstance);
            }
            else
            {
                RemFromWorld(context.mpInstance);
            }

            context.mIsInWorld = shouldBeInWorld;
        }
    }
}

} // namespace Sk8
