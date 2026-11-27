// glue/player.h - the OffBoard mod's per-player side structure and its registry (MOD_DESIGN 1.6).
//
// One Player per Skate 1 PhysicalPlayerHiLOD (created by hook H07, destroyed by H08), in a fixed array iterated in
// creation order. It owns everything the mod adds to a skater without growing a Skate 1 class:
//   * the sk83 views: ProcessedPhysIn and PhysOut (+ every block the decomp declares, PhysOut_OffBoard included) as
//     values; Skeleton / Skateboard / Wipeout ... proxies (glue/ob_*.h);
//   * the OffBoard systems and states (created on first use when the mod's data is loaded).
// Lookups take any of the Skate 1 objects the hooks or graph classes hold and are a linear scan of <= 8 entries.
#pragma once

#include "glue/port_prelude.h"

namespace Sk8 {
class Actor;
namespace Physics {
class PhysicalPlayerHiLOD;
}
}

namespace Mods {
namespace OffBoard {

namespace OBP = ::Sk8::OB::Physics;

struct PlayerStates;    // glue/physics_hooks.cpp: the mod's physics states
struct PlayerSystems;   // glue/player.cpp: the OffBoard systems + states (complete type only there)
struct PhysicsViews;    // glue/ob_views.h: the sk83 proxies of the player's Skate 1 physics objects

struct Player
{
    bool used;
    int id;
    ::Sk8::Physics::PhysicalPlayerHiLOD *hilod;
    ::Sk8::Actor *actor;
    ::Sk8::Physics::ProcessedPhysIn *s1Ppi;
    const ::Sk8::Physics::PhysOut *s1PhysOut;
    ::Sk8::Physics::Skeleton *s1Skeleton;
    ::Sk8::Physics::Skateboard *s1Skateboard;
    const void *animatable;            // the skater's Anim::IAnimatable (first graph behaviour that asks)

    // ---- sk83 views (values) ----
    OBP::ProcessedPhysIn ppi;
    OBP::PhysOut physOut;
    OBP::PhysOut_Air air;
    OBP::PhysOut_Grinds grinds;
    OBP::PhysOut_Skeleton skeleton;
    OBP::PhysOut_Collision collision;
    OBP::PhysOut_State state;
    OBP::PhysOut_Ground ground;
    OBP::PhysOut_SystemReckoning systemReckoning;
    OBP::PhysOut_Audio audio;
    OBP::PhysOut_Intents intents;
    OBP::PhysOut_Animation animation;
    OBP::PhysOut_Scoring2 scoring2;
    OBP::PhysOut_Filtered filtered;
    OBP::PhysOut_OffBoard offBoard;

    /// Anim side channel (graph lane, graph/sk83_anim_iface.cpp): the sk83 SkaterAnim / SkaterMotionGraph bits that
    /// Skate 1's classes lack (lane B2 3 item 6 / 6 "Air dismount", 7.3). The graph classes write them while the
    /// skater's graphs update; the physics side (H09) reads them into the PPI extension and resets what it consumed.
    struct AnimSideChannel
    {
        /// ISkaterAnim slot 21 (AirDismounting::Update, every frame while the tree attribute "airdismountrevert" is
        /// present): the frames left of the grab anim (sk83 SkaterAnim+0xE0).
        int airDismountRevertFrames;
        /// Set together with it (sk83 SkaterAnim+0xDC bit 20 -> AnimOutPhysIn bit 28 -> PPI word 4 bit 27
        /// mIsDoingAirDismountRevert: holds PHYSICS_AIR during the revert). Never cleared by the graph: the reader
        /// clears it (sk83's SkaterAnim 0x82E27820 copies it per frame).
        bool airDismountRevert;
        /// ISkaterAnim slot 29 (OffboardBodyTweakBlend): SkaterAnim+0x3B4C bit 15 -> AnimOutPhysIn air body tweak bit
        /// -> PPI word 4 bit 5. Level (true while tweaking, false when the tweak blends out).
        bool airBodyTweaking;
        /// ISkaterAnim slot 28: the tweak was wanted too close to the landing (bit 16 -> PPI word 3 bit 6
        /// mAnimRequestsWipeout). Set only; the reader clears it.
        bool airBodyTweakAbort;
        /// ISkaterMotionGraph slot 50 (same moment as airBodyTweaking; no OffBoard reader).
        bool mgAirBodyTweaking;
        /// ISkaterMotionGraph slots 46 / 48 (MonitorUnderflip; read by sk83's on-board underflip tricks only).
        bool underflipFlip;
        bool underflipDarkCatch;
        /// ISkaterAnim slot 27: the last OB_PlayAnimation's applyPosture (Skate 1 has no posture layer: unused).
        bool applyPosture;
        /// ISkaterAnim slot 9 (LandOnBoard: landing facing backwards) requests: sk83 toggles SkaterAnim's
        /// board-backwards bit (Skate 1's private SkaterAnim::mIsAnimBoardBackwards). Counted, not applied.
        int boardBackwardsToggles;
    };
    AnimSideChannel anim;

