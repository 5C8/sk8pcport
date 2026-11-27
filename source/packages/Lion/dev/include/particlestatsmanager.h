// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleStatsManager: Lion particle system profiling counters (cycles, memory, object counts);
/// cParticleStatsAllocator, the allocator wrapper that counts memory.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include <xtl.h>  // NULL
#include "ext-include/common/profilercounter.h"  // sProfilerCounter
#include "lioneffect.h"  // cLionEffectInstance
#include "particleemitter.h"  // cParticleEmitter
#include "particlelocator.h"  // cParticleLocator
namespace EA {

struct TagValuePair;

} // namespace EA

#ifndef PARTICLESTATSMANAGER_H
#define PARTICLESTATSMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif


namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

/// ITaggedAllocator that forwards to another allocator and counts its allocations and bytes.
class cParticleStatsAllocator : public EA::Allocator::ITaggedAllocator
{
    EA::Allocator::ITaggedAllocator *mpAllocator;
    int mAllocCount;
    int mAllocBytes;

public:
    cParticleStatsAllocator();

    virtual void *Alloc(unsigned int, const char *, unsigned int, unsigned int, unsigned int);

    virtual void *Alloc(unsigned int, const char *, unsigned int);

    virtual void *Alloc(unsigned int, const EA::TagValuePair &);

    virtual void Free(void *, unsigned int);

    virtual void Validate();

    virtual int AddRef();

    virtual int Release();

    void SetpAllocator(EA::Allocator::ITaggedAllocator *);

    void Reset();

    int GetAllocCount() const;

    int GetAllocBytes() const;

    virtual ~cParticleStatsAllocator();
};

/// Singleton holding one sProfilerCounter per stat for each of up to 64 stat groups (AppInit sets the
/// group count); counting is off until Enable. WrapAllocator puts mStatsAllocator in front of an
/// allocator to count its allocations.
class cParticleStatsManager
{
public:
    /// Stat indices: the second index of mStats (StatStart and friends ignore stat >= eSTAT_LIMIT).
    enum
    {
        eSTAT_CYCLES_UPDATE = 0,
        eSTAT_CYCLES_RENDER = 1,
        eSTAT_TOTAL_MEMORY_USE = 2,
        eSTAT_STATIC_MEMORY_USE = 3,
        eSTAT_BEHAVIOURS = 4,
        eSTAT_DESCRIPTORS = 5,
        eSTAT_DEFINITIONS = 6,
        eSTAT_EFFECTS = 7,
        eSTAT_EMITTERS = 8,
        eSTAT_STATIC_BUCKETS = 9,
        eSTAT_DYNAMIC_BUCKETS = 10,
        eSTAT_STATIC_PARTICLES = 11,
        eSTAT_DYNAMIC_PARTICLES = 12,
        eSTAT_VEC_BUCKETS = 13,
        eSTAT_VEC_PARTICLES = 14,
        eSTAT_MAT_BUCKETS = 15,
        eSTAT_MAT_PARTICLES = 16,
        eSTAT_LIMIT = 17,
    };

private:
    static cParticleStatsManager mSingleton;
    unsigned int mGroupCount;
    unsigned int mEnabledFlag;
    cParticleStatsAllocator mStatsAllocator;
    sProfilerCounter mStats[64][17];

public:
    void AppInit(const unsigned int);

    void AppDeInit();

    void GameInit();

    void GameDeInit();

    void Update(const unsigned int);

    void Enable();

    void Disable();

    void Reset();

    EA::Allocator::ITaggedAllocator *WrapAllocator(EA::Allocator::ITaggedAllocator *);

    unsigned int IsEnabled() const;

    // 0x83A44308: the counter of stat aStat in group aGroup.
    sProfilerCounter &GetStat(const unsigned int aStat, const unsigned int aGroup)
    {
        return mStats[aGroup][aStat];
    }

    void StatStart(const unsigned int, const unsigned int, const unsigned int);

    void StatStop(const unsigned int, const unsigned int, const unsigned int);

    void StatUpdate(const unsigned int, const unsigned int, const unsigned int);

    void StatSetBudget(const unsigned int, const unsigned int, const unsigned int);

    // 0x82A3CAB8
    static cParticleStatsManager *GetMe()
    {
        return &cParticleStatsManager::mSingleton;
    }

    cParticleStatsManager();

    ~cParticleStatsManager();
};

// cParticleStatsAllocator: its inline members (map: inline; the Lion
// library shipped without debug information, so these were rebuilt from the emitted copies).

// 0x831D37C0
inline void cParticleStatsAllocator::SetpAllocator(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x831D37C8
inline void cParticleStatsAllocator::Reset()
{
    mAllocBytes = 0;
    mAllocCount = 0;
}

// 0x831D37D8
inline int cParticleStatsAllocator::GetAllocBytes() const
{
    return mAllocBytes;
}

// 0x831D42E8
inline void cParticleStatsAllocator::Validate()
{
    mpAllocator->Validate();
}

// 0x831D4300: the wrapper is a member of cParticleStatsManager, not reference counted.
inline int cParticleStatsAllocator::AddRef()
{
    return 0;
}

// 0x831D4308
inline int cParticleStatsAllocator::Release()
{
    return 0;
}

// 0x831D3C18
inline cParticleStatsAllocator::~cParticleStatsAllocator()
{
}

// cParticleStatsManager: its inline members.

// 0x831D37E0
inline unsigned int cParticleStatsManager::IsEnabled() const
{
    return mEnabledFlag;
}

// 0x831D4388: constructs mStatsAllocator only (the group count and flag are set by AppInit).
inline cParticleStatsManager::cParticleStatsManager()
{
}

// 0x831D4280
inline cParticleStatsManager::~cParticleStatsManager()
{
}

#endif // PARTICLESTATSMANAGER_H
