// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionParticleEffectManager: manager of the Lion particle effects.

#ifndef LIONPARTICLEEFFECTMANAGER_H
#define LIONPARTICLEEFFECTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "lionbindings.h"  // cLionBindings
#include "lionblockalloc.h"  // cLionBlockAlloc
#include "lioneffect.h"  // cLionEffectDefinition
class cLionParticleEffect;
class cParticleDescriptor;

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cTime;

/// Singleton that owns the Lion particle effects (block allocated): creates, clones and destroys
/// them, attaches effect definitions and bindings, finds effects by name and renders the effects
/// of the render groups.
class cLionParticleEffectManager
{
public:
    enum
    {
        eRENDERGROUP_LIMIT = 64,
    };

private:
    static cLionParticleEffectManager mSingleton;
    EA::Allocator::ITaggedAllocator *mpAllocator;
    cLionBlockAlloc mAllocator;
    cLionParticleEffect *mpEffects;
    cParticleDescriptor *mpEffectGroups[64];

public:
    void AppInit(EA::Allocator::ITaggedAllocator *, const unsigned int);

    void AppDeInit();

    void Render(const cTime &, const unsigned int, const unsigned int);

    cLionParticleEffect *EffectCreate(const char *);

    void EffectDestroy(cLionParticleEffect *);

    cLionParticleEffect *EffectClone(const cLionParticleEffect *);

    void DefinitionAttach(cLionEffectDefinition *);

    void DefinitionRemove(cLionEffectDefinition *);

    void BindingsAttach(cLionParticleEffect *, cLionBindings *);

    void BindingsRemove(cLionParticleEffect *, cLionBindings *, cLionBindings *);

    cLionParticleEffect *GetpEffect(const char *);

    // 0x831DDEC8 (emitted in ParticleDescriptor.obj)
    EA::Allocator::ITaggedAllocator *GetpAllocator()
    {
        return mpAllocator;
    }

    // 0x82A3CA48
    static cLionParticleEffectManager *GetMe()
    {
        return &cLionParticleEffectManager::mSingleton;
    }
};

#endif // LIONPARTICLEEFFECTMANAGER_H
