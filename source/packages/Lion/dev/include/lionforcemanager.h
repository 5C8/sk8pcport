// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionForceManager: manager of the Lion force effects.

#ifndef LIONFORCEMANAGER_H
#define LIONFORCEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionEffectDefinition;
class cLionForceEffect;
class cVector;

/// Singleton that owns the Lion force effects: creates, clones and destroys them, attaches the
/// forces of effect definitions and sums the forces acting at a position.
class cLionForceManager
{
    static cLionForceManager mSingleton;
    unsigned int mForceCount;
    EA::Allocator::ITaggedAllocator *mpAllocator;
    cLionForceEffect *mpForces;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    cLionForceEffect *EffectCreate(const char *, const unsigned int);

    void EffectDestroy(cLionForceEffect *);

    cLionForceEffect *EffectClone(cLionForceEffect *);

    void DefinitionAttach(cLionEffectDefinition *);

    void DefinitionRemove(cLionEffectDefinition *);

    unsigned int CollectForces(const cVector &, const float, cVector &);

    // 0x82A3CA28
    static cLionForceManager *GetMe()
    {
        return &cLionForceManager::mSingleton;
    }
};

#endif // LIONFORCEMANAGER_H
