// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleRandomSeed: the global base seed new particle seeds are taken from.
/// The Lion library shipped without debug information: this file was rebuilt from the binary.

#include "particlerandomseed.h"

/// Step of the base seed between two new seeds.
#define PARTICLE_BASE_SEED_STEP 42

// The map puts the base seed in ParticleRandomSeed.obj (initial value from the binary's data).
unsigned int cParticleRandomSeed::mBaseSeed = 0x12345678;

/**
  \brief Starts the seed from the next base seed.
*/
// 0x831F4F68
void cParticleRandomSeed::Init()
{
    mBaseSeed += PARTICLE_BASE_SEED_STEP;
    mSeed = mBaseSeed;
}
