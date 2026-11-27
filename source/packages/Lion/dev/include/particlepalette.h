// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticlePalette: a colour table sampled over a particle's life.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "ext-include/common/colour.h"  // cColour8
#include "particlebehaviour.h"  // cParticleBehaviour

#ifndef PARTICLEPALETTE_H
#define PARTICLEPALETTE_H

#if defined _MSC_VER
    #pragma once
#endif

/// Colour table built from a behaviour, sampled by the fraction of a particle's life.
class cParticlePalette
{
public:
    unsigned int mColourCount;
    cColour8 *mpColours;

    void Init();

    void DeInit();

    cColour8 GetColour(const float) const;

    void Build(const cParticleBehaviour *);
};

#endif // PARTICLEPALETTE_H
