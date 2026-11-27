// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionEffectDefinition and cLionEffectInstance: Lion effects and their running instances.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include <xtl.h>  // NULL
#include "lionbindings.h"  // cLionBindings
class cLionForceEffect;
class cLionGeomEffect;
class cLionLightEffect;
class cLionParticleEffect;
class cLionPostProEffect;

#ifndef LIONEFFECT_H
#define LIONEFFECT_H

#if defined _MSC_VER
    #pragma once
#endif

/// A named effect: lists of its particle, post-processing, geometry, force and light parts, and bindings.
class cLionEffectDefinition
{
public:
    unsigned int mNameHash;
    cLionParticleEffect *mpParticles;
    cLionPostProEffect *mpPostPro;
    cLionGeomEffect *mpGeom;
    cLionForceEffect *mpForces;
    cLionLightEffect *mpLights;
    cLionBindings *mpBindings;
    cLionEffectDefinition *mpNext;

    void Init(const char *);

    void DeInit();

    float GetDurationMax() const;
};

/// A running instance of an effect definition, with its own bindings; a list node.
class cLionEffectInstance
{
public:
    cLionBindings mBindings;
    cLionEffectDefinition *mpDefinition;
    cLionEffectInstance *mpNext;
    unsigned int mPad[2];

    cLionEffectDefinition *GetpEffectDefinition() const;

    void SetpEffectDefinition(cLionEffectDefinition *);

    // 0x831D4DF0
    cLionBindings *GetpBindings()
    {
        return &mBindings;
    }

    void SetBindings(cLionBindings &);

    cLionEffectInstance *GetpNext() const;

    void SetpNext(cLionEffectInstance *);
};

#endif // LIONEFFECT_H
