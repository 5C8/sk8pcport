// (c) Electronic Arts. All Rights Reserved.
/// \file ParticleManager.cpp
/// Sk8::Particle::cParticleManager: creates, updates and destroys the particle presentation
/// entities (Lion effect instances) of one particle controller.

#include "particlemanager.h"

#include "particlepresentity.h"
#include "lionrec/lionrecmanager.h"
#include "presentation/presentation.h"

#include <string.h>

namespace Sk8 {
namespace Particle {

/// Most particle entities one manager keeps (the capacity of mParticleEntityVector).
enum { kMaxParticleEntities = 64 };

/// Key of the "particleeffects" collection of the "rendering" attribute class (StringToKey("particleeffects")).
#define kParticleRenderingCollectionKey 0x492ACCE7FBC7CFDFull

typedef xcore::xfixed_vector<cParticlePresEntity *, kMaxParticleEntities, 33, 0, 0> tParticleEntityVector;

/// Empty entity list; the rendering settings are the "particleeffects" collection of the "rendering" attribute class.
// 0x82E42ED0
#line 11
cParticleManager::cParticleManager()
    : mSettings(kParticleRenderingCollectionKey, 0)
{
    mParticleEntityVector.clear();
}

/// Purge must have destroyed every entity before this runs.
// 0x82E42348
#line 15
cParticleManager::~cParticleManager()
{
    XCORE_ASSERT_MSG(mParticleEntityVector.empty(), "Call Purge() before deleting... ");
    mParticleEntityVector.clear();
}

/// Kills the Lion effect instance of every entity and deletes the entities.
// 0x82E3EA30
#line 20
void cParticleManager::Purge()
{
    for (tParticleEntityVector::iterator it = mParticleEntityVector.begin(), itEnd = mParticleEntityVector.end();
         it != itEnd; ++it)
    {
        DestroyParticleEntity(*it);
        delete *it;
        *it = NULL;
    }

    mParticleEntityVector.clear();
}

/**
  \brief Creates a particle entity playing a particle effect at a transform.
  \param particleKeyIndex  The particle effect.
  \param transform         Where the effect plays.
  \return                  The new entity, or NULL when the manager is full or the Lion effect
                           instance could not be created.
*/
// 0x82E44FF0
#line 33
cParticlePresEntity *cParticleManager::CreateParticleEntity(eParticleDef particleKeyIndex, rw::math::vpu::Matrix44Affine &transform)
{
    if (mParticleEntityVector.size() >= kMaxParticleEntities)
    {
        XCORE_PRINT("Particle", "Error: Maximum Limit of Particle Emitters is reached");
        return NULL;
    }
    cParticlePresEntity *pNewParticlePresEntity = new (kMemCategory_Particles, "cParticleManager::CreateParticleEntity", 0) cParticlePresEntity();
    XCORE_ASSERT_MSG(pNewParticlePresEntity != NULL, "Error: Can't create ParticlePresEntity, Maybe out of memory?");

    cParticleDefManager &particleDefManager = Presentation::Get()->GetParticlePresentation().GetParticleDefManager();
    LionRECManager &lionManager = Presentation::Get()->GetParticlePresentation().GetLionManager();
    pNewParticlePresEntity->SetLifeTime(particleDefManager.GetParticleLifeTime(particleKeyIndex));
    pNewParticlePresEntity->SetKeyIndex(particleKeyIndex);
    pNewParticlePresEntity->SetTransform(transform);
    pNewParticlePresEntity->CreateInLion(lionManager, particleDefManager.GetEffectDefinition(particleKeyIndex));
    if (pNewParticlePresEntity->GetLefInstance() != NULL)
    {
        mParticleEntityVector.push_back(pNewParticlePresEntity);
    }
    else
    {
        // Lion could not create the effect instance.
        delete pNewParticlePresEntity;
        pNewParticlePresEntity = NULL;
    }

    return pNewParticlePresEntity;
}

/**
  \brief Creates a particle entity playing a particle effect at a position (identity orientation).
  \param particleKeyIndex  The particle effect.
  \param position          Where the effect plays.
  \return                  The new entity, or NULL when the manager is full or the Lion effect
                           instance could not be created.
*/
// 0x82E45220
#line 60
cParticlePresEntity *cParticleManager::CreateParticleEntity(eParticleDef particleKeyIndex, rw::math::vpu::Vector3 position)
{
    if (mParticleEntityVector.size() >= kMaxParticleEntities)
    {
        XCORE_PRINT("Particle", "Error: Maximum Limit of Emitters is reached");
        return NULL;
    }
    cParticlePresEntity *pNewParticlePresEntity = new (kMemCategory_Particles, "cParticleManager::CreateParticleEntity", 0) cParticlePresEntity();
    XCORE_ASSERT_MSG(pNewParticlePresEntity != NULL, "Error: Can't create cParticlePresEntity, Maybe out of memory?");

    cParticleDefManager &particleDefManager = Presentation::Get()->GetParticlePresentation().GetParticleDefManager();
    LionRECManager &lionManager = Presentation::Get()->GetParticlePresentation().GetLionManager();

    pNewParticlePresEntity->SetLifeTime(particleDefManager.GetParticleLifeTime(particleKeyIndex));
    pNewParticlePresEntity->SetKeyIndex(particleKeyIndex);
    // Identity orientation at the position.
    rw::math::vpu::VecFloat one = rw::math::vpu::GetVecFloat_One();
    rw::math::vpu::Vector3 xAxis = rw::math::vpu::GetVector3_Zero();
    rw::math::vpu::Vector3 yAxis = rw::math::vpu::GetVector3_Zero();
    rw::math::vpu::Vector3 zAxis = rw::math::vpu::GetVector3_Zero();
    xAxis.SetX(one);
    yAxis.SetY(one);
    zAxis.SetZ(one);
    rw::math::vpu::Matrix44Affine transform(xAxis, yAxis, zAxis, position);
    pNewParticlePresEntity->SetTransform(transform);
    pNewParticlePresEntity->CreateInLion(lionManager, particleDefManager.GetEffectDefinition(particleKeyIndex));
    if (pNewParticlePresEntity->GetLefInstance() != NULL)
    {
        mParticleEntityVector.push_back(pNewParticlePresEntity);
    }
    else
    {
        // Lion could not create the effect instance.
        delete pNewParticlePresEntity;
        pNewParticlePresEntity = NULL;
    }

    return pNewParticlePresEntity;
}

/// Kills the Lion effect instance of an entity (the entity itself is not deleted).
// 0x82E3C0C8
#line 88
void cParticleManager::DestroyParticleEntity(cParticlePresEntity *pParticleEntity)
{
    pParticleEntity->DestroyFromLion(Presentation::Get()->GetParticlePresentation().GetLionManager());
}

/**
  \brief Updates the live entities and removes (and deletes) those whose life time ran out or whose
         Lion effect instance is gone.
  \param dT  Frame time.
*/
// 0x82E42FD8
#line 93
void cParticleManager::Update(float dT)
{
    LionRECManager &lionManager = Presentation::Get()->GetParticlePresentation().GetLionManager();
    for (tParticleEntityVector::iterator it = mParticleEntityVector.begin(); it != mParticleEntityVector.end(); )
    {
        cParticlePresEntity *pParticleEntity = *it;
        if (!pParticleEntity->IsAlive() || pParticleEntity->GetLefInstance() == NULL)
        {
            pParticleEntity->DestroyFromLion(lionManager);
            it = mParticleEntityVector.erase(it);
            delete pParticleEntity;
        }
        else
        {
            pParticleEntity->Update(lionManager, dT);
            ++it;
        }
    }
}

} // namespace Particle
} // namespace Sk8
