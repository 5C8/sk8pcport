// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightEffectManager: the light effects of the loaded Lion effect definitions and the lights of the
/// bindings playing them.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Lights type: the class
/// and member function names come from the mangled names, the layouts from the code (AppInit,
/// BindingsAttach; 16 bytes to cLionLightParser's singleton in the map); the header and data member names
/// are reconstructions (UNPROVEN).

#ifndef LIONLIGHTEFFECTMANAGER_H
#define LIONLIGHTEFFECTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "particlerandomseed.h"

#include <stddef.h>

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionBindings;
class cLionEffectDefinition;
class cLionLightEffect;
class cTime;

/// One light of a playing effect as registered with the renderer (8 bytes).
class cLionLightContainer
{
public:
    unsigned int mFlags;                        ///< Bit 0: registered (cParticleRender::LightRegister).
    unsigned int mHandle;                       ///< The renderer's handle.

    // 0x831D7108
    void Init()
    {
        mFlags = 0;
        mHandle = 0;
    }

    // 0x831D7118
    unsigned int IsRegistered()
    {
        return mFlags & 1;
    }

    // 0x831D7128
    void SetRegistered(const unsigned int aRegistered)
    {
        if (aRegistered != 0)
        {
            mFlags |= 1;
        }
        else
        {
            mFlags &= ~1u;
        }
    }
};

/// The lights of one light effect played by one bindings (16 bytes): a container per descriptor.
class cLionLightEmitter
{
public:
    cLionLightContainer *mpContainers;          ///< mDescriptorCount entries.
    cLionLightEffect *mpEffect;
    cLionBindings *mpBindings;
    cLionLightEmitter *mpNext;

    // 0x831D7150
    void Init()
    {
        mpContainers = NULL;
        mpEffect = NULL;
        mpBindings = NULL;
        mpNext = NULL;
    }
};

/// Singleton list of the light effects and of the emitters playing them.
class cLionLightEffectManager
{
    static cLionLightEffectManager mSingleton;

public:
    EA::Allocator::ITaggedAllocator *mpAllocator;
    cLionLightEffect *mpEffects;                ///< Linked through cLionLightEffect::mpNext.
    cLionLightEmitter *mpEmitters;              ///< Linked through cLionLightEmitter::mpNext.
    cParticleRandomSeed mRandomSeed;

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    void Render(const cTime &, unsigned int, unsigned int, unsigned int);

    cLionLightEffect *EffectCreate(const char *, cLionEffectDefinition *);

    void EffectDestroy(cLionLightEffect *);

    cLionLightEffect *EffectClone(cLionLightEffect *, cLionEffectDefinition *);

    cLionLightEffect *GetpEffect(const char *);

    void DefinitionAttach(cLionEffectDefinition *);

    void DefinitionRemove(cLionEffectDefinition *);

    void BindingsAttach(cLionLightEffect *, cLionBindings *);

    void BindingsRemove(cLionLightEffect *, cLionBindings *);

    // 0x831E3EC0 (emitted in LionLightEffect.obj)
    EA::Allocator::ITaggedAllocator *GetpAllocator()
    {
        return mpAllocator;
    }

    // 0x831CA5A0 (emitted in LionChunkManager.obj)
    static cLionLightEffectManager *GetMe()
    {
        return &mSingleton;
    }
};

#endif // LIONLIGHTEFFECTMANAGER_H
