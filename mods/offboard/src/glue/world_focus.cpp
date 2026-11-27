// glue/world_focus.cpp - hook H50: the position Skate 1's world systems follow, off board (session 33).
//
// Skate 1's Actor::GetPosition / GetTransform (0x82A3B488 / 0x82A3B5C8) answer with the board: PhysOut_SkateboardReckoning
// transform = the deck body (Skateboard::FillPhysOut). Every world system reads them for the player's place:
//   * the world streamer (Sim_LocalPlayerStreamerController::UpdateStreamer -> MoveStreamFocus);
//   * the living world: CensusMan::EvaluateCensus spawns around it and culls every pedestrian / vehicle / prop whose
//     distance to it is over the cull radius (no view test: pedestrians 90 m, vehicles 120 m), Manager::
//     UpdateEntitiesPreFrame / ComputeDistances (the player distance the pedestrian conditions read), the pedestrians'
//     skater reactions, ActorTracker, ChaseManager, security guards, photographers;
//   * the mini map, challenges, the session marker's checks, AI paths and others.
// Off board the board is carried (0.7 m from the root), dropped / thrown (left where it lies) or hidden: sk83
// SkateboardController::UpdateSkateboardHiding parks it DistanceToHideSkateboard (1000 m) along the ground normal above
// the skater once he walks away from a dropped board. Skate 1 then culled every car and pedestrian at once, in view
// and next to the skater, and spawned none (s33 probe2: 31 entities gone in 3 updates, peds 9.5 m away in view).
//
// Retail Skate 3 (and Skate 2, sk83): Actor::GetPosition (retail 0x8258E838, sk83 0x82706788) = PhysOut_Skeleton +0x1A0 =
// mSkeletonRootMatrix.W; Actor::GetTransform (retail 0x8258E888 -> 0x82592AF0) = PhysOut_Skeleton +0x1B0 =
// mEffectiveSkeletonRootMatrix, on and off board (Skate 2 PDB layout). The world follows the skater, never the board.
// The hook does that while the skater is off board (the mod's states 800..803) and in a wipeout that began off board;
// on board Skate 1's board answer is kept unchanged (NULL).

#include "glue/player.h"
#include "glue/mod_state.h"
#include "glue/access.h"
#include "glue/worldquery.h"

#include "entity/actor.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/physicalplayer.h"
#include "physics/skeleton/physicsskeleton.h"

#include <stdlib.h>

#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
#include "obshared/ui/playerui.h"
#endif

