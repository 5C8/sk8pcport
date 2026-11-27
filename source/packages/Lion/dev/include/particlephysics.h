// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticlePhysics: hands Lion particles to the game's physics (iParticlePhysics).
/// The Lion library shipped without debug information: this header was rebuilt from the binary
/// (mangled names of the functions; data members only where the code shows them).

#ifndef PARTICLEPHYSICS_H
#define PARTICLEPHYSICS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/gamestructs/ctime.h"  // cTime
#include "ext-include/maths/c/matrix_c.inl"  // cMatrix
class cParticleDescriptor;
class cParticleEmitter;
struct sParticleNucleus;

/// Physics the game can give Lion's particles (cLionFX::Init); no implementation in this binary. The
/// slots and their order are the ones cParticlePhysics calls (no symbols: names from cParticlePhysics's
/// forwarding members).
class iParticlePhysics
{
public:
    virtual void AllocateParticles(unsigned int, unsigned int) = 0;

    /// Returns the handle cParticleEmitter::mPhysicsHandle keeps.
    virtual unsigned int CreateEffect(cParticleDescriptor *, cParticleEmitter *) = 0;

    virtual void DestroyEffect(cParticleEmitter *) = 0;

    virtual void Emit(cMatrix *, const sParticleNucleus *, cParticleEmitter *) = 0;

    virtual cMatrix GetMatrix(cParticleEmitter *, unsigned int) = 0;
};

/// Singleton forwarding particle effects to the iParticlePhysics the game registers.
class cParticlePhysics
{
    static cParticlePhysics mSingleton;
    iParticlePhysics *mpPhysics;    ///< The game's physics, or NULL (at 4, after the vtable; from the code).

public:
    // 0x831D2708
    static cParticlePhysics *GetMe()
    {
        return &mSingleton;
    }

    // 0x831ED988 (map: inline, emitted in ParticlePhysics.obj)
    virtual ~cParticlePhysics()
    {
    }

    // 0x831ED9E0 (map: inline): leaves mpPhysics unset (AppInit sets it).
    cParticlePhysics()
    {
    }

    void AppInit(iParticlePhysics *);

    void AppDeInit();

    void GameInit();

    void GameDeInit();

    void Update(const cTime &, unsigned int);

    void AllocateParticles(unsigned int, unsigned int);

    void CreateEffect(cParticleDescriptor *, cParticleEmitter *);

    void DestroyEffect(cParticleEmitter *);

    void Emit(cMatrix *, const sParticleNucleus *, cParticleEmitter *);

    cMatrix GetMatrix(cParticleEmitter *, unsigned int);
};

#endif // PARTICLEPHYSICS_H
