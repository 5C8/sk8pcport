// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::NavigationUtil: static helpers of the pedestrian navigation (player position,
/// quad center and extension, waiting for vehicles at intersections).

#include "navigationutil.h"

#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rain/intersection.h"
#include "livingworld/rainman.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Vector3;

/**
  \brief The position of the local skater, or the origin when there is none.
*/
// 0x82BB22B8
rw::math::vpu::Vector3 NavigationUtil::GetPlayerPosition()
{
    const Sk8::Actor *pLocalSkater = Sk8::TheSimulation::Get().GetSkaterManager().GetLocal();
    return (pLocalSkater != NULL) ? pLocalSkater->GetPosition() : Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief The average of the four corners of a quad.
  \param corner  The corners.
*/
// 0x82B7CAC8
rw::math::vpu::Vector3 NavigationUtil::GetCenterFromQuad(const rw::math::vpu::Vector3 corner[4])
{
    Vector3 center(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < 4; ++i)
    {
        center += corner[i] * 0.25f;
    }
    return center;
}

/**
  \brief Moves each corner of a quad away from its center.
  \param extended  Receives the moved corners.
  \param corner    The corners.
  \param distance  How far each corner moves.
*/
// 0x82B7CB68
void NavigationUtil::ExtendQuad(rw::math::vpu::Vector3 extended[4], const rw::math::vpu::Vector3 corner[4], float distance)
{
    const Vector3 center = GetCenterFromQuad(corner);
    for (int i = 0; i < 4; ++i)
    {
        extended[i] = corner[i] + Normalize(corner[i] - center) * distance;
    }
}

/**
  \brief Whether a pedestrian has to wait at a light-controlled intersection: it is inside the
         intersection's outer quad extended by 8 units, and the intersection does not let it cross
         in the direction it walks.
  \param pos  The pedestrian's position.
  \param vel  The pedestrian's velocity.
*/
// 0x82BB23D8
bool NavigationUtil::ShouldWaitForVehicles(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &vel)
{
    const Vector3 dir = Math::NormalizeXZ(vel);
    RAINMan &rainMan = Sk8::TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    for (unsigned int i = 0; i < rainMan.GetNumIntersections(); ++i)
    {
        // The shipped code looks up key 0 on every pass, so it tests the same intersection each time.
        RAIN::Intersection *pIntersection = rainMan.GetIntersection(0);

        Vector3 corner[4];
        for (unsigned int cornerIndex = 0; cornerIndex < 4; ++cornerIndex)
        {
            corner[cornerIndex] = pIntersection->GetOuterCornerPos(cornerIndex);
        }

        Vector3 extendedCorner[4];
        ExtendQuad(extendedCorner, corner, 8.0f);

        if (pIntersection->GetLightControlled() && RAINMan::PointInQuad(pos, extendedCorner) && !pIntersection->PedestrianApproved(pos, dir))
        {
            return true;
        }
    }

    return false;
}

} // namespace LivingWorld
} // namespace Sk8
