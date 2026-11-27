// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionFX: the Lion effects library's public interface (set-up, update, render, effect loading and
/// instances, locators, scalers, triggers, stats, fog and LOD settings), forwarding to the managers.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "lioneffect.h"  // cLionEffectDefinition, cLionEffectInstance
#include "lionfx.h"  // cLionFX
#include "packages/Lion/dev/include/lionfx.h"  // iLionPosEvaluator
#include "particlerandomseed.h"  // cParticleRandomSeed
class cParticleLocator;
class iLionTokeniserWriter;
struct sProfilerCounter;
#include "ext-include/gamestructs/ctime.h"
#include "lionconvert.h"
#include "lioneffectmanager.h"
#include "liongeomsystem.h"
#include "lionlightsystem.h"
#include "lionpostprosystem.h"
#include "lionproxy.h"
#include "lionsmallalloc.h"
#include "liontextparser.h"
#include "particlebucketmanager.h"
#include "particleemittermanager.h"
#include "particlelocatormanager.h"
#include "particlephysics.h"
#include "particlerender/particlerender.h"
#include "particlescalermanager.h"
#include "particlestatsmanager.h"
#include "particlesystem.h"
#include "particletriggermanager.h"
#include "lionparticleeffect.h"  // cLionParticleEffect (DefinitionGetRadius)
#include <string.h>

/// Most render groups cLionFX::Init sizes (its bucket count arrays are this long).
enum { kMaxRenderGroups = 8 };

/// Particles per bucket: the managers count buckets, the game passes particle counts.
enum { kParticlesPerBucket = 8 };

/// Text files from this version on are read directly; older ones are converted first.
#define LION_TEXT_VERSION_CURRENT 3.0f

/// Size of the small-block allocator's pages, and the largest block it serves.
enum
{
    kSmallAllocPageSize = 0x10000,
    kSmallAllocMaxBlock = 0x1000,
};

/// Whether Update/Render run (.data, set again by Init).
bool cLionFX::mEnabledFlag = true;

/**
  \brief Sets up the Lion library: the small-block allocator over a stats-counting wrapper of
         apAllocator, then every manager and plugin system.
  \param apAllocator            Allocator for everything Lion allocates.
  \param apRenderer             The game's particle renderer.
  \param apPhysics              The game's particle physics.
  \param aGroupCount            Number of render groups (at most kMaxRenderGroups).
  \param aEmitterCounts         Emitters per group.
  \param aStaticParticleCounts  Static particles per group.
  \param aDynParticleCounts     Dynamic particles per group.
*/
// 0x83A44410
void cLionFX::Init(EA::Allocator::ITaggedAllocator *apAllocator, iParticleRender *apRenderer, iParticlePhysics *apPhysics, const unsigned int aGroupCount, const unsigned int aEmitterCounts[], const unsigned int aStaticParticleCounts[], const unsigned int aDynParticleCounts[])
{
    unsigned int staticBucketCounts[kMaxRenderGroups];
    unsigned int dynBucketCounts[kMaxRenderGroups];
    for (unsigned int group = 0; group < aGroupCount; ++group)
    {
        staticBucketCounts[group] = (aStaticParticleCounts[group] + kParticlesPerBucket - 1) / kParticlesPerBucket;
        dynBucketCounts[group] = (aDynParticleCounts[group] + kParticlesPerBucket - 1) / kParticlesPerBucket;
    }

    EA::Allocator::ITaggedAllocator *allocator = cParticleStatsManager::GetMe()->WrapAllocator(apAllocator);
    LionSmallAlloc::Init(allocator, kSmallAllocPageSize, kSmallAllocMaxBlock);

    // The effect manager only takes the first group's emitter count.
    cLionEffectManager::GetMe()->AppInit(allocator, aEmitterCounts[0]);
    cLionTextParser::GetMe()->AppInit(allocator);
    cParticleSystem::GetMe()->AppInit(allocator, aGroupCount, aEmitterCounts, staticBucketCounts, dynBucketCounts);
    cParticleRender::GetMe()->AppInit(allocator, apRenderer);
    cParticlePhysics::GetMe()->AppInit(apPhysics);
    cParticleSystem::GetMe()->GameInit();
    cParticleRender::GetMe()->GameInit();
    cLionGeomSystem::GetMe()->AppInit(allocator);
    cLionPostProSystem::GetMe()->AppInit(allocator, aGroupCount);
    cLionLightSystem::GetMe()->AppInit(allocator);
    LIONPROXY::AppInit();
    mEnabledFlag = true;
}

