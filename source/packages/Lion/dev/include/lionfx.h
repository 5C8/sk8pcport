// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionFX: the static interface of the Lion effects library.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "lioneffect.h"  // cLionEffectDefinition, cLionEffectInstance
class cMatrix;
class cParticleLocator;
class cParticleScaler;
class cParticleTrigger;
class cVector;
class iLionTokeniserWriter;
class iParticlePhysics;
class iParticleRender;
struct sProfilerCounter;

#ifndef LIONFX_H
#define LIONFX_H

#if defined _MSC_VER
    #pragma once
#endif

/// Lion particle system types.
class iLionPosEvaluator
{
public:
    virtual ~iLionPosEvaluator();

    virtual void Evaluate(cVector &, const cVector &, const cVector &, const float, const float) = 0;

    iLionPosEvaluator();
};

/// Static front end of the Lion library: initialisation, update, render, locators, effects and stats.
class cLionFX
{
    static bool mEnabledFlag;

public:
    cLionFX();

    ~cLionFX();

    static void Init(EA::Allocator::ITaggedAllocator *, iParticleRender *, iParticlePhysics *, const unsigned int, const unsigned int[], const unsigned int[], const unsigned int[]);

    static void DeInit();

    static void Update(const cTime &, const unsigned int);

    static void UpdateAux(const cTime &, const unsigned int);

    static void Render(const cTime &, const unsigned int, const unsigned int, const unsigned int);

    static void RenderAux(const cTime &, const unsigned int, const unsigned int, const unsigned int);

    static void Flush();

    static void Enable();

    static void Disable();

    static cParticleLocator *LocatorRegister(const char *);

    static void LocatorUnRegister(cParticleLocator *);

    static void LocatorUpdate(cParticleLocator *, const cMatrix &, const cTime &);

    static cParticleScaler *ScalerRegister(const char *);

    static void ScalerUnRegister(cParticleScaler *);

    static void ScalerUpdate(cParticleScaler *, const float, const cTime &);

    static cParticleTrigger *TriggerRegister(const char *);

    static void TriggerUnRegister(cParticleTrigger *);

    static void TriggerUpdate(cParticleTrigger *, const unsigned int, const cTime &);

    static void PosEvaluatorAttach(cLionEffectInstance *, iLionPosEvaluator *);

    static void PosEvaluatorDetach(cLionEffectInstance *);

    static cLionEffectDefinition *TextLoad(const char *, const unsigned int);

    static void TextSave(cLionEffectDefinition *, iLionTokeniserWriter *);

    static void UnLoad(cLionEffectDefinition *);

    static cLionEffectDefinition *DefinitionCloneCreate(cLionEffectDefinition *);

    static void DefinitionCloneDestroy(cLionEffectDefinition *);

    static cLionEffectInstance *EffectCreate(cLionEffectDefinition *, cParticleLocator *, cParticleScaler *, cParticleTrigger *, const unsigned int);

    static void EffectDestroy(cLionEffectInstance *);

    static void EffectSetWorldIndex(cLionEffectInstance *, const unsigned int);

    static void EffectSetLocatorCount(cLionEffectInstance *, const unsigned int);

    static void EffectBindLocator(cLionEffectInstance *, const unsigned int, cParticleLocator *);

    static float DefinitionGetDuration(cLionEffectDefinition *);

    static float DefinitionGetRadius(cLionEffectDefinition *);

    static void SetLodDistance(const unsigned int, const float);

    static void FogEnable();

    static void FogDisable();

    static void FogSetNearPlane(const float);

    static void FogSetFarPlane(const float);

    static unsigned int GetRandomSeed();

    static void SetRandomSeed(const unsigned int);

    static void StatsEnable();

    static void StatsDisable();

    static void StatsReset();

    static sProfilerCounter &GetStat(const unsigned int, const unsigned int);
};

#endif // LIONFX_H
