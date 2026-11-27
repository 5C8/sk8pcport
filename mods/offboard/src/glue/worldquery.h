// glue/worldquery.h - the sk83 world queries the OffBoard systems use, on Skate 1's collision world (MOD_DESIGN "R3").
//
// sk83's physics World hands out batched queries through virtual slots (decomp: physics/trajectorybatch.h
// WorldBatchSlots / TrajectoryBatch, physics/systems/playergrabspline.h IWorld / LineBatch, physics/iisland.h IIsland):
//   * OffboardGroundAnalyzer: a line batch (ground / wall / step probes) and a trajectory batch (where a short fall
//     lands), both read back in the same frame (Sync);
//   * LandingOnDeckManager: a trajectory batch (is anything between the skater and the board);
//   * PlayerGrabSpline: a line batch (grab spline validation; pushing, phase 2);
//   * SkateboardController / OffboardTrajectorySelector: the island's rw::physics::Simulation (hand drives) and the
//     island for GrindGeometryAnalyzer.
// Skate 1 equivalents used here:
//   * line batch -> the player's island (Island::LineCollisionTestOctree with the volumes' transforms: assemblies in
//     GR_DEFAULT plus the living world's vehicles; the skater's own assemblies are in skeleton / board groups and are
//     never hit). Session 28: Skate 1's LineTestBatch tests the octree volumes without their transforms, so moving
//     bodies (cars) were never hit; it is only used without an island. The ground analyzer's probe batch leaves the
//     vehicles out (see ModWorldSlots). The sk83 filter / requester words are not used (Skate 1's query has none).
//     Results: the sk83 hit layout (position +0x00, normal +0x10, line parameter +0x60, owner +0x68 = a vehicle's
//     collision assembly, else NULL), NULL for a miss, as sk83's GetResult.
//   * trajectory batch -> SEMANTIC DIFFERENCE: Skate 1 has no synchronous swept-sphere trajectory query (its Predictor
//     answers a frame later through futures). The adapter walks the parabola p0 + v0 t + g t^2 / 2 from t = 0 to
//     maxTime in kTrajectorySteps straight segments and line-tests them (fatness = radius) on the island as above; the
//     first hit gives pos / normal / groundNormal (= normal), unknown30 = (t, 0, 0, 0) and transform = the vehicle's
//     transform when a car was hit (the Biped then moves with it), else identity at the origin. errorStart / errorEnd /
//     filter / flags are not used.
//   * IIsland::GetSimulation -> the island's rw::physics::Simulation (Island::GetRWPhysicsWorld()->Simulation()).
#pragma once

#include "glue/player.h"
#include "physics/systems/playergrabspline.h"   // OB IWorld, LineBatch, LineBatchResult (decomp)
#include "physics/trajectorybatch.h"            // OB WorldBatchSlots, TrajectoryBatch, TrajectoryBatchResult (decomp)
#include "physics/iisland.h"                    // OB IIsland (decomp)

namespace Sk8 { namespace Physics { class Island; } }

namespace Mods {
namespace OffBoard {

class WorldQuery;

WorldQuery *CreateWorldQuery(Player &p);
void DestroyWorldQuery(WorldQuery *world);

/// The world object OffboardGroundAnalyzer / LandingOnDeckManager receive (their IWorld *, used through BatchSlots()).
OBP::IWorld *WorldOf(Player &p);
/// The world object PlayerGrabSpline receives (its IWorld * slots 13 / 14).
OBP::IWorld *GrabWorldOf(Player &p);
/// Per update (glue/standing_on_object.cpp): the ground analyzer's probes include the cars while the skater is over one.
void UpdateVehicleProbes(Player &p);
/// H53: the root is over a car (UpdateVehicleProbes' test of the last update).
bool IsOverVehicle(const Player &p);
/// Session 29: the first vehicle a swept sphere (radius) on the arc p0 + v0 t + g t^2 / 2, 0 <= t <= duration, hits
/// before any static geometry: time, position, normal. Skate 1's Predictor (the off-board trajectory selector's landing
/// prediction) tests the static octree only (BBoxWorldTestOctree without vehicles), so a jump never landed on a car.
bool VehicleOnTrajectory(const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &g,
                         float duration, float radius, float &t, rw::math::vpu::Vector3 &pos, rw::math::vpu::Vector3 &normal);
/// Session 29: whether GrabWorldOf's line batches (the off-board proxy push-out) see the cars; off in the air
/// (glue/proxy_collision.cpp).
void SetProxyVehicles(Player &p, bool vehicles);
/// The player's sk83 IIsland (SkateboardController, OffboardTrajectorySelector, Skeleton::mPhysicsIsland).
OBP::IIsland *IslandOf(Player &p);
/// Skate 1's island behind an sk83 IIsland (NULL for a foreign one).
::Sk8::Physics::Island *S1IslandOf(OBP::IIsland *island);

} // namespace OffBoard
} // namespace Mods