/**
  \brief Shuts the library down in the reverse order of Init.
*/
// 0x83A44578
void cLionFX::DeInit()
{
    cLionLightSystem::GetMe()->AppDeInit();
    cLionGeomSystem::GetMe()->AppDeInit();
    cLionPostProSystem::GetMe()->AppDeInit();
    cParticleRender::GetMe()->GameDeInit();
    cParticleSystem::GetMe()->GameDeInit();
    cParticleRender::GetMe()->AppDeInit();
    cParticleSystem::GetMe()->AppDeInit();
    cLionTextParser::GetMe()->AppDeInit();
    cLionEffectManager::GetMe()->AppDeInit();
    LIONPROXY::AppDeInit();
    LionSmallAlloc::DeInit();
}

/**
  \brief Updates the particles of a render group.
  \param aTime   Current time.
  \param aGroup  Render group.
*/
// 0x83A44618
void cLionFX::Update(const cTime &aTime, const unsigned int aGroup)
{
    if (mEnabledFlag)
    {
        cParticleRender::GetMe()->Update(aTime, aGroup);
    }
}

/**
  \brief Updates the geometry, post-processing and light effects of a render group.
  \param aTime   Current time.
  \param aGroup  Render group.
*/
// 0x83A44648
void cLionFX::UpdateAux(const cTime &aTime, const unsigned int aGroup)
{
    if (mEnabledFlag)
    {
        cLionGeomSystem::GetMe()->Update(aTime, aGroup);
        cLionPostProSystem::GetMe()->Update(aTime, aGroup);
        cLionLightSystem::GetMe()->Update(aTime, aGroup);
    }
}

/**
  \brief Renders the particles of a render group.
  \param aTime    Current time.
  \param aGroup   Render group.
  \param aParam1  Unused here (passed on by RenderAux).
  \param aParam2  Unused here (passed on by RenderAux).
*/
// 0x83A446C8
void cLionFX::Render(const cTime &aTime, const unsigned int aGroup, const unsigned int aParam1, const unsigned int aParam2)
{
    if (mEnabledFlag)
    {
        cParticleRender::GetMe()->Render(aTime, aGroup);
    }
}

/**
  \brief Renders the geometry, post-processing and light effects of a render group.
  \param aTime    Current time.
  \param aGroup   Render group (passed last to the systems).
  \param aParam1  Passed through to the systems.
  \param aParam2  Passed through to the systems.
*/
// 0x83A446F8
void cLionFX::RenderAux(const cTime &aTime, const unsigned int aGroup, const unsigned int aParam1, const unsigned int aParam2)
{
    if (mEnabledFlag)
    {
        cLionGeomSystem::GetMe()->Render(aTime, aParam1, aParam2, aGroup);
        cLionPostProSystem::GetMe()->Render(aTime, aParam1, aParam2, aGroup);
        cLionLightSystem::GetMe()->Render(aTime, aParam1, aParam2, aGroup);
    }
}

/**
  \brief Flushes the particle buckets and emitters.
*/
// 0x83A44778
void cLionFX::Flush()
{
    cParticleBucketManager::GetMe()->Flush();
    cParticleEmitterManager::GetMe()->Flush();
}

/**
  \brief Registers a named locator (a matrix effects follow).
  \param apName  Locator name.
  \return        The locator.
*/
// 0x83A447B0
cParticleLocator *cLionFX::LocatorRegister(const char *apName)
{
    return cParticleLocatorManager::GetMe()->RegisterLocator(apName);
}

/**
  \brief Releases a locator (NULL is ignored).
  \param apLocator  The locator.
*/
// 0x83A447C0
void cLionFX::LocatorUnRegister(cParticleLocator *apLocator)
{
    if (apLocator != NULL)
    {
        cParticleLocatorManager::GetMe()->UnRegisterLocator(apLocator);
    }
}

/**
  \brief Moves a locator (NULL is ignored).
  \param apLocator  The locator.
  \param aMatrix    Its new matrix.
  \param aTime      Current time.
*/
// 0x83A447E0
void cLionFX::LocatorUpdate(cParticleLocator *apLocator, const cMatrix &aMatrix, const cTime &aTime)
{
    if (apLocator != NULL)
    {
        apLocator->Update(aMatrix, aTime);
    }
}

/**
  \brief Registers a named scaler.
  \param apName  Scaler name.
  \return        The scaler.
*/
// 0x83A447F0
cParticleScaler *cLionFX::ScalerRegister(const char *apName)
{
    return cParticleScalerManager::GetMe()->RegisterScaler(apName);
}

/**
  \brief Releases a scaler.
  \param apScaler  The scaler.
*/
// 0x83A44800
void cLionFX::ScalerUnRegister(cParticleScaler *apScaler)
{
    cParticleScalerManager::GetMe()->UnRegisterScaler(apScaler);
}