    PlayerStates *states;              // NULL without the mod's data
    bool teleportRequested;            // switched off while off the board: Actor::Teleport sent
    bool ppiSynced;
    bool nanReported;                  // bring-up NaN detector (OFFBOARD_TRACE)                    // the sk83 PPI view has this frame's complete Skate 1 PPI (set in Update2)
    PlayerSystems *systems;            // NULL until the mod is active for this player
    float timeOffBoard;                // sk83 HiLOD+0x540
    float knownAirPos[3], knownAirVel[3];  // that air's launch, integrated per update (sk83 PhysicsAir +80 / +96; H36)
    bool airAfterMount;                // PHYSICS_AIR entered from an off-board state (sk83 PhysState_PhysicsAir +173; H11 / H36)
    bool knownAirOnTrajectory;         // that air is KNOWN_AIR: knownAirPos is the trajectory's, not integrated (H39)
    int lastEventCategory;
    bool proxyBodyValid;               // proxyBody holds last update's resolved proxy centres (glue/proxy_collision.cpp)
    float proxyBody[2][3];             // the inner / outer proxy part's position: driven to the proxy, stopped by the world
    int proxyNoCarUpdates;             // session 29: updates the proxy still leaves the cars out after the air (glue/proxy_collision.cpp)

    /// The sk83 off-board camera anchor Skate 1's physics output lacks (camera/camera_offboard.cpp): the damped centre of
    /// mass (PhysOutConditioner_Physics::UpdateDampedComPos 0x830DD9B0). Plain floats: Player is zero-filled. The leash
    /// and the free-cam elevation are per camera rig (camera_offboard.cpp); trace* is player 0's last one (trace only).
    struct CameraState
    {
        bool dampedComValid;
        float dampedCom[3], dampedComVel[3], dampedComErr[3];
        float dampedComOut[3];         // clamped to kDampedCOMLimit of the COM (Iris::Subject +544)
        // the anchor hand-over between the off-board anchor (damped COM) and Skate 1's on-board one (camera_offboard.cpp)
        bool anchorValid, anchorOffboard;
        float anchorBlend;             // 1 -> 0 over kAnchorBlendTime after a mount / dismount
        float anchorDelta[3];          // presented - target when the hand-over started
        float anchorOut[3];            // the presented anchor
        const void *traceRig;
        float traceHeading, traceYawStep, traceFreeCamElevation;
    };
    CameraState camera;

    // ---- physics-systems lane (glue/ob_views.h, glue/player_systems.h) ----
    PhysicsViews *views;               // the sk83 views (proxies) of the Skate 1 physics objects: CreatePhysicsViews (H07)
    bool dropInLatch;                  // the off-board drop-in release (OB_DropIn) handed over to the board (H12, session 26)
    int dropInGroundUpdates;           // board-ground updates since that hand-over (before the coping grind starts)
    bool dropInGrind;                  // retail PhysState_Grind_Common +97 (mIsDroppingIn): the drop-in branch of the tipslide ran (H46, session 27)
    float dropInSkew[3];               // the grind skew when it started (retail keeps the grind frame from then on)
};

enum { kMaxPlayers = 8 };

Player *Players();                     // the array (kMaxPlayers entries; check .used)
Player *FindPlayer(const ::Sk8::Physics::PhysicalPlayerHiLOD *hilod);
Player *FindPlayerByPPI(const ::Sk8::Physics::ProcessedPhysIn *ppi);
Player *FindPlayerByPhysOut(const ::Sk8::Physics::PhysOut *physOut);
Player *FindPlayerBySkeleton(const ::Sk8::Physics::Skeleton *skeleton);
Player *FindPlayerByActor(const ::Sk8::Actor *actor);
Player *FindPlayerById(int playerId);

} // namespace OffBoard
} // namespace Mods
