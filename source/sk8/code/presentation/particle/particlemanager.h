// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Particle::cParticleManager: base of the particle managers, owns the live particle presentation entities.

#ifndef PRESENTATION_PARTICLE_PARTICLEMANAGER_H
#define PRESENTATION_PARTICLE_PARTICLEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_vector.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "generated/attribsys/classes/rendering.h"
#include "presentation/particle/particleenums.h"
#include "presentation/particle/particlepresentity.h"

namespace Sk8 {

class cParticlePresEntity;

namespace Particle {

/// Keeps up to 64 particle presentation entities (each wraps a LionREC effect instance): CreateParticleEntity adds
/// one at a position or transform, Update ticks the live ones and removes those whose lifetime ran out, Purge kills
/// them all (the destructor asserts that Purge was called). Base class of the skater and world particle managers.
class cParticleManager
{
protected:
    xcore::xfixed_vector<Sk8::cParticlePresEntity *,64,33,0,0> mParticleEntityVector;
    Attrib::Gen::rendering mSettings;

public:
    cParticleManager();

    virtual ~cParticleManager();

    virtual void Update(float dT);

    virtual void Purge();

protected:
    Sk8::cParticlePresEntity *CreateParticleEntity(eParticleDef particleKeyIndex, rw::math::vpu::Vector3 position);

    Sk8::cParticlePresEntity *CreateParticleEntity(eParticleDef particleKeyIndex, rw::math::vpu::Matrix44Affine &transform);

    void DestroyParticleEntity(Sk8::cParticlePresEntity *pParticleEntity);
};

} // namespace Particle
} // namespace Sk8

#endif // PRESENTATION_PARTICLE_PARTICLEMANAGER_H
