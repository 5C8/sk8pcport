// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionEffectDefinition: a Lion effect: its particle, post-processing, geometry, light and force parts.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters are reconstructions).

#include "lioneffect.h"
#include "lionforcemanager.h"
#include "liongeomeffectmanager.h"
#include "lionlighteffectmanager.h"
#include "lionparticleeffect.h"
#include "lionparticleeffectmanager.h"
#include "lionpostproeffectmanager.h"
#include "ext-include/common/elfhash.h"

#include <stddef.h>

/**
  \brief Starts an empty definition.
  \param apName  The effect's name (only its hash is kept).
*/
// 0x831E7FF0
void cLionEffectDefinition::Init(const char *apName)
{
    mNameHash = ELFHASH::BuildHash(apName, 0);
    mpParticles = NULL;
    mpPostPro = NULL;
    mpForces = NULL;
    mpGeom = NULL;
    mpLights = NULL;
    mpBindings = NULL;
    mpNext = NULL;
}

/**
  \brief Detaches each part from its manager and destroys it.
*/
// 0x831E8048
void cLionEffectDefinition::DeInit()
{
    if (mpParticles != NULL)
    {
        cLionParticleEffectManager::GetMe()->DefinitionRemove(this);
        cLionParticleEffectManager::GetMe()->EffectDestroy(mpParticles);
        mpParticles = NULL;
    }

    if (mpPostPro != NULL)
    {
        cLionPostProEffectManager::GetMe()->DefinitionRemove(this);
        cLionPostProEffectManager::GetMe()->EffectDestroy(mpPostPro);
        mpPostPro = NULL;
    }

    if (mpGeom != NULL)
    {
        cLionGeomEffectManager::GetMe()->DefinitionRemove(this);
        cLionGeomEffectManager::GetMe()->EffectDestroy(mpGeom);
        mpGeom = NULL;
    }

    if (mpLights != NULL)
    {
        cLionLightEffectManager::GetMe()->DefinitionRemove(this);
        cLionLightEffectManager::GetMe()->EffectDestroy(mpLights);
        // Binary bug, kept: clears mpGeom, not mpLights.
        mpGeom = NULL;
    }

    if (mpForces != NULL)
    {
        cLionForceManager::GetMe()->DefinitionRemove(this);
        cLionForceManager::GetMe()->EffectDestroy(mpForces);
        mpForces = NULL;
    }
}

/**
  \brief Longest duration of the effect: that of its particle part.
  \return  The particle part's duration, 0 without one.
*/
// 0x831E8158
float cLionEffectDefinition::GetDurationMax() const
{
    float duration = 0.0f;

    if (mpParticles != NULL)
    {
        duration = mpParticles->GetDurationMax();
    }

    return duration;
}
