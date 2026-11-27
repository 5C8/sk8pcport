// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera's global condition data: whether the local skater is on a road and on which side of the skater the
/// ledge of a ledge grind is, for the camera graph conditions.

#include "globalconditiondata.h"

#include "entity/actor.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rainman.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skeleton.h"
#include "rw/math/vpu.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

namespace Sk8 {
namespace Camera {

static cVarFloatRef kInsignificantGrindSpeed("Camera_Dynamics_Settings", "kInsignificantGrindSpeed", "Insignificant grind speed", 0.3f, 0.0, 0.5, NULL);

/**
  \brief No skater, not grinding.
*/
// 0x829693D8
GlobalConditionData::GlobalConditionData()
: mPhysOut(NULL)
, mIsGrinding(false)
{
}

/**
  \brief Updates the road and grind ledge data of the skater (when there is one).
*/
// 0x82999DE8
void GlobalConditionData::Update()
{
    if (mPhysOut != NULL)
    {
        UpdateRoadData();
        UpdateGrindLedgeData();
    }
}

/**
  \brief Follows a skater (its physics output).
  \param actor  The skater, or NULL.
*/
// 0x829693F0
void GlobalConditionData::SetActor(const Sk8::Actor *actor)
{
    if (actor != NULL)
        mPhysOut = actor->GetPhysOut();
    else
        mPhysOut = NULL;
}

/**
  \brief Whether the skater's hips are on the road network (RAIN manager, with the nav cells).
*/
// 0x8298E2B8
void GlobalConditionData::UpdateRoadData()
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
    mSkaterIsOnRoad = rainMan.PointOnRoadNetwork(GetPhysOutVar(mPhysOut, Skeleton, SkeletonHipsPos), true, 1.0f);
}

/**
  \brief When a ledge grind starts, works out on which side the ledge is: the grind direction (turned to the way
         the board moves) crossed with the ledge's high direction points up for a ledge on the left. Grinds that
         start slower than kInsignificantGrindSpeed keep the old sides.
*/
// 0x82978688
void GlobalConditionData::UpdateGrindLedgeData()
{
    const Sk8::Physics::PhysOut *physOut = mPhysOut;
    const bool wasGrinding = mIsGrinding;
    mIsGrinding = GetPhysOutVar(physOut, Grinds, IsGrinding);

    if (mIsGrinding)
    {
        // Only when the grind starts.
        if (!wasGrinding)
        {
            if (!GetPhysOutVar(physOut, Grinds, IsGrindingLedge))
            {
                mIsGrindLedgeLeft = false;
                mIsGrindLedgeRight = false;
            }
            else
            {
                rw::math::vpu::Vector3 grindDir = GetPhysOutVar(physOut, Grinds, GrindPrimitiveDir);
                const rw::math::vpu::Vector3 deckVelocity = GetPhysOutVar(physOut, SkateboardMotion, DeckVelocity);

                const float insignificantGrindSpeed = kInsignificantGrindSpeed;
                if (rw::math::vpu::MagnitudeSquared(deckVelocity) < rw::math::vpu::VecFloat(insignificantGrindSpeed * insignificantGrindSpeed))
                    return;

                // Turned to the way the board moves (the original compares with -1, not 0).
                if (rw::math::vpu::Dot(grindDir, deckVelocity) < -1.0f)
                    grindDir = grindDir * -1.0f;

                const bool ledgeLeft = rw::math::vpu::Cross(grindDir, GetPhysOutVar(mPhysOut, Grinds, LedgeHighDir)).GetY() > 0.0f;
                mIsGrindLedgeLeft = ledgeLeft;
                mIsGrindLedgeRight = !ledgeLeft;
            }
        }
    }
}

} // namespace Camera
} // namespace Sk8
