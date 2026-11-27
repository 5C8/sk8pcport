// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleDescriptor: the description of one Lion particle emitter.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "lioneffect.h"  // cLionEffectDefinition
#include "particlebehaviour.h"  // cParticleBehaviour
class cParticleMaterial;

#ifndef PARTICLEDESCRIPTOR_H
#define PARTICLEDESCRIPTOR_H

#if defined _MSC_VER
    #pragma once
#endif

/// Description of one emitter of an effect: eDO_* options, material, behaviour, curves.
class cParticleDescriptor
{
public:
    enum
    {
        eDO_LIGHTING = 1,
        eDO_INTENSITY = 2,
        eDO_REPEAT = 4,
        eDO_CELLRENDER = 8,
        eDO_DYNAMICPLACE = 16,
        eDO_USE_MATRICES = 32,
        eDO_FACECAMERA = 64,
        eDO_WORLD_ACC = 128,
        eDO_IGNOREROT = 256,
        eDO_PHYSICS = 512,
        eDO_RGBA_INTERPOLANT = 1024,
        eDO_RGBA_VARIANCE = 2048,
        eDO_LOCATOR_INSTANCING = 4096,
        eDO_TRIGGER_INSTANCING = 8192,
        eDO_PREFORM = 16384,
        eDO_DISABLED = 32768,
        eDO_RIBBON = 65536,
        eDO_SCREENRENDER = 131072,
    };

    unsigned int mID;
    float mPauseTime;
    float mPauseTimeVariance;
    float mRepeatTime;
    float mRepeatTimeVariance;
    float mEmitterLifeBase;
    float mEmitterLifeVariance;
    unsigned int mEmitterLifeInfiniteFlag;
    unsigned int mFlags;
    unsigned int mLodGroup;
    unsigned int mRenderGroup;
    unsigned int mShape;
    unsigned int mCollisionType;
    float mBlendLast;
    int mBehaviourCount;
    cParticleBehaviour *mpBehaviours;
    cParticleBehaviour *mpBehaviourTemp;
    cParticleBehaviour *mpBehaviour;
    cParticleMaterial *mpMaterial;
    char *mpName;
    cLionEffectDefinition *mpDef;
    cParticleDescriptor *mpParent;
    cParticleDescriptor *mpChild;
    cParticleDescriptor *mpNext;

    void Init();

    void DeInit();

    void CloneInit(const cParticleDescriptor *, cParticleDescriptor *);

    // 0x831DE060: user-declared (out of line in ParticleDescriptor.obj; the generator dropped it as implicit,
    // dropped_copies.tsv).
    cParticleDescriptor &operator=(const cParticleDescriptor &);

    void Build();

    float GetDurationMax() const;

    float GetRadius() const;

    void Lerp(const cParticleDescriptor *, const cParticleDescriptor *, const float);

    cParticleBehaviour *BehaviourAdd();

    void BehaviourRemove(cParticleBehaviour *);

    void BehaviourMoveDown(cParticleBehaviour *);

    void BehaviourMoveUp(cParticleBehaviour *);

    cParticleBehaviour *GetpBehaviour(const unsigned int);

    cParticleDescriptor *DescriptorAdd();

    void DescriptorRemove(cParticleDescriptor *);

    void DescriptorMoveDown(cParticleDescriptor *);

    void DescriptorMoveUp(cParticleDescriptor *);

    cParticleMaterial *MaterialAdd();

    void MaterialRemove(cParticleMaterial *);

    void MaterialRemove();

    unsigned int IsChildOf(cParticleDescriptor *);

    static int GetGlobalBehaviourCount();
};

#endif // PARTICLEDESCRIPTOR_H
