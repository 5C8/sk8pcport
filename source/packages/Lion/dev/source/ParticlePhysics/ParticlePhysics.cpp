// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticlePhysics: forwards Lion particle effects to the physics the game registers (iParticlePhysics);
/// without one, nothing happens.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters are reconstructions). ParticlePhysics.obj also emitted cParticlePhysics's inline constructor
/// and destructor.

#include "particlephysics.h"
#include "particleemitter.h"
#include "ext-include/maths/c/matrix_c.inl"

#include <stddef.h>

// The map puts the singleton in ParticlePhysics.obj (its destructor is registered with atexit).
cParticlePhysics cParticlePhysics::mSingleton;

/**
  \brief Sets the game's physics.
  \param apPhysics  The physics, or NULL.
*/
// 0x831ED9F0
void cParticlePhysics::AppInit(iParticlePhysics *apPhysics)
{
    mpPhysics = apPhysics;
}

// 0x831ED9F8
void cParticlePhysics::AppDeInit()
{
}

// 0x831EDA00
void cParticlePhysics::GameInit()
{
}

// 0x831EDA08
void cParticlePhysics::GameDeInit()
{
}

// 0x831EDA10
void cParticlePhysics::Update(const cTime &aTime, unsigned int aGroup)
{
}

/**
  \brief Lets the physics allocate its particles.
  \param aGroupCount     First count (forwarded).
  \param aParticleCount  Second count (forwarded).
*/
// 0x831EDA18
void cParticlePhysics::AllocateParticles(unsigned int aGroupCount, unsigned int aParticleCount)
{
    if (mpPhysics != NULL)
    {
        mpPhysics->AllocateParticles(aGroupCount, aParticleCount);
    }
}

/**
  \brief Creates the physics effect of an emitter and keeps its handle in the emitter.
  \param apDescriptor  The emitter's descriptor.
  \param apEmitter     The emitter.
*/
// 0x831EDA40
void cParticlePhysics::CreateEffect(cParticleDescriptor *apDescriptor, cParticleEmitter *apEmitter)
{
    if (mpPhysics != NULL)
    {
        apEmitter->mPhysicsHandle = mpPhysics->CreateEffect(apDescriptor, apEmitter);
    }
}

/**
  \brief Destroys the physics effect of an emitter.
  \param apEmitter  The emitter.
*/
// 0x831EDA90
void cParticlePhysics::DestroyEffect(cParticleEmitter *apEmitter)
{
    if (mpPhysics != NULL)
    {
        mpPhysics->DestroyEffect(apEmitter);
    }
}

/**
  \brief Hands a newly emitted particle to the physics.
  \param apMatrix    The particle's matrix.
  \param apNucleus   The particle.
  \param apEmitter   Its emitter.
*/
// 0x831EDAB8
void cParticlePhysics::Emit(cMatrix *apMatrix, const sParticleNucleus *apNucleus, cParticleEmitter *apEmitter)
{
    if (mpPhysics != NULL)
    {
        mpPhysics->Emit(apMatrix, apNucleus, apEmitter);
    }
}

/**
  \brief Matrix the physics gives a particle.
  \param apEmitter  The emitter.
  \param aIndex     The particle.
  \return           The matrix; unset without physics.
*/
// 0x831EDAE0
cMatrix cParticlePhysics::GetMatrix(cParticleEmitter *apEmitter, unsigned int aIndex)
{
    cMatrix matrix;

    if (mpPhysics != NULL)
    {
        matrix = mpPhysics->GetMatrix(apEmitter, aIndex);
    }

    return matrix;
}
