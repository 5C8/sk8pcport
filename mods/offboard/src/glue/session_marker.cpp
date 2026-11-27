// glue/session_marker.cpp - the session marker off the board (hooks H47..H49; the spawn dismount request in H12).
//
// RETAIL Skate 3 (TU default.xex):
//   * SessionMarker::VerifySkatingSessionMarkerRules 0x8289B928 (the set rule): category GROUND with >= 2 wheels down
//     (Skate 1: 3), or category OFFBOARD (sk83 500) with state BIPED_GROUND (sk83 500). Off board the marker is set
//     only while standing / walking on the ground.
//   * IsSafeToUseSessionMarker 0x828977A8 (the use rule, PlayerUI 0x82898FC8): false while a teleport is requested or
//     in PHYSICS_STATE_TELEPORTING (sk83 702), otherwise true; it never looks at the category, so the marker can be
//     used in every off-board state.
//   * PlayerUI's set (0x82898FC8) passes SetSessionMarker 0x8289B6D8 a fourth argument, !PhysOut_State +75 (the byte
//     Actor::IsOnBoard 0x8258E9A8 tests = sk83 mIsOffboard), stored at SessionMarker +5452; GetSessionMarker hands it
//     back and the use passes it to StateMessage_TeleportToPosition 0x825582D0. PhysState_Teleporting::Update
//     0x82D431F0 copies the teleport's on-board flag (PPI +1600) and FillPhysOut 0x82D43280 writes the teleport exit
//     state: PHYSICS_GROUND (100) on board, BIPED_GROUND (500) off board.
//
// Skate 1 has none of these members (and the mod adds none), so the on-board flag lives here:
//   H48 (PlayerUI set): off board the marker is retail's off-board respawn transform (the effective skeleton root,
//       0x82591E30; Skate 1's CalcRespawnTransform is the deck's, in the hand or lying elsewhere off board), raised
//       0.2 m for Skate 1's position check; remembered as the candidate.
//   H47 (SessionMarker::SetSessionMarker stored a marker): the marker is "off board" when it is that candidate;
//       any other setter (challenges, Lua, cMsgSetSessionMarker) stores an on-board marker, as in Skate 1.
//   H48 (PlayerUI use, the teleport sent): an off-board marker arms the player's off-board exit.
//   H49 (PhysState_Teleporting::FillPhysOut): the armed teleport to that place finishes; its exit is off board.
//   H12 (the mod's FillPhysOut = retail ProcessOutput): SessionMarkerRequestsDismount.
// RETAIL, how the exit 500 gets him off the board: HiLOD::TeleportPlayerNow 0x82DB8998 always enters PHYSICS_GROUND
// (SetPhysicsState(100) unless already there; the exit state is not read). ProcessOutput 0x82DB6EC0 sees the exit
// state 500 (PPI) and sets PhysOut_State +77 (PhysicsRequestsDismount, sk83 +0x4B) for 3 updates (counter
// HiLOD +1332, cleared by TeleportPlayerNow). The action graph's OnBoard.OnGround -> TeleportOffBoard (precondition
// PhysicsRequestsDismount) gives the motion graph OB_SpawnDismount + OffBoard; Motion.Dismount.Ground.SpawnDismount
// plays BR_SPAWN_DISMOUNT_INTO_STAND_0 (FOLLOW_ANIMATION_DATA, attribute OB_TRAJ) into OffBoard.OBGround.Locomotion,
// and OB_Traj takes the physics from PHYSICS_GROUND to BIPED_GROUND (H14), board in the hand (SkateboardController
// StartController: ANIMATED). Skate 1's TeleportPlayerNow enters the exit state it is given, so the mod leaves the
// exit at Skate 1's PHYSICS_GROUND, which is what retail enters too.
// With the mod switched off or for an on-board marker every hook answers "Skate 1 unchanged".

