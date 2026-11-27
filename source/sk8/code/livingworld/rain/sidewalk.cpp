// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::Sidewalk: the pedestrians walking on a road's sidewalk.
#include "sidewalk.h"

#include "road.h"
#include "livingworld/livingworldmanager.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/**
  \brief Constructs the empty sidewalk of a road.
  \param pRoad  The road.
*/
// 0x82B68D78
Sidewalk::Sidewalk(Road *pRoad)
    : mpRoad(pRoad)
{
}

// 0x82B72000
Sidewalk::~Sidewalk()
{
    Deinit();
}

// 0x82B5AE88
void Sidewalk::Init()
{
}

/// Asks every pedestrian registered on the sidewalk to be culled and empties the list.
// 0x82B70C20
void Sidewalk::Deinit()
{
    RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    {
        // The pedestrians are collected into a vector first, then culled (the vector is freed before the list
        // is cleared).
        eastl::vector<Pedestrian *> pedestrians;
        for (eastl::list<unsigned int>::iterator it = mPedestrianIndices.begin(); it != mPedestrianIndices.end(); ++it)
        {
            pedestrians.push_back(rainMan.GetPedestrian(*it));
        }

        for (eastl::vector<Pedestrian *>::iterator it = pedestrians.begin(); it != pedestrians.end(); ++it)
        {
            if (*it != NULL)
            {
                (*it)->RequestExplicitCull();
            }
        }
    }

    mPedestrianIndices.clear();
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
