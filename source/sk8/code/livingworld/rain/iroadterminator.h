// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::IRoadTerminator: interface of the end of a RAIN road.

#ifndef LIVINGWORLD_RAIN_IROADTERMINATOR_H
#define LIVINGWORLD_RAIN_IROADTERMINATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "superroad.h"
#include "entity/iactiongraph.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// Interface of what ends a RAIN road, a crosswalk or another road (eIRoadTerminatorType).
class IRoadTerminator
{
public:
    virtual ~IRoadTerminator();

    virtual eIRoadTerminatorType GetRoadTerminatorType() = 0;

    virtual bool IsValid() = 0;
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_IROADTERMINATOR_H
