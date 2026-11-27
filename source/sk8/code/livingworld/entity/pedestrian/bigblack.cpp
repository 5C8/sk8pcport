// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BigBlack: the living world entity factory callback and the world collision setting of the "big_black"
/// pedestrian.
#include "bigblack.h"

namespace Sk8 {

/**
  \brief Constructs a BigBlack in pBlock (the living world entity factory's callback).
  \param pBlock     The memory for the pedestrian, or NULL.
  \param entityKey  The pedestrian's entity key.
  \param modelKey   The pedestrian's model key.
  \param info       The pedestrian's animation construction info.
  \return           The pedestrian, or NULL without memory.
*/
// 0x82B51360
ILivingEntity *BigBlack::Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info)
{
    return new (pBlock) BigBlack(entityKey, modelKey, *info);
}

/**
  \brief Adds the models to the world, always with world collisions.
  \param bAllowCollisionsWithWorld  Ignored.
*/
// 0x82B3D9E8
void BigBlack::AddModelsToWorld(bool bAllowCollisionsWithWorld)
{
    ILivingEntity::AddModelsToWorld(true);
}

} // namespace Sk8
