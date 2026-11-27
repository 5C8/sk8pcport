// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionForceEffect and cParticleForce: the force part of a Lion effect.
/// The Lion library shipped without debug information and the Skate 1 PDB has neither type: the class
/// names come from the mangled names (LionForce.obj, LionForceManager.obj), the layouts from the code;
/// the header name and every member name are reconstructions (UNPROVEN).

#ifndef LIONFORCE_H
#define LIONFORCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/maths/vector.h"

/// One constant force of a force effect (28 bytes: cLionForceManager::EffectCreate allocates count * 28).
/// The text format sets only the vector ("VECTOR", cLionForceParser's token table); the other members are
/// copied by the (compiler-generated) assignment 0x831CFAA8 and read nowhere, so their names are guesses.
class cParticleForce
{
public:
    cVector mForce;
    unsigned int mUnused0;
    float mUnused1;
    unsigned int mUnused2;
};

/// Force part of an effect: an array of cParticleForce; while the effect is attached, a node of
/// cLionForceManager's list of active forces (20 bytes: EffectCreate's allocation).
class cLionForceEffect
{
public:
    unsigned int mUnused0;              ///< Cleared by Init, read nowhere.
    unsigned int mForceCount;
    cParticleForce *mpForces;
    unsigned int mUnused1;              ///< Cleared by Init, read nowhere.
    cLionForceEffect *mpNext;

    void Init();

    void DeInit();
};

#endif // LIONFORCE_H
