// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomEffectManager: creates the Lion geometry effects and renders the attached descriptors.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Geom type: the class
/// and member function names come from the mangled names, the layout from the code (AppInit; 264 bytes
/// to cLionGeomParser's singleton in the map); the header and data member names are reconstructions
/// (UNPROVEN).

#ifndef LIONGEOMEFFECTMANAGER_H
#define LIONGEOMEFFECTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "lionbindings.h"  // cLionBindings
#include "lioneffect.h"  // cLionEffectDefinition

class cLionGeomDescriptor;
class cLionGeomEffect;

/// Singleton that allocates the geometry effects and their descriptors, keeps the effects in a list
/// and, per render group, the descriptors of the attached definitions (DefinitionAttach), which
/// Render updates and draws.
class cLionGeomEffectManager
{
    static cLionGeomEffectManager mSingleton;

public:
    /// Render groups (DefinitionAttach clamps a descriptor's group to the last one).
    enum
    {
        eRENDER_GROUP_COUNT = 64
    };

    EA::Allocator::ITaggedAllocator *mpAllocator;
    cLionGeomEffect *mpEffects;                                 ///< Linked through cLionGeomEffect::mpNext.
    cLionGeomDescriptor *mpDescriptors[eRENDER_GROUP_COUNT];    ///< Attached descriptors per render group.

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    cLionGeomEffect *EffectCreate(const char *);

    void EffectDestroy(cLionGeomEffect *);

    cLionGeomEffect *EffectClone(cLionGeomEffect *);

    void DefinitionAttach(cLionEffectDefinition *);

    void DefinitionRemove(cLionEffectDefinition *);

    cLionGeomEffect *GetpEffect(const char *);

    void Render(const cTime &, unsigned int, unsigned int, unsigned int);

    // 0x831E4190 (emitted in LionGeomEffect.obj)
    EA::Allocator::ITaggedAllocator *GetpAllocator()
    {
        return mpAllocator;
    }

    // 0x831CA540 (emitted in LionChunkManager.obj)
    static cLionGeomEffectManager *GetMe()
    {
        return &mSingleton;
    }
};

#endif // LIONGEOMEFFECTMANAGER_H
