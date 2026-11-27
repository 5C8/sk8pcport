// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionParticleEffect: the particle part of a Lion effect.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
class cParticleDescriptor;

#ifndef LIONPARTICLEEFFECT_H
#define LIONPARTICLEEFFECT_H

#if defined _MSC_VER
    #pragma once
#endif

/// Particle part of an effect: its list of particle descriptors (emitters) and their render group.
class cLionParticleEffect
{
public:
    unsigned int mHash;
    unsigned int mFlags;
    unsigned int mRenderGroup;
    cParticleDescriptor *mpDescriptors;
    cLionParticleEffect *mpNext;

    void Init(const char *);

    void DeInit();

    cParticleDescriptor *DescriptorAdd();

    cParticleDescriptor *DescriptorClone(const cParticleDescriptor *);

    void DescriptorRemove(cParticleDescriptor *);

    void DescriptorMoveUp(cParticleDescriptor *);

    void DescriptorMoveDown(cParticleDescriptor *);

    float GetDurationMax() const;

    float GetRadius() const;

    static int GetGlobalDescriptorsCount();
};

#endif // LIONPARTICLEEFFECT_H
