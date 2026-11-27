// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::SimSide_ParticleEmitter: the simulation-side stand-in of a world particle emitter.

#include "simside_particleemitter.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"

namespace Sk8 {

// 0x82B8F9B0
SimSide_ParticleEmitter::SimSide_ParticleEmitter(unsigned __int64 entityKey)
    : WaypointGroup(entityKey)
{
}

// 0x82B8FA88
SimSide_ParticleEmitter::~SimSide_ParticleEmitter()
{
}

/**
  \brief Constructs a SimSide_ParticleEmitter in pBlock (the living world entity factory's callback).
  \param pBlock  The memory for the prop, or NULL.
  \param key     The prop's entity key.
  \param info    Not used.
  \return        The prop, or NULL without memory.
*/
// 0x82B8FAD8
ILivingEntity *SimSide_ParticleEmitter::Create(char *pBlock, unsigned __int64 key, const tPedestrianAnimConstructInfo *info)
{
    return new (pBlock) SimSide_ParticleEmitter(key);
}

} // namespace Sk8
