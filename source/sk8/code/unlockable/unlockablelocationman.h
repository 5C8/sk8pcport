// (c) Electronic Arts. All Rights Reserved.

/// \file
/// UnlockableLocationMan: the world instances that unlockable locations add or remove.

#ifndef UNLOCKABLE_UNLOCKABLELOCATIONMAN_H
#define UNLOCKABLE_UNLOCKABLELOCATIONMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/bitset.h"
#include "EASTL/fixed_hash_map.h"

namespace pegasus {

struct tInstance;

} // namespace pegasus

namespace Sk8 {

/// Tracks the environment instances tied to unlockable locations (by instance id) and the lock
/// state of each location; the derived presentation manager adds and removes them in the world.
class UnlockableLocationMan
{
public:
    /// One unlockable environment instance: the instance, the challenge that unlocks it, whether it
    /// is the unlocked variant and whether it is in the world now.
    struct tUnlockableEnviroInstanceContext
    {
        pegasus::tInstance *mpInstance;
        signed char mChallengeIndex;
        bool mIsUnlockedEnvInst;
        bool mIsInWorld;

        tUnlockableEnviroInstanceContext()
        : mpInstance(NULL),
          mChallengeIndex(-1),
          mIsUnlockedEnvInst(false),
          mIsInWorld(false)
        {
        }
    };

    typedef eastl::fixed_hash_map<unsigned __int64,UnlockableLocationMan::tUnlockableEnviroInstanceContext,128,129,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> tUnlockableEnviroInstanceContextMap;
    typedef eastl::bitset<16> tLocationLocks;
    static const unsigned int kMaxUnlockableLocationChallenges = 16;
    static const unsigned int kMaxUnlockableEnviroInstances = 128;
protected:
    eastl::fixed_hash_map<unsigned __int64,UnlockableLocationMan::tUnlockableEnviroInstanceContext,128,129,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> mUnlockableEnviroInstanceContextMap;
    eastl::bitset<16> mLocationsLockStatus;

public:
    UnlockableLocationMan();

    virtual ~UnlockableLocationMan();

    virtual void Init();

    void DeInit();

    void Flush();

    eastl::fixed_hash_map<unsigned __int64,UnlockableLocationMan::tUnlockableEnviroInstanceContext,128,129,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> &GetUnlockableEnviroInstanceContextMap();

    const eastl::fixed_hash_map<unsigned __int64,UnlockableLocationMan::tUnlockableEnviroInstanceContext,128,129,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> &GetUnlockableEnviroInstanceContextMap() const;

    eastl::bitset<16> &GetLocationsLockStatus()
    {
        return mLocationsLockStatus;
    }

    const eastl::bitset<16> &GetLocationsLockStatus() const
    {
        return mLocationsLockStatus;
    }

    virtual void AddToWorld(pegasus::tInstance *) = 0;

    virtual void AddToWorldQueue(pegasus::tInstance *) = 0;

    virtual void FlushWorldQueue() = 0;

    virtual void RemFromWorld(pegasus::tInstance *) = 0;

protected:
    void AddEnviroInstance(pegasus::tInstance *pInstance, bool addToQueue);

public:
    void AddEnviroInstance(pegasus::tInstance *pInstance);

    void AddEnviroInstanceToQueue(pegasus::tInstance *pInstance);

    void FlushEnviroQueue();

    void RemEnviroInstance(pegasus::tInstance *pInstance);

    void UpdateEnviroInstanceLocks();
};

} // namespace Sk8

#endif // UNLOCKABLE_UNLOCKABLELOCATIONMAN_H
