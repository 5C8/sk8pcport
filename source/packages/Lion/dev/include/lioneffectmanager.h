// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionEffectManager: owns the Lion effect definitions and their running instances.
/// The Lion library shipped without debug information: this header was rebuilt from the binary
/// (mangled names of the functions; data members only where the code shows them).

#ifndef LIONEFFECTMANAGER_H
#define LIONEFFECTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "lionblockalloc.h"  // cLionBlockAlloc
#include "lioneffect.h"  // cLionEffectDefinition, cLionEffectInstance
class cParticleLocator;
class cParticleScaler;
class cParticleTrigger;

/// Singleton that creates, clones and destroys effect definitions and effect instances.
class cLionEffectManager
{
    static cLionEffectManager mSingleton;
    // Members as the code uses them (no PDB layout; names are reconstructions).
    unsigned int mEffectDefCount;                   // definitions created and not destroyed
    unsigned int mEffectCount;                      // instances alive
    void *mpReserved;                               // zeroed by AppInit, never read
    cLionEffectInstance *mpEffects;                 // the instances, linked through mpNext
    EA::Allocator::ITaggedAllocator *mpAllocator;   // allocates the definitions
    cLionBlockAlloc mEffectAlloc;                   // pool of the instances

public:
    // 0x831CA4A8
    static cLionEffectManager *GetMe()
    {
        return &mSingleton;
    }

    unsigned int GetEffectDefCount();

    unsigned int GetEffectCount();

    void AppInit(EA::Allocator::ITaggedAllocator *, unsigned int);

    void AppDeInit();

    cLionEffectDefinition *EffectDefinitionCreate(const char *);

    void EffectDefinitionDestroy(cLionEffectDefinition *);

    void EffectDefinitionStop(cLionEffectDefinition *);

    void EffectDefinitionStart(cLionEffectDefinition *);

    cLionEffectInstance *EffectCreate(cLionEffectDefinition *, cParticleLocator *, cParticleScaler *, cParticleTrigger *, unsigned int);

    void EffectDestroy(cLionEffectInstance *);

    cLionEffectDefinition *EffectDefinitionClone(cLionEffectDefinition *);

    void Update(const cTime &);

    void Render(const cTime &, unsigned int, unsigned int, unsigned int);

    unsigned int GetEffectLimit();

    EA::Allocator::ITaggedAllocator *GetpAllocator();
};

// Inline members (map: inline; rebuilt from the copies the compiler emitted).

// 0x831D3858
inline unsigned int cLionEffectManager::GetEffectDefCount()
{
    return mEffectDefCount;
}

// 0x831D3860
inline unsigned int cLionEffectManager::GetEffectCount()
{
    return mEffectCount;
}

// 0x831EAF60 (copy emitted by LionForce.obj)
inline EA::Allocator::ITaggedAllocator *cLionEffectManager::GetpAllocator()
{
    return mpAllocator;
}

#endif // LIONEFFECTMANAGER_H
