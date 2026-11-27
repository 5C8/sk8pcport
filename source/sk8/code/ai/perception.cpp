// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Perception: what an AI entity last heard and saw; SensorParams: its default sensor ranges.

#include "perception.h"

#include "entity/Entity.h"
#include "rw/math/fpu/constants.h"

namespace Sk8 {
namespace AI {

/**
    \brief Default sensor ranges: sight and hearing 100 m, a 90 degree field of view, touch 1 m,
           smell 5 m.
*/
// 0x827EC9C8
#line 18
SensorParams::SensorParams()
: sightRange(100.0f)
, sightFieldOfView(rw::math::fpu::HALF_PI)
, hearingRange(100.0f)
, touchRange(1.0f)
, smellRange(5.0f)
{
}

/**
    \brief Creates the perception of an entity, with nothing heard or seen yet.
    \param pEntity  The entity that owns the perception (its UCOM object).
*/
// 0x827FE038
#line 33
Perception::Perception(Sk8::Entity *pEntity)
: IPerception(pEntity)
, mpEntity(pEntity)
{
}

// 0x827FE250
#line 40
Perception::~Perception()
{
}

} // namespace AI
} // namespace Sk8
