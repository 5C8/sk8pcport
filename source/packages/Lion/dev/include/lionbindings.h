// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionBindings: what a Lion effect instance is attached to (locators, scaler, trigger).
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "ext-include/maths/vector.h"  // cVector
#include "particlerandomseed.h"  // cParticleRandomSeed
class cParticleLocator;
class cParticleScaler;
class cParticleTrigger;

#ifndef LIONBINDINGS_H
#define LIONBINDINGS_H

#if defined _MSC_VER
    #pragma once
#endif

/// What an effect instance is bound to: its locators, scaler and trigger, its random seed; a list node.
class cLionBindings
{
public:
    unsigned int mLocatorCount;
    unsigned int mWorldIndex;
    cParticleLocator **mppLocators;
    cParticleLocator *mpLocator;
    cParticleScaler *mpScaler;
    cParticleTrigger *mpTrigger;
    cParticleRandomSeed mSeed;
    cLionBindings *mpNext;

    void Init();

    void DeInit();

    void SetLocatorCount(const unsigned int);

    // 0x83A442C8
    void SetpLocator(const unsigned int aIndex, cParticleLocator *apLocator)
    {
        mppLocators[aIndex] = apLocator;
    }

    void SetpLocator(cParticleLocator *);

    void SetpScaler(cParticleScaler *);

    void SetpTrigger(cParticleTrigger *);

    // 0x831D4DD8
    void SetWorldIndex(const unsigned int aWorldIndex)
    {
        mWorldIndex = aWorldIndex;
    }

    cParticleLocator *GetpLocator(const unsigned int);

    cParticleLocator *GetpLocator();

    cParticleScaler *GetpScaler();

    cParticleTrigger *GetpTrigger();

    unsigned int GetWorldIndex();

    cLionBindings *GetpNext();

    void SetpNext(cLionBindings *);
};

// Inline members (map: inline; rebuilt from the copies the compiler emitted).

// 0x831D2718: the main locator.
inline cParticleLocator *cLionBindings::GetpLocator()
{
    return mpLocator;
}

// 0x831D2720
inline unsigned int cLionBindings::GetWorldIndex()
{
    return mWorldIndex;
}

// 0x831D6358 (emitted in LionPostProEffectManager.obj)
inline cParticleScaler *cLionBindings::GetpScaler()
{
    return mpScaler;
}

// 0x831E96D8 (emitted in LionGeomDescriptor.obj)
inline cParticleTrigger *cLionBindings::GetpTrigger()
{
    return mpTrigger;
}

// 0x831CFEF8 (emitted in LionParticleEffectManager.obj)
inline cLionBindings *cLionBindings::GetpNext()
{
    return mpNext;
}

#endif // LIONBINDINGS_H
