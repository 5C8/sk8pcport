// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::Sidewalk: a sidewalk of a RAIN road.

#ifndef LIVINGWORLD_RAIN_SIDEWALK_H
#define LIVINGWORLD_RAIN_SIDEWALK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/list.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

class Road;

/// Sidewalk of a RAIN road: keeps the indices of the pedestrians walking on it (RegisterPedestrian,
/// UnregisterPedestrian); Deinit goes through the pedestrians registered here.
class Sidewalk
{
    eastl::list<unsigned int,eastl::allocator> mPedestrianIndices;
    Road *mpRoad;

public:
    Sidewalk(Road *pRoad);

    virtual ~Sidewalk();

    void Init();

    void Deinit();

    void RegisterPedestrian(unsigned int pedestrianIndex);

    void UnregisterPedestrian(unsigned int pedestrianIndex);
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_SIDEWALK_H