#include "glue/player.h"
#include "glue/ob_views.h"
#include "glue/mod_state.h"
#include "glue/access.h"
#include "offboard_hooks.h"
#include "entity/actor.h"
#include "physics/physicalplayer.h"
#include "sk8pc/log.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace Mods {
namespace OffBoard {

bool SessionMarkerRequestsDismount(Player &p, int state);   // glue/physics_hooks.cpp H12

namespace {

typedef rw::math::vpu::Matrix44Affine Matrix44Affine;
typedef rw::math::vpu::Vector3 Vector3;

// the use's teleport must finish within kArmedTimeout updates; retail requests the dismount for kSpawnRequestUpdates
enum { kArmedTimeout = 600, kSpawnRequestUpdates = 3 };

struct MarkerState
{
    bool candidateValid;               // H48 set: the transform handed to SetSessionMarker for an off-board set
    Matrix44Affine candidate;
    bool offBoard;                     // the stored marker was set off board (retail SessionMarker +5452 == 0)
    Matrix44Affine marker;
    const Player *armed;               // H48 use: the player whose teleport to armedPos exits off board (NULL: none)
    Vector3 armedPos;
    int armedAt;                       // his update count at the use
    bool spawned;                      // H49: the marker's teleport finished, its exit is off board (retail exit 500)
    int requestUpdates;                // retail HiLOD +1332: updates PhysicsRequestsDismount stays set
    const Player *requestPlayer;       // ... for this player
    int traceUpdates;                  // OFFBOARD_TRACE_MARKER: updates left to trace after an off-board respawn
};
MarkerState gMarker = {false, Matrix44Affine(), false, Matrix44Affine(), NULL, Vector3(0.0f, 0.0f, 0.0f), 0, false, 0, NULL, 0};

bool TraceOn()
{
    static int on = -1;
    if (on < 0)
        on = getenv("OFFBOARD_TRACE_MARKER") ? 1 : 0;
    return on != 0;
}

/// The player when the mod runs for it (data loaded, switched on, systems + states built).
Player *RunningPlayer(Player *p)
{
    return (p && p->hilod && p->systems && p->states && p->views && p->views->skeleton && Active()) ? p : NULL;
}

int StateOf(Player &p)
{
    ::Sk8::Physics::PhysicsState *s = Access::State(*p.hilod);
    return s ? (int)s->GetType() : 0;
}

float YawDeg(const Vector3 &z)
{
    return atan2f((float)z.GetX(), (float)z.GetZ()) * 57.29578f;
}

void Disarm(const char *why)
{
    if (gMarker.armed != NULL && why != NULL)
        sk8pc::Logf("[offboard] session marker respawn: %s\n", why);
    gMarker.armed = NULL;
    gMarker.spawned = false;
}

} // namespace

// H47 VerifySkatingSessionMarkerRules / ...ToUse
int SessionMarkerRule(const ::Sk8::Physics::PhysOut *physOut, bool use)
{
    Player *p = RunningPlayer(FindPlayerByPhysOut(physOut));
    if (!p)
        return -1;
    const int state = StateOf(*p);
    if (TraceOn() && !use && gMarker.traceUpdates > 0 && (--gMarker.traceUpdates > 840 || gMarker.traceUpdates % 15 == 0))
    {
        const Matrix44Affine &a2w = p->views->skeleton->mAnimToWorldTransform;
        sk8pc::Logf("[offboard] marker trace: state %d root %.3f,%.3f,%.3f yaw %.1f traj %d\n", state, (float)a2w.GetW().GetX(),
                    (float)a2w.GetW().GetY(), (float)a2w.GetW().GetZ(), YawDeg(a2w.GetZ()), (int)p->ppi.GetFlag(OBP::kPPI_mOB_Traj));
    }
    if (!IsModState(state))
        return -1;
    // RETAIL 0x8289B928: off board, set only in BIPED_GROUND; 0x828977A8: use in any off-board state
    return (use || state == kState_BipedGround) ? 1 : 0;
}

// H48 PlayerUI set
const Matrix44Affine *SessionMarkerTransform(const ::Sk8::Actor &actor)
{
    gMarker.candidateValid = false;
    Player *p = RunningPlayer(FindPlayerByActor(&actor));
    if (!p || !IsModState(StateOf(*p)))
        return NULL;
    // RETAIL (Actor respawn transform 0x82591DA8 -> 0x82591E30): off board (PhysOut_State +75) or wiping out, the
    // marker is PhysOut_Skeleton +432 (sk83 +0x1B0, the effective skeleton root matrix) as it is; on board the deck's
    // + 0.2 m up, as Skate 1's CalcRespawnTransform raises the deck's: the root is at the feet off board, and Skate 1's
    // VerifyPosition (BreadCrumbManager::IsPostionOk) line-tests down from the marker and missed the ground from there
    gMarker.candidate = p->skeleton.mEffectiveSkeletonRootMatrix;
    gMarker.candidate.SetW(gMarker.candidate.GetW() + Vector3(0.0f, 0.2f, 0.0f));
    if (TraceOn())
    {
        const Vector3 c = gMarker.candidate.GetW(), f = p->views->skeleton->mAnimToWorldTransform.GetW();
        sk8pc::Logf("[offboard] marker candidate %.3f,%.3f,%.3f yaw %.1f (feet %.3f,%.3f,%.3f yaw %.1f)\n", (float)c.GetX(), (float)c.GetY(),
                    (float)c.GetZ(), YawDeg(gMarker.candidate.GetZ()), (float)f.GetX(), (float)f.GetY(), (float)f.GetZ(),
                    YawDeg(p->views->skeleton->mAnimToWorldTransform.GetZ()));
    }
    gMarker.candidateValid = true;
    return &gMarker.candidate;
}

// H47 SetSessionMarker stored a marker
void SessionMarkerStored(const Matrix44Affine &marker)
{
    gMarker.offBoard = gMarker.candidateValid && memcmp(&marker, &gMarker.candidate, sizeof(Matrix44Affine)) == 0;
    gMarker.candidateValid = false;
    gMarker.marker = marker;
    if (DataLoaded())
        sk8pc::Logf("[offboard] session marker set %s at %.3f,%.3f,%.3f yaw %.1f\n", gMarker.offBoard ? "off board" : "on board",
                    (float)marker.GetW().GetX(), (float)marker.GetW().GetY(), (float)marker.GetW().GetZ(), YawDeg(marker.GetZ()));
}

// H48 PlayerUI use: the teleport to the marker was sent
void SessionMarkerUsed(const ::Sk8::Actor &actor, const Matrix44Affine &marker)
{
    Disarm(NULL);
    Player *p = RunningPlayer(FindPlayerByActor(&actor));
    const bool offBoard = gMarker.offBoard && p != NULL && memcmp(&marker.GetW(), &gMarker.marker.GetW(), sizeof(Vector3)) == 0;
    if (offBoard)
    {
        gMarker.armed = p;
        gMarker.armedPos = marker.GetW();
        gMarker.armedAt = p->s1Ppi ? p->s1Ppi->mUpdateCount : 0;
    }
    if (DataLoaded())
    {
        Player *q = FindPlayerByActor(&actor);
        const Vector3 at = (q && q->views && q->views->skeleton) ? q->views->skeleton->mAnimToWorldTransform.GetW() : Vector3(0.0f, 0.0f, 0.0f);
        sk8pc::Logf("[offboard] session marker used: respawn %s at %.3f,%.3f,%.3f (skater at %.3f,%.3f,%.3f, state %d)\n",
                    offBoard ? "off board" : "on board", (float)marker.GetW().GetX(), (float)marker.GetW().GetY(),
                    (float)marker.GetW().GetZ(), (float)at.GetX(), (float)at.GetY(), (float)at.GetZ(), (q && q->hilod) ? StateOf(*q) : 0);
    }
}

// H49 PhysState_Teleporting::FillPhysOut, once the reset transform is known (the teleport finishes this update)
void TeleportExitOffBoard(const ::Sk8::Physics::ProcessedPhysIn *ppi, const Matrix44Affine &resetTransform)
{
    Player *p = FindPlayerByPPI(ppi);
    if (p == NULL || gMarker.armed != p || gMarker.spawned)
        return;
    // the same place: Skate 1's teleport lifts the transform on its way (Actor::Teleport got +0.15 m in y), so the
    // horizontal position is compared and the height only roughly
    const Vector3 d = resetTransform.GetW() - gMarker.armedPos;
    const float dx = (float)d.GetX(), dy = (float)d.GetY(), dz = (float)d.GetZ();
    const int age = (p->s1Ppi ? p->s1Ppi->mUpdateCount : 0) - gMarker.armedAt;
    if (RunningPlayer(p) == NULL || dx * dx + dz * dz > 1.0e-4f || fabsf(dy) > 1.0f || age > kArmedTimeout)
    {
        Disarm("another teleport finished first: on board");
        return;
    }
    sk8pc::Logf("[offboard] player %d: marker teleport finished at %.3f,%.3f,%.3f, exit off board\n", p->id,
                (float)resetTransform.GetW().GetX(), (float)resetTransform.GetW().GetY(), (float)resetTransform.GetW().GetZ());
    gMarker.spawned = true;   // (FillPhysOut may run more than once before TeleportPlayerNow: once is enough)
    gMarker.requestUpdates = 0;
    gMarker.traceUpdates = TraceOn() ? 900 : 0;
}

// H12 (retail ProcessOutput 0x82DB6EC0): PhysOut_State PhysicsRequestsDismount for 3 updates once the off-board
// teleport has put him down (Skate 1's TeleportPlayerNow, like retail's, entered PHYSICS_GROUND)
bool SessionMarkerRequestsDismount(Player &p, int state)
{
    if (gMarker.armed == &p && gMarker.spawned && state != ::Sk8::Physics::PHYSICS_STATE_TELEPORTING)
    {
        sk8pc::Logf("[offboard] player %d: spawn dismount requested (state %d)\n", p.id, state);
        gMarker.requestUpdates = kSpawnRequestUpdates;
        gMarker.requestPlayer = &p;
        Disarm(NULL);
    }
    if (gMarker.requestPlayer != &p || gMarker.requestUpdates <= 0)
        return false;
    --gMarker.requestUpdates;
    return true;
}

} // namespace OffBoard
} // namespace Mods
