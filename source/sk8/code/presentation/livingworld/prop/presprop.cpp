// (c) Electronic Arts. All Rights Reserved.
/// \file presprop.cpp
/// Sk8::cPresProp: the presentation entity of a living world prop (a static model).

#include "presprop.h"

#include "presentation/livingworld/livingworldpresentationtypes.h"

namespace Sk8 {

/**
  \brief Creates the prop as a static entity and binds its shader constants.
*/
// 0x82E99B98
cPresProp::cPresProp(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe)
    : cLivingWorldPresEntity(entityID, modelAttribKey, recipe, eEntTypStatic)
{
    cLivingWorldPresEntity::BindConstants();
}

// 0x82E8DD48
cPresProp::~cPresProp()
{
}

/**
  \brief Props do not move: nothing to take from the replay data.
*/
// 0x82E8DDA0
void cPresProp::UpdateFromReplayData(const LivingWorld::tLivingWorldReplayData &prevData, const LivingWorld::tLivingWorldReplayData &currentData, float percent)
{
}

} // namespace Sk8
