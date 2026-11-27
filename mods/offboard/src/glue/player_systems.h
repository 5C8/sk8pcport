// glue/player_systems.h - the OffBoard systems of one player (glue/player.h Player::systems), built like sk83's
// PhysicalPlayerHiLOD ctor 0x8309EBC0 builds them (decomp docs/lane_c.md "Systems"), and the sk83 PhysicsSystems bundle
// the states are constructed with.
//
// Integration: CreatePlayerSystems(p) after CreatePhysicsViews(p) (glue/ob_views.h), when the mod is active for the
// player; the states take `systems->physicsSystems` plus the views (p.views->skeleton / skateboard / wipeout, &p.ppi).
// DestroyPlayerSystems(p.systems) before DestroyPhysicsViews(p).
#pragma once

#include "glue/ob_views.h"
#include "physics/systems/biped.h"
#include "physics/systems/offboardgroundanalyzer.h"
#include "physics/systems/offboardtrajectoryselector.h"
#include "physics/systems/offboardfeetik.h"
#include "physics/systems/landingondeckmanager.h"
#include "physics/systems/skateboardcontroller.h"
#include "physics/systems/skeletoncontroller.h"
#include "physics/systems/playergrabspline.h"

namespace Mods {
namespace OffBoard {

struct PlayerSystems
{
    // sk83 PhysicalPlayerHiLOD +1816 .. +1852 (allocation order of the ctor)
    OBP::OffboardTrajectorySelector *offboardTrajectorySelector;   // +1816 (0x20E0)
    OBP::PlayerGrabSpline *playerGrabSpline;                       // +1828 (0x3230)
    OBP::SkateboardController *skateboardController;               // +1832 (0x1D0)
    OBP::OffBoardFeetIK *offBoardFeetIK;                           // +1836 (0x150)
    OBP::LandingOnDeckManager *landingOnDeckManager;               // +1840 (0x110)
    OBP::OffboardGroundAnalyzer *offboardGroundAnalyzer;           // +1844 (0x6640)
    OBP::SkeletonController *skeletonController;                   // +1848 (0x14, inline-initialised)
    OBP::Biped *biped;                                             // +1852 (0x5F0)

    /// sk83 PhysicsSystems (ctor stack bundle): Skate 1's Reckoning / TrajectorySelector / GrindAirAdjust / Pumping,
    /// the mod's Wipeout view and systems; FootPlantManager / HandPlantManager / GrindJumper NULL (sk83 on-board).
    OBP::PhysicsSystems physicsSystems;
};

PlayerSystems *CreatePlayerSystems(Player &p);
void DestroyPlayerSystems(PlayerSystems *systems);

/// Each frame (H09, after SyncPhysicsViews): copies the Skate 1 predictor's ready answers into the OffBoard
/// trajectory selector's futures (glue/ob_externals_physics.cpp).
void PumpPredictions();

} // namespace OffBoard
} // namespace Mods
