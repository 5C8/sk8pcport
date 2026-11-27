// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleEmitterManager: pool of the Lion particle emitters of each render group.

#ifndef PARTICLEEMITTERMANAGER_H
#define PARTICLEEMITTERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lionbindings.h"  // cLionBindings
#include "particlebucket.h"  // cParticleBucket
#include "particleemitter.h"  // cParticleEmitter
class cParticleDescriptor;

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cTime;
class iParticleRender;

/// Singleton that owns the particle emitters: AppInit allocates one block ("Lion::EmitterData") from the
/// tagged allocator holding an emitter list per render group (up to 64), each with that group's emitter count.
class cParticleEmitterManager
{
public:
    /// Header of one group's emitters, followed in the block by mEmitterCount cParticleEmitter (448 bytes
    /// each; the struct itself declares one): the counts of emitters, used and free emitters.
    struct sParticleEmitterList
    {
        unsigned int mEmitterCount;
        unsigned int mUsedCount;
        unsigned int mFreeCount;
        unsigned int mPadding[1];
        cParticleEmitter mEmitters[1];
    };

private:
    static cParticleEmitterManager mSingleton;
    unsigned int mGroupCount;
    void *mpData;
    cParticleEmitterManager::sParticleEmitterList *mpEmitterLists[64];
    EA::Allocator::ITaggedAllocator *mpAllocator;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *, const unsigned int, const unsigned int *const);

    void AppDeInit();

    void GameInit();

    void GameDeInit();

    void Update(const cTime &, const unsigned int);

    void UpdateVisibility(iParticleRender *, const unsigned int);

    void Reset();

    void Flush();

    void Register(cParticleDescriptor *, cLionBindings *);

    cParticleEmitter *Register(cParticleDescriptor *, const unsigned int);

    cParticleEmitter *RegisterSubEmitter(cParticleDescriptor *, const unsigned int);

    void UnRegister(cParticleEmitter *, const unsigned int);

    void UnRegister(cParticleDescriptor *, cLionBindings *, cLionBindings *);

    void UnRegisterDescriptor(cParticleDescriptor *);

    void SubEmitterCreate(cParticleDescriptor *, cParticleBucket *, const unsigned int, cLionBindings *);

    unsigned int GetEmitterCount(const unsigned int) const;

    unsigned int GetFreeCount(const unsigned int) const;

    unsigned int GetTotalEmitterCount(const unsigned int) const;

    unsigned int GetUsedCount(const unsigned int) const;

    // 0x831F3B80 (map: inline, emitted in ParticleRender.obj): emitter aIndex of render group aGroup.
    cParticleEmitter *GetEmitter(const unsigned int aIndex, const unsigned int aGroup) const
    {
        return &mpEmitterLists[aGroup]->mEmitters[aIndex];
    }

    void ActivateAll();

    void DeActivateAll();

    void Activate(const char *);

    void DeActivate(const char *);

    // 0x82A3CA78
    static cParticleEmitterManager *GetMe()
    {
        return &cParticleEmitterManager::mSingleton;
    }
};

// Inline members (map: inline; the Lion library shipped without debug information, so these were
// rebuilt from the copies the compiler emitted).

// 0x831D3828: the emitters AppInit gave render group aGroup.
inline unsigned int cParticleEmitterManager::GetTotalEmitterCount(const unsigned int aGroup) const
{
    return mpEmitterLists[aGroup]->mEmitterCount;
}

// 0x831D3840
inline unsigned int cParticleEmitterManager::GetUsedCount(const unsigned int aGroup) const
{
    return mpEmitterLists[aGroup]->mUsedCount;
}

#endif // PARTICLEEMITTERMANAGER_H
