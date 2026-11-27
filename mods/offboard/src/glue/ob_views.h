// glue/ob_views.h - the per-player sk83 views of Skate 1's physics objects (proxies, glue/ob_skeleton.h,
// glue/ob_skateboard.h, glue/ob_wipeout.h) and their lifetime.
//
// Integration (the caller of these functions owns the hooks):
//   * H07 (player created): CreatePhysicsViews(p) after AddPlayer; then CreatePlayerSystems(p) (glue/player_systems.h)
//     when the mod is active for the player.
//   * H09 (start of the frame's physics input): SyncPhysicsViews(p) refreshes the members that are pointers / ids in
//     Skate 1 (bone ids, hierarchy, volumes, owner) and counts down the per-part volume disables.
//   * H08 (player destroyed): DestroyPlayerSystems(p.systems) then DestroyPhysicsViews(p), before RemovePlayer.
#pragma once

#include "glue/player.h"
#include "glue/ob_skeleton.h"
#include "glue/ob_skateboard.h"
#include "glue/ob_wipeout.h"
#include "physics/skeleton/skeletonik.h"   // SkeletonIK, SkateboardWobble, Reckoning (decomp, src/port/inc)

namespace Sk8 { namespace OB { namespace Physics { class IIsland; class IWorld; } } }

namespace Mods {
namespace OffBoard {

class WorldQuery;   // glue/worldquery.h

/// Everything the sk83 views of one player need (owned by the Player, Player::views).
struct PhysicsViews
{
    OBP::AnimOutPhysIn *animOutPhysIn;
    OBP::SkeletonCollision skeletonCollision;
    OBP::SkeletonBody skeletonBody;
    OBP::Skeleton *skeleton;
    OBP::SkateboardBody *skateboardBody;
    OBP::Skateboard *skateboard;
    OBP::Wipeout *wipeout;
    OBP::SkeletonIK skeletonIK;
    OBP::SkateboardWobble skateboardWobble;
    OBP::PhysicalView physical;
    OBP::AnimOut animOut;                      // sk83 AnimOut filled by Skeleton::ProcessAnimAttributes
    WorldQuery *world;                         // the world / island adapter (R3)
};

void CreatePhysicsViews(Player &p);
void DestroyPhysicsViews(Player &p);
void SyncPhysicsViews(Player &p);

/// HC1 (glue/skeleton_frame.cpp): for a player in a mod state, the off-board Skate 1 Skeleton::UpdatePostPhysics; true
/// when it ran (the caller then skips Skate 1's), false otherwise.
bool SkeletonUpdatePostPhysics(::Sk8::Physics::PhysicalPlayerHiLOD &hilod);

/// sk83 IWorld / IIsland of the player (glue/worldquery.cpp).
OBP::IWorld *WorldOf(Player &p);
OBP::IIsland *IslandOf(Player &p);

} // namespace OffBoard
} // namespace Mods
