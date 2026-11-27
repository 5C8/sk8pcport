// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cPresProp: the presentation entity of a living world prop.

#ifndef PRESENTATION_LIVINGWORLD_PROP_PRESPROP_H
#define PRESENTATION_LIVINGWORLD_PROP_PRESPROP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/livingworld/livingworldpresentity.h"

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace LivingWorld {

struct tLivingWorldReplayData;

} // namespace LivingWorld

/// Presentation entity of a living world prop (480 bytes, no members of its own): the constructor binds the living world
/// constants (BindConstants), UpdateFromReplayData does nothing, and the destructor releases the model attributes.
class cPresProp : public cLivingWorldPresEntity
{
public:
    cPresProp(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe);

    virtual ~cPresProp();

    virtual void UpdateFromReplayData(const LivingWorld::tLivingWorldReplayData &prevData, const LivingWorld::tLivingWorldReplayData &currentData, float percent);
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_PROP_PRESPROP_H
