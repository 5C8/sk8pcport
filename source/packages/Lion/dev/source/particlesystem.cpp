// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleSystem: brings the Lion particle managers up and down and updates them each frame.

#include "particlesystem.h"

#include "lionchunkmanager.h"
#include "lionconvert.h"
#include "lionforcemanager.h"
#include "lionforceparser.h"
#include "lionparticleeffectmanager.h"
#include "lionparticleparser.h"
#include "particlebucketmanager.h"
#include "particleemittermanager.h"
#include "particlelocatormanager.h"
#include "particlescalermanager.h"
#include "particlestatsmanager.h"
#include "particletriggermanager.h"
#include "particlewaveform.h"

// cParticleSystem's singleton (map: entity_lib.obj, which includes this file). The map puts the other
// managers' singletons in their own Lion objs: each moves to its .cpp when that file is written (done:
// cParticleStatsManager, cParticleEmitterManager, cParticleBucketManager,
// cParticleLocatorManager, cParticleTriggerManager, cParticleScalerManager, cLionForceManager,
// cLionForceParser, cLionParticleEffectManager, cParticleWaveFormTable, cLionConvert, cLionChunkManager,
// cLionParticleParser).
cParticleSystem cParticleSystem::mSingleton;

// 0x82A3CAE8
/**
  \brief Initialises every Lion particle manager for the application's lifetime.
  \param apAllocator         Allocator the managers take their pools from.
  \param aGroupCount         Number of particle groups.
  \param aEmitterCount       Emitters per group (aGroupCount entries).
  \param aStaticBucketCount  Static buckets per group (aGroupCount entries).
  \param aDynBucketCount     Dynamic buckets per group (aGroupCount entries).
*/
void cParticleSystem::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aGroupCount, const unsigned int *const aEmitterCount, const unsigned int *const aStaticBucketCount, const unsigned int *const aDynBucketCount)
{
    unsigned int emitterTotal = 0;
    for (unsigned int group = 0; aGroupCount > group; ++group)
        emitterTotal += aEmitterCount[group];

    cParticleBucketManager::GetMe()->AppInit(apAllocator, aGroupCount, aStaticBucketCount, aDynBucketCount);
    cParticleEmitterManager::GetMe()->AppInit(apAllocator, aGroupCount, aEmitterCount);

    // Locators, scalers, triggers and particle effects are pooled at two per emitter.
    const unsigned int poolSize = emitterTotal * 2;
    cParticleLocatorManager::GetMe()->AppInit(apAllocator, poolSize);
    cParticleScalerManager::GetMe()->AppInit(apAllocator, poolSize);
    cParticleStatsManager::GetMe()->AppInit(aGroupCount);
    cParticleTriggerManager::GetMe()->AppInit(apAllocator, poolSize);
    cParticleWaveFormTable::GetMe()->Init();
    cLionChunkManager::GetMe()->AppInit(apAllocator);
    cLionConvert::GetMe()->AppInit(apAllocator);
    cLionForceManager::GetMe()->AppInit(apAllocator);
    cLionForceParser::GetMe()->AppInit(apAllocator);
    cLionParticleEffectManager::GetMe()->AppInit(apAllocator, poolSize);
    cLionParticleParser::GetMe()->AppInit(apAllocator);
}

// 0x82A3CC78
/**
  \brief Shuts down every Lion particle manager AppInit set up.
*/
void cParticleSystem::AppDeInit()
{
    cParticleBucketManager::GetMe()->AppDeInit();
    cParticleEmitterManager::GetMe()->AppDeInit();
    cParticleLocatorManager::GetMe()->AppDeInit();
    cParticleScalerManager::GetMe()->AppDeInit();
    cParticleStatsManager::GetMe()->AppDeInit();
    cParticleTriggerManager::GetMe()->AppDeInit();
    cLionChunkManager::GetMe()->AppDeInit();
    cLionConvert::GetMe()->AppDeInit();
    cLionForceManager::GetMe()->AppDeInit();
    cLionForceParser::GetMe()->AppDeInit();
    cLionParticleEffectManager::GetMe()->AppDeInit();
    cLionParticleParser::GetMe()->AppDeInit();
}

// 0x82A3CD50
/**
  \brief Resets the per-game state of the bucket, emitter, locator, stats and trigger managers.
*/
void cParticleSystem::GameInit()
{
    cParticleBucketManager::GetMe()->GameInit();
    cParticleEmitterManager::GetMe()->GameInit();
    cParticleLocatorManager::GetMe()->GameInit();
    cParticleStatsManager::GetMe()->GameInit();
    cParticleTriggerManager::GetMe()->GameInit();
}

// 0x82A3CDC0
/**
  \brief Releases the per-game state of the managers GameInit set up.
*/
void cParticleSystem::GameDeInit()
{
    cParticleBucketManager::GetMe()->GameDeInit();
    cParticleEmitterManager::GetMe()->GameDeInit();
    cParticleLocatorManager::GetMe()->GameDeInit();
    cParticleStatsManager::GetMe()->GameDeInit();
    cParticleTriggerManager::GetMe()->GameDeInit();
}

// 0x82A3CE30
/**
  \brief Advances the particle system by one frame.
  \param aTime        Current time; the locators read it back through cParticleLocatorManager.
  \param aWorldIndex  Index of the world being updated.
*/
void cParticleSystem::Update(const cTime &aTime, const unsigned int aWorldIndex)
{
    cParticleLocatorManager::GetMe()->Update(aTime);
    cParticleEmitterManager::GetMe()->Update(aTime, aWorldIndex);
    cParticleStatsManager::GetMe()->Update(aWorldIndex);
}