/**
  \brief Sets a scaler's value (NULL is ignored).
  \param apScaler  The scaler.
  \param aScale    New value.
  \param aTime     Current time.
*/
// 0x83A44810
void cLionFX::ScalerUpdate(cParticleScaler *apScaler, const float aScale, const cTime &aTime)
{
    if (apScaler != NULL)
    {
        apScaler->Update(aScale, aTime);
    }
}

/**
  \brief Registers a named trigger.
  \param apName  Trigger name.
  \return        The trigger.
*/
// 0x83A44820
cParticleTrigger *cLionFX::TriggerRegister(const char *apName)
{
    return cParticleTriggerManager::GetMe()->RegisterTrigger(apName);
}

/**
  \brief Releases a trigger.
  \param apTrigger  The trigger.
*/
// 0x83A44830
void cLionFX::TriggerUnRegister(cParticleTrigger *apTrigger)
{
    cParticleTriggerManager::GetMe()->UnRegisterTrigger(apTrigger);
}

/**
  \brief Sets a trigger's value (NULL is ignored).
  \param apTrigger  The trigger.
  \param aValue     New value; 0 switches it off.
  \param aTime      Current time.
*/
// 0x83A44840
void cLionFX::TriggerUpdate(cParticleTrigger *apTrigger, const unsigned int aValue, const cTime &aTime)
{
    if (apTrigger != NULL)
    {
        apTrigger->Update(aValue, aTime);
    }
}

/**
  \brief Position evaluators are not supported: does nothing.
*/
// 0x83A448A0
void cLionFX::PosEvaluatorAttach(cLionEffectInstance *apInstance, iLionPosEvaluator *apEvaluator)
{
}

/**
  \brief Position evaluators are not supported: does nothing.
*/
// 0x83A448A8
void cLionFX::PosEvaluatorDetach(cLionEffectInstance *apInstance)
{
}

/**
  \brief Loads an effect definition from its text; text older than version 3 is converted first.
  \param apText  The effect file's text.
  \param aSize   Its size in bytes.
  \return        The effect definition.
*/
// 0x83A448B0
cLionEffectDefinition *cLionFX::TextLoad(const char *apText, const unsigned int aSize)
{
    cLionTextParser *parser = cLionTextParser::GetMe();
    if (parser->GetVersion(apText, aSize) < LION_TEXT_VERSION_CURRENT)
    {
        cLionConvert *converter = cLionConvert::GetMe();
        char *convertedText = converter->TextConvert(apText, aSize);
        cLionEffectDefinition *definition = parser->TextLoad(convertedText, strlen(convertedText));
        converter->TextFree(convertedText);
        return definition;
    }
    return parser->TextLoad(apText, aSize);
}

/**
  \brief Unloads an effect definition.
  \param apDefinition  The definition.
*/
// 0x83A44968
void cLionFX::UnLoad(cLionEffectDefinition *apDefinition)
{
    cLionTextParser::GetMe()->UnLoad(apDefinition);
}

/**
  \brief Writes an effect definition as text.
  \param apDefinition  The definition.
  \param apWriter      Receives the text.
*/
// 0x83A44978
void cLionFX::TextSave(cLionEffectDefinition *apDefinition, iLionTokeniserWriter *apWriter)
{
    cLionTextParser::GetMe()->TextSave(apDefinition, apWriter);
}

/**
  \brief Starts an instance of an effect definition.
  \param apDefinition  The definition.
  \param apLocator     Locator it follows.
  \param apScaler      Scaler it uses.
  \param apTrigger     Trigger it uses.
  \param aWorldIndex   World (render group) index.
  \return              The instance.
*/
// 0x83A44990
cLionEffectInstance *cLionFX::EffectCreate(cLionEffectDefinition *apDefinition, cParticleLocator *apLocator, cParticleScaler *apScaler, cParticleTrigger *apTrigger, const unsigned int aWorldIndex)
{
    return cLionEffectManager::GetMe()->EffectCreate(apDefinition, apLocator, apScaler, apTrigger, aWorldIndex);
}

/**
  \brief Destroys an effect instance.
  \param apInstance  The instance.
*/
// 0x83A449B8
void cLionFX::EffectDestroy(cLionEffectInstance *apInstance)
{
    cLionEffectManager::GetMe()->EffectDestroy(apInstance);
}

/**
  \brief Sets how many locators an instance binds.
  \param apInstance  The instance.
  \param aCount      Number of locators.
*/
// 0x83A449C8
void cLionFX::EffectSetLocatorCount(cLionEffectInstance *apInstance, const unsigned int aCount)
{
    apInstance->GetpBindings()->SetLocatorCount(aCount);
}

