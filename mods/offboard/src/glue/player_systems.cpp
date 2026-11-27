// glue/player_systems.cpp - the OffBoard systems of a player (glue/player_systems.h), as sk83's PhysicalPlayerHiLOD ctor
// 0x8309EBC0 builds them.

#include "glue/player_systems.h"

#include "glue/access.h"
#include "glue/worldquery.h"
#include "physics/physicalplayer.h"

#include <string.h>

namespace Mods {
namespace OffBoard {

void CancelPredictions(const void *begin, const void *end);   // glue/ob_externals_physics.cpp

PlayerSystems *CreatePlayerSystems(Player &p)
{
    if (!p.views || !p.hilod)
        return NULL;
    PhysicsViews &v = *p.views;
    ::Sk8::Physics::PhysicalPlayerHiLOD &hilod = *p.hilod;
    PlayerSystems *s = new PlayerSystems();
    memset(s, 0, sizeof(*s));

    // +1816: OffboardTrajectorySelector(owner entity, PPI, owner->GetPhysicsIsland()) (0x83047B58)
    // the owner is only stored (sk83 +0x20; the decomp declares Sk8::OB::Entity incomplete): the Skate 1 actor
    s->offboardTrajectorySelector = new OBP::OffboardTrajectorySelector(reinterpret_cast<const ::Sk8::OB::Entity *>(p.actor), &p.ppi, IslandOf(p));
    // +1828: PlayerGrabSpline(grab spline query manager, world, entity vslot 11, entity vslot 14) (0x8305B048).
    // PORT-FIX: pushing is phase 2: no GrabSplineQueryManager in the mod yet (NULL); requester = the player id,
    // context 0 (sk83: two Entity virtuals whose Skate 1 counterparts are not identified).
    s->playerGrabSpline = new OBP::PlayerGrabSpline(NULL, GrabWorldOf(p), (unsigned int)p.id, 0u);
    // +1832: SkateboardController(board, skeleton, PPI, owner->GetPhysicsIsland()) (0x83058A20)
    s->skateboardController = new OBP::SkateboardController(v.skateboard, v.skeleton, &p.ppi, *IslandOf(p));
    // +1836: OffBoardFeetIK(PPI, skeleton) (0x83058D68)
    s->offBoardFeetIK = new OBP::OffBoardFeetIK(&p.ppi, v.skeleton);
    // +1840: LandingOnDeckManager(PPI, skeleton, world) (0x83056F08)
    s->landingOnDeckManager = new OBP::LandingOnDeckManager(&p.ppi, v.skeleton, WorldOf(p));
    // +1844: OffboardGroundAnalyzer(world, entity vslot 11) (0x830628E0). The filter word is not used by the mod's
    // world queries (glue/worldquery.h): 0.
    s->offboardGroundAnalyzer = new OBP::OffboardGroundAnalyzer(WorldOf(p), 0u);
    // +1848: SkeletonController, inline (0x8309F4E4): states 0, skeleton, PPI, the three bools false
    OBP::SkeletonController *sc = new OBP::SkeletonController();
    sc->mState = OBP::SkeletonController::SCS_NOT_YET_SET;
    sc->mStoredState = OBP::SkeletonController::SCS_NOT_YET_SET;
    sc->mSkeleton = v.skeleton;
    sc->mProcessedPhysIn = &p.ppi;
    sc->mStoredStateValid = false;
    sc->mCollideWithWorldOnly = false;
    sc->mNeedAirCollision = false;
    s->skeletonController = sc;
    // +1852: Biped() (0x830739F8)
    s->biped = new OBP::Biped();

    OBP::PhysicsSystems &ps = s->physicsSystems;
    ps.mReckoning = Access::Reckoning(hilod);
    ps.mWipeout = v.wipeout;
    ps.mTrajectorySelector = Access::TrajectorySelector(hilod);
    ps.mGrindAirAdjust = Access::GrindAirAdjust(hilod);
    ps.mFootPlantManager = NULL;
    ps.mHandPlantManager = NULL;
    ps.mPlayerGrabSpline = s->playerGrabSpline;
    ps.mOffboardTrajectorySelector = s->offboardTrajectorySelector;
    ps.mSkateboardController = s->skateboardController;
    ps.mOffBoardFeetIK = s->offBoardFeetIK;
    ps.mLandingOnDeckManager = s->landingOnDeckManager;
    ps.mPumping = Access::Pumping(hilod);
    ps.mOffboardGroundAnalyzer = s->offboardGroundAnalyzer;
    ps.mSkeletonController = s->skeletonController;
    ps.mGrindJumper = NULL;
    ps.mBiped = s->biped;
    return s;
}

void DestroyPlayerSystems(PlayerSystems *s)
{
    if (!s)
        return;
    if (s->offboardTrajectorySelector)
        CancelPredictions(s->offboardTrajectorySelector, s->offboardTrajectorySelector + 1);
    delete s->biped;
    delete s->skeletonController;
    delete s->offboardGroundAnalyzer;
    delete s->landingOnDeckManager;
    delete s->offBoardFeetIK;
    delete s->skateboardController;
    delete s->playerGrabSpline;
    delete s->offboardTrajectorySelector;
    delete s;
}

} // namespace OffBoard
} // namespace Mods
