// mod.cpp - the OffBoard mod's boot, toggle and hook entry points (offboard_hooks.h).
//
// OnBoot registers the mod with the framework (mods.ini / --mod / MODS settings row) and, when it boots on, loads
// its data. The physics hooks live in glue/ (bring-up: stubs below until each part is ported).

#include "offboard_hooks.h"
#include "sk8mods/sk8mods.h"
#include "glue/mod_state.h"
#include "glue/player.h"
#include "physics/output/conditioners/physicsconditioner.h"
#include "graph/graph_register.h"
#include "main/skater_attribsys.h"
#include "scaffold/util/singletonholder.h"
#include "sk8pc/log.h"

typedef SingletonHolder<Sk8::AttribSys, DynamicMemorySingletonTypeTraits<Sk8::AttribSys> > TheAttribSys;

namespace Mods {
namespace OffBoard {

namespace {
bool gDataLoaded = false;
}

bool DataLoaded()
{
    return gDataLoaded;
}

bool Active()
{
    return gDataLoaded && sk8mods::Enabled("offboard");
}

void OnBoot()
{
    sk8mods::Register("offboard", "OFFBOARD", true);
    // The graph classes are registered whatever the setting: unused names are inert, and the merged graphs need
    // them when the overlay is active.
    RegisterGraphClasses();
    // The data is built from the player's Skate 3 copy (sk8convert --skate3, mods/offboard/convert): without it the
    // MODS row says so and the mod stays off.
    if (!sk8mods::HasOverlay("offboard"))
    {
        sk8mods::SetDataMissing("offboard", "NEEDS SKATE 3 DATA",
                                "start " SK8MODS_GAME_EXE " --skate3-data, or run \"sk8convert --skate3 <your Skate 3 .iso or folder>\" in the game folder (mods/offboard/README.md)");
        return;
    }
    if (sk8mods::EnabledAtBoot("offboard"))
    {
        // MOD_DESIGN 3.2: the data (overlay, offboard.vlt, anim DB, audio bank) is loaded only when the mod boots on.
        const int files = sk8mods::RegisterOverlay("offboard");
        Attrib::Vault *vault = files > 0 ? TheAttribSys::Instance().LoadAttributeSystemVault("data\\db/offboard.vlt") : NULL;
        gDataLoaded = vault != NULL;
        sk8pc::Logf("[offboard] boot: overlay %d files, offboard.vlt %s -> data %s\n", files, vault ? "loaded" : "NOT loaded",
                    gDataLoaded ? "loaded" : "NOT loaded (mod inactive)");
    }
    sk8mods::SetDataLoaded("offboard", gDataLoaded);
}

// H02..H06 (AddSkaterAnimDatabases, IsAnimNodeType, BuildAnimNode, ClipAddTimeByPhase, PhaseScope): src/anim/anim_hooks.cpp
// H07..H14, H20 (players, Update1..5 OffBoard parts, transitions): src/glue/physics_hooks.cpp
// sk83 PhysOutConditioner_Physics::UpdateFilteredPhysicsState (0x830E0B40), the OffBoard cases: BIPED_GROUND and PUSHING
// are OFFBOARD; BIPED_AIR is OFFBOARD while about to land (PhysOut_OffBoard +0x10E), else OFFBOARD_AIR; LANDINGONDECK is
// GROUND once landed on the deck (+0x109), else OFFBOARD. The GROUND on the landing frame lets the graph's
// LandingOnBoard state take its Land transition before the manager's CanLandOnBoard goes false with the state change
// (otherwise its high-priority "not CanLandOnBoard" transition wipes the skater out on the board).
int FilteredStateOf(Sk8::Physics::PhysOutConditioner_Physics &conditioner, int physicsState)
{
    const Player *p = FindPlayerByPhysOut(conditioner.GetPhysOut());
    switch (physicsState)
    {
    case kState_BipedAir:
        return (p && p->offBoard.mIsAboutToLand) ? kFiltered_OffBoard : kFiltered_OffBoardAir;
    case kState_LandingOnDeck:
        return (p && p->offBoard.mHasLandedOnDeck) ? (int)Sk8::Physics::FILTERED_PHYSICS_STATE_GROUND : kFiltered_OffBoard;
    default:
        return kFiltered_OffBoard;
    }
}

} // namespace OffBoard
} // namespace Mods