/**
  \brief Binds one of an instance's locators.
  \param apInstance  The instance.
  \param aIndex      Locator slot.
  \param apLocator   The locator.
*/
// 0x83A449D0
void cLionFX::EffectBindLocator(cLionEffectInstance *apInstance, const unsigned int aIndex, cParticleLocator *apLocator)
{
    apInstance->GetpBindings()->SetpLocator(aIndex, apLocator);
}

/**
  \brief Sets an instance's world index (NULL is ignored).
  \param apInstance   The instance.
  \param aWorldIndex  World (render group) index.
*/
// 0x83A449E0
void cLionFX::EffectSetWorldIndex(cLionEffectInstance *apInstance, const unsigned int aWorldIndex)
{
    if (apInstance != NULL)
    {
        apInstance->GetpBindings()->SetWorldIndex(aWorldIndex);
    }
}

/**
  \brief The base seed of the particles' random numbers.
*/
// 0x83A449F0
unsigned int cLionFX::GetRandomSeed()
{
    return cParticleRandomSeed::GetBaseSeed();
}

/**
  \brief Sets the base seed of the particles' random numbers.
  \param aSeed  The seed.
*/
// 0x83A44A00
void cLionFX::SetRandomSeed(const unsigned int aSeed)
{
    cParticleRandomSeed::SetBaseSeed(aSeed);
}

// 0x83A44A10
void cLionFX::StatsEnable()
{
    cParticleStatsManager::GetMe()->Enable();
}

// 0x83A44A20
void cLionFX::StatsDisable()
{
    cParticleStatsManager::GetMe()->Disable();
}

// 0x83A44A30
void cLionFX::StatsReset()
{
    cParticleStatsManager::GetMe()->Reset();
}

/**
  \brief One stat counter.
  \param aStat   Stat (cParticleStatsManager::eSTAT_*).
  \param aGroup  Stat group.
  \return        The counter.
*/
// 0x83A44A40
sProfilerCounter &cLionFX::GetStat(const unsigned int aStat, const unsigned int aGroup)
{
    return cParticleStatsManager::GetMe()->GetStat(aStat, aGroup);
}

/**
  \brief The longest duration of an effect definition's parts.
  \param apDefinition  The definition, or NULL (0).
*/
// 0x83A44A70
float cLionFX::DefinitionGetDuration(cLionEffectDefinition *apDefinition)
{
    float duration = 0.0f;
    if (apDefinition != NULL)
    {
        duration = apDefinition->GetDurationMax();
    }
    return duration;
}

/**
  \brief The radius of an effect definition's particle effect.
  \param apDefinition  The definition, or NULL (0; also 0 without a particle effect).
*/
// 0x83A44A88
float cLionFX::DefinitionGetRadius(cLionEffectDefinition *apDefinition)
{
    float radius = 0.0f;
    if (apDefinition != NULL && apDefinition->mpParticles != NULL)
    {
        radius = apDefinition->mpParticles->GetRadius();
    }
    return radius;
}

/**
  \brief Sets a LOD group's distance.
  \param aGroup     LOD group (at most cParticleRender::eLODGROUP_LIMIT).
  \param aDistance  Its distance.
*/
// 0x83A44AB0
void cLionFX::SetLodDistance(const unsigned int aGroup, const float aDistance)
{
    cParticleRender::GetMe()->SetLodDistance(aGroup, aDistance);
}

// 0x83A44AD0
void cLionFX::FogEnable()
{
    cParticleRender::GetMe()->FogEnable();
}

// 0x83A44AE8
void cLionFX::FogDisable()
{
    cParticleRender::GetMe()->FogDisable();
}

// 0x83A44B00
void cLionFX::FogSetNearPlane(const float aNear)
{
    cParticleRender::GetMe()->FogSetNear(aNear);
}

// 0x83A44B18
void cLionFX::FogSetFarPlane(const float aFar)
{
    cParticleRender::GetMe()->FogSetFar(aFar);
}

/**
  \brief Clones an effect definition.
  \param apDefinition  The definition.
  \return              The clone (free it with DefinitionCloneDestroy).
*/
// 0x83A44B30
cLionEffectDefinition *cLionFX::DefinitionCloneCreate(cLionEffectDefinition *apDefinition)
{
    return cLionEffectManager::GetMe()->EffectDefinitionClone(apDefinition);
}

/**
  \brief Destroys a clone made by DefinitionCloneCreate (unloaded like a loaded definition).
  \param apDefinition  The clone.
*/
// 0x83A44B40
void cLionFX::DefinitionCloneDestroy(cLionEffectDefinition *apDefinition)
{
    cLionTextParser::GetMe()->UnLoad(apDefinition);
}
