// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProEffectManager: the post-processing effects of the loaded Lion effect definitions, and their
/// render groups.
/// The Lion library shipped without debug information and the Skate 1 PDB has no PostPro type: the class
/// and member function names come from the mangled names, the layout from the code (AppInit; 268 bytes to
/// cLionPostProParser's singleton in the map); the header and data member names are reconstructions
/// (UNPROVEN).

#ifndef LIONPOSTPROEFFECTMANAGER_H
#define LIONPOSTPROEFFECTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionEffectDefinition;
class cLionPostProDescriptor;
class cLionPostProEffect;
class cLionPostProRenderStack;
class cTime;

/// Singleton list of the post-processing effects; the descriptors of attached definitions sorted into
/// render groups, rendered through one cLionPostProRenderStack per view.
class cLionPostProEffectManager
{
    static cLionPostProEffectManager mSingleton;

public:
    enum
    {
        kRENDER_GROUP_COUNT = 64
    };

    EA::Allocator::ITaggedAllocator *mpAllocator;
    cLionPostProEffect *mpEffects;              ///< Linked through cLionPostProEffect::mpNext.
    cLionPostProDescriptor *mpRenderGroups[kRENDER_GROUP_COUNT];    ///< Through mpRenderNext.
    cLionPostProRenderStack *mpRenderStacks;    ///< One per view (AppInit's count).

    void AppInit(EA::Allocator::ITaggedAllocator *, unsigned int);

    void AppDeInit();

    void Render(const cTime &, unsigned int, unsigned int, unsigned int);

    cLionPostProEffect *EffectCreate(const char *);

    void EffectDestroy(cLionPostProEffect *);

    cLionPostProEffect *EffectClone(const cLionPostProEffect *);

    cLionPostProEffect *GetpEffect(const char *);

    void DefinitionAttach(cLionEffectDefinition *);

    void DefinitionRemove(cLionEffectDefinition *);

    // 0x831E4460 (emitted in LionPostProEffect.obj)
    EA::Allocator::ITaggedAllocator *GetpAllocator()
    {
        return mpAllocator;
    }

    // 0x831CA570 (emitted in LionChunkManager.obj)
    static cLionPostProEffectManager *GetMe()
    {
        return &mSingleton;
    }
};

#endif // LIONPOSTPROEFFECTMANAGER_H