namespace Mods {
namespace OffBoard {

const rw::math::vpu::Matrix44Affine *OffBoardActorTransform(const ::Sk8::Actor &actor, bool effective)
{
    const ::Sk8::Physics::PhysOut *physOut = actor.GetPhysOut();
    if (physOut == NULL)
        return NULL;
    bool offBoard = IsModState(static_cast<int>(GetPhysOutVar(physOut, State, PhysicsState)));
#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
    if (!offBoard && GetPhysOutVar(physOut, State, IsWipingOut))
        offBoard = ::Sk8::OB::ActorOB::WipeoutStartedOffBoard(actor);
#endif
    if (!offBoard || !Active())
        return NULL;
    if (effective)
    {
        // retail PhysOut_Skeleton +0x1B0: the mod's view of the effective root (H12, every update)
        const Player *p = FindPlayerByPhysOut(physOut);
        if (p != NULL)
        {
            const rw::math::vpu::Vector3 z = p->skeleton.mEffectiveSkeletonRootMatrix.GetZ();
            if ((float)rw::math::vpu::Dot(z, z) > 0.25f)
                return &p->skeleton.mEffectiveSkeletonRootMatrix;
        }
    }
    return &GetPhysOutVar(physOut, Skeleton, SkeletonRootMatrix);   // retail +0x1A0: Skate 1's root (mAnimToWorldTransform)
}

// H52 (session 33). Skate 1's Skeleton::UpdateWipeout (0x82DAF4B0) starts with UpdateRootTransforms: the animation's
// root is placed from the board (deck body + reckoning, mPredictedBoardPos) and the hips hook follows it. Off board the
// board may be dropped / thrown far away or hidden 1000 m above the skater (SkateboardController, retail too:
// retail 0x82D75BB8 parks it ground normal * DistanceToHideSkateboard above the animated root, and its StopController
// 0x82D75EA0 lets it go where it is when a wipeout starts). Then a car hit off board threw the ragdoll to the board:
// s33 throw_fix, root -24 -> +975 m in one second, falling until the respawn.
// Retail Skate 3 (sk83 Skeleton::UpdateWipeout 0x82E93D18) does not call UpdateRootTransforms in a wipeout: it calls
// UpdateRootTransformsWipeout (sk83 0x82E81658; Skate 2 0x82B3B4C8, decompiled: mAnimToWorldTransform.W =
// mCentreOfMass, the rotation kept; with kDoWipeoutCameraRootMtxBlend a blend towards it), and it never resets the
// skeleton on a hook jump. Here: Skate 1's update still runs (its board members: deck matrix, inverse, predicted
// board), then the anim-to-world keeps last update's rotation and takes the centre of mass as its position (Skate 2's
// unblended branch; APPROXIMATION: the camera blend branch and kHeightOffsetY are not ported). Only for a wipeout that
// began off board; Skate 1's own wipeouts keep Skate 1's update. OFFBOARD_TEST_OLDWIPEROOT=1: the old update (A / B).
bool WipeoutRootFromBody(::Sk8::Physics::Skeleton &skeleton, float dt)
{
    static const bool oldRoot = getenv("OFFBOARD_TEST_OLDWIPEROOT") != NULL;
    if (oldRoot || !Active())
        return false;
    const Player *p = FindPlayerBySkeleton(&skeleton);
#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
    if (p == NULL || p->actor == NULL || !::Sk8::OB::ActorOB::WipeoutStartedOffBoard(*p->actor))
        return false;
#else
    return false;
#endif
    const rw::math::vpu::Matrix44Affine previous = Access::AnimToWorld(skeleton);
    Access::SkelUpdateRootTransforms(skeleton, dt);
    rw::math::vpu::Matrix44Affine animToWorld = previous;
    animToWorld.SetW(Access::SkelCentreOfMass(skeleton));
    Access::AnimToWorld(skeleton) = animToWorld;
    Access::WorldToAnim(skeleton) = rw::math::vpu::Inverse(animToWorld);
    return true;
}

// H53 (session 33, user: "cars only see the board and not the off-board skater ... can we have cars slow down when the
// off-board skater without board is in front of them but not slow down when on top of them so that riding cars is
// possible?").
// Skate 1 RAINMan::UpdateOnRoadPoints (0x82B1B770) gives the traffic one point per skater: the board's deck
// (PhysOut_SkateboardReckoning DeckPosition) when it is on the road network (plus hips / head / feet while wiping out).
// Vehicle::CheckEntitiesAgainstVision (0x82B379E0) brakes for a point inside its 2D vision area (height ignored). Off
// board that is the board: a board held on a car's roof holds the car, a thrown one lets it go, and the walking skater
// himself is never seen.
// RETAIL Skate 3 is the same: UpdateOnRoadPoints 0x826B2EE0 pushes only the deck point (PhysOut +0 +144, wiping flag
// State +59) and leaves a skater out in LANDINGONDECK (state 503) and in a Hall of Meat bail (Scoring2 +0x3937 set by
// WipeoutScorer 0x82DAF1D8, with +0x3494 > 0); Vehicle::CheckEntitiesAgainstVision 0x82C40B70 tests the vision area in
// 2D (no height, no roof exclusion). So retail cars do not see a board-less walker either.
// NOT RETAIL (the user's request): off board the skater's root is a point too, except while he is over a car (the car
// can be ridden); the board's point is left out while it is held in the hand (the skater's point covers it) or hidden
// (1000 m up, right above him), so a board on a ridden car's roof holds nothing; a dropped / thrown board on the road
// still stops cars as in Skate 1. LANDINGONDECK (803): no point at all, as retail's 503. On board: 0 (Skate 1's point).
// OFFBOARD_TEST_OLDROADPOINTS=1: Skate 1's point only (A / B).
int OffBoardRoadPoints(const ::Sk8::Actor &actor, rw::math::vpu::Vector3 &point)
{
    static const bool oldPoints = getenv("OFFBOARD_TEST_OLDROADPOINTS") != NULL;
    const ::Sk8::Physics::PhysOut *physOut = actor.GetPhysOut();
    if (oldPoints || physOut == NULL)
        return 0;
    const int state = static_cast<int>(GetPhysOutVar(physOut, State, PhysicsState));
    if (!IsModState(state) || !Active())
        return 0;
    if (state == kState_LandingOnDeck)
        return 1;
    const Player *p = FindPlayerByActor(&actor);
    if (p == NULL)
        return 0;
    int points = 0;
    if (p->offBoard.mIsHoldingSkateboard || p->offBoard.mIsHidingBoard)
        points |= 1;
    if (!IsOverVehicle(*p))
    {
        point = GetPhysOutVar(physOut, Skeleton, SkeletonRootMatrix).GetW();
        points |= 2;
    }
    return points;
}

} // namespace OffBoard
} // namespace Mods
