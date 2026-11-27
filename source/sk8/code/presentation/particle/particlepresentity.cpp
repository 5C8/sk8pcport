// (c) Electronic Arts. All Rights Reserved.
/// \file particlepresentity.cpp
/// Sk8::cParticlePresEntity: one particle effect of the presentation, a Lion effect instance
/// placed at a transform with a lifetime.

#include "particlepresentity.h"

#include "lionrec/lionrecmanager.h"
#include "presentation/presentation.h"

namespace Sk8 {

/// An effect at the origin with no Lion instance, no lifetime and no particle definition yet.
// 0x82E3BBC8
#line 16
cParticlePresEntity::cParticlePresEntity()
    : mTransform(rw::math::vpu::GetVector3_XAxis(), rw::math::vpu::GetVector3_YAxis(), rw::math::vpu::GetVector3_ZAxis(), rw::math::vpu::GetVector3_Zero())
    , mGUID(0)
    , mEmissionBase(RW_MATH_VPU_CreateVectorFromScalar_R(0.0f))
    , mLefInstance(NULL)
{
    mLifeTime = 0.0f;
    mTimerEnable = true;
    mMaxLifeTime = 0.0f;
    mParticleKeyIndex = Particle::kParticleDef_Count;
    mMaxDistanceSquared = 0.0f;
}

/// Kills the Lion effect instance, if any.
// 0x82E3BCB0
#line 31
cParticlePresEntity::~cParticlePresEntity()
{
    if (mLefInstance != NULL)
    {
        Presentation::Get()->GetParticlePresentation().GetLionManager().KillEffectInstance(mLefInstance);
    }
}

/**
  \brief Counts the lifetime down (when the timer is enabled) and moves the Lion effect instance
         to the transform and emission base.
  \param lionManager  The Lion effects manager.
  \param dT           Frame time.
*/
// 0x82E3BCE8
#line 39
void cParticlePresEntity::Update(LionRECManager &lionManager, float dT)
{
    if (mTimerEnable)
    {
        mLifeTime -= dT;
    }

    lionManager.SetEffectInstancePosOri(mLefInstance, rw::math::vpu::Matrix44(mTransform));
    lionManager.SetEffectInstanceEmissionBase(mLefInstance, mEmissionBase);
}

/**
  \brief Kills the Lion effect instance, if any, and forgets it.
  \param lionManager  The Lion effects manager.
*/
// 0x82E3BDE8
#line 48
void cParticlePresEntity::DestroyFromLion(LionRECManager &lionManager)
{
    if (mLefInstance != NULL)
        lionManager.KillEffectInstance(mLefInstance);
    mLefInstance = NULL;
}

/**
  \brief Creates the Lion effect instance at the transform.
  \param lionManager  The Lion effects manager.
  \param effectdef    Lion effect definition index (cParticleDefManager::GetEffectDefinition).
*/
// 0x82E3BE40
#line 54
void cParticlePresEntity::CreateInLion(LionRECManager &lionManager, int effectdef)
{
    mLefInstance = lionManager.CreateEffectInstance(effectdef, rw::math::vpu::Matrix44(mTransform));
}

} // namespace Sk8
