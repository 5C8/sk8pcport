// glue/physics_hooks.cpp - the physics hook entry points (offboard_hooks.h H07..H16, H20) on the player registry.
//
// Per frame (Skate 1's PhysicalPlayerHiLOD::Update1..5; sk83 stages in brackets):
//   H09 ProcessInput (Update1, after the ground position)    PPI reset, OBP::PhysOut_OffBoard -> PPI flags (lane B2 5.7), the
//                                                            off-board ground position (5.9), the sk83 attribute pass
//                                                            (ProcessAnimAttributes, 5.10), the anim side channel (5.13)
//   H13 / H14 (Update2 CalcSuggestedState)                   the OffBoard transitions (decomp statechanger.cpp)
//   H11 SetPhysicsState                                      SkateboardController::EnterNewPhysicsState; the mod's states
//   H10 AfterStateUpdate (Update3, after the state Update)   SkateboardController::Update (3b)
//   H10b PostStateUpdate (Update3 end)                       the state's PostUpdate (3c)
//   HC1 (Update4)                                            the off-board Skeleton::UpdatePostPhysics (glue/skeleton_frame.cpp)
//   H12 FillPhysOut (Update5, after the state's FillPhysOut)  the systems' FillPhysOut, Skate 1 -> view sync, audio
// Everything answers "Skate 1 unchanged" for unknown players, without the mod's data, or while the mod is switched off.

#include "offboard_hooks.h"
#include "glue/player.h"
#include "glue/player_systems.h"
#include "glue/ob_views.h"
#include "glue/ob_wipeout.h"
#include "glue/access.h"
#include "glue/mod_state.h"
#include "audio/ob_audio_glue.h"
#include "physics/physicalplayer.h"
#include "physics/states/biped_ground.h"
#include "physics/states/biped_air.h"
#include "physics/states/landingondeck.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "presentation/presentation.h"
#include <math.h>
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/skeleton/physicsskeletoncollision.h"
#include "physics/skeleton/physicsskeletonbody.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "entity/actor.h"
#include "anim/skateranim.h"
#include "anim/playbackdata.h"
#include "anim/animcmd/animsys.h"
#include "scaffold/singletons/thexallocator.h"
#include "sk8pc/log.h"
#include "sk8mods/sk8mods.h"
#include "scaffold/core/confman/consolevar.h"
#include "generated/attribsys/classes/physics_biped.h"
#include "generated/attribsys/classes/offboard_ext_physics_animation.h"
#include "generated/attribsys/classes/offboard_ext_physics_feet.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace Sk8 { namespace OB { namespace Physics { namespace PhysicsUtility {
rw::math::vpu::Matrix44Affine InterpolateMatrix44Affine(const rw::math::vpu::Matrix44Affine &a, const rw::math::vpu::Matrix44Affine &b,
                                                        const rw::math::vpu::VecFloat &t);   // 0x83100108 (glue/ob_externals_util.cpp)
} } } }

namespace Mods {
namespace OffBoard {

Player *AddPlayer(::Sk8::Physics::PhysicalPlayerHiLOD &hilod);   // glue/player.cpp
void RemovePlayer(Player *p);
void WorldStick(int playerId, float &x, float &z);                 // input/input_offboard.cpp (RETAIL OB_BipedWorldX / Z)
bool SessionMarkerRequestsDismount(Player &p, int state);        // glue/session_marker.cpp (RETAIL ProcessOutput 0x82DB6EC0)

typedef ::Sk8::Physics::PhysicalPlayerHiLOD HiLOD;

/// The mod's three phase-1 states of one player (pushing, 802, is phase 2).
struct PlayerStates
{
    OBP::PhysState_Biped_Ground *ground;
    OBP::PhysState_Biped_Air *air;
    OBP::PhysState_LandingOnDeck *landingOnDeck;
};

namespace {

/// Bring-up switch OFFBOARD_SKIP (bits): 1 SkateboardController::Update (H10), 2 attribute pass, 4 SyncPhysicsViews,
/// 8 EnterNewPhysicsState (H11), 16 the systems' FillPhysOut (H12), 32 all of H09, 64 no systems/states at H07,
/// 128 no views either.
unsigned Skip()
{
    static int s = -1;
    if (s < 0)
    {
        const char *e = getenv("OFFBOARD_SKIP");
        s = e ? atoi(e) : 0;
    }
    return (unsigned)s;
}

// PPI +0x9D0 (lane B2 open question 5): an Attrib instance whose layout bytes switch the squash check (+0x00), an
// Update1 option (+0x34) and the jump height override (+0x44). The class is not identified; the values are the ones
// sk83_na_m has at run time (read from the verifier's PPI +0x9D0 -> +4 -> layout in every off-board frame of the
// ob_lod / ob_air runs, 2026-11-22: +0x00 = 1, +0x34 = 0, +0x44 = 1).
bool MakeUnknownLayoutFlags(bool *flags)
{
    flags[0x00] = true;
    flags[0x44] = true;
    return true;
}
bool kUnknownLayoutFlags[0x48] = {};
const bool kUnknownLayoutFlagsSet = MakeUnknownLayoutFlags(kUnknownLayoutFlags);
const OBP::PPIWipeoutCheckRef kUnknownLayout = { NULL, kUnknownLayoutFlags };

::Sk8::OB::Physics::PhysicsState *ModState(Player &p, int state)
{
    PlayerStates *s = p.states;
    if (!s)
        return NULL;
    switch (state)
    {
    case kState_BipedGround: return s->ground;
    case kState_BipedAir: return s->air;
    case kState_LandingOnDeck: return s->landingOnDeck;
    default: return NULL;
    }
}

bool IsModStateObject(const Player &p, const ::Sk8::Physics::PhysicsState *state)
{
    const PlayerStates *s = p.states;
    return s && state && (state == s->ground || state == s->air || state == s->landingOnDeck);
}

/// OFFBOARD_TRACE_EVERY=<n>: trace period in updates (default 20).
int TraceEvery()
{
    static int n = -1;
    if (n < 0)
    {
        const char *e = getenv("OFFBOARD_TRACE_EVERY");
        n = (e && atoi(e) > 0) ? atoi(e) : 20;
    }
    return n;
}

/// Bring-up NaN detector (OFFBOARD_TRACE): the first non-finite skeleton part / board / root after each stage.
bool Finite(const rw::math::vpu::Vector3 &v)
{
    const float x = v.GetX(), y = v.GetY(), z = v.GetZ();
    return x == x && y == y && z == z && x - x == 0.0f && y - y == 0.0f && z - z == 0.0f;
}

void CheckFinite(Player &p, const char *stage)
{
    static int trace = -1;
    if (trace < 0)
        trace = getenv("OFFBOARD_TRACE") ? 1 : 0;
    if (!trace || p.id != 0 || p.nanReported)
        return;
    const char *what = NULL;
    int part = -1;
    if (!Finite(p.views->skeleton->mAnimToWorldTransform.wAxis))
        what = "skeleton anim-to-world";
    else if (!Finite(p.s1Skateboard->GetTransform().wAxis))
        what = "board transform";
    else
    {
        for (int i = 0; i < 24 && !what; ++i)
            if (!Finite(Access::SkelPartTransform(*p.s1Skeleton, i).wAxis))
            {
                what = "skeleton part";
                part = i;
            }
    }
    if (what)
    {
        p.nanReported = true;
        sk8pc::Logf("[offboard] NaN: %s (part %d) first seen after %s (update %d, state %d)\n", what, part, stage,
                    p.s1Ppi->mUpdateCount, (int)p.s1Ppi->mCurrentPhysicsState);
    }
}

/// The player when the mod runs for it (data loaded, switched on, systems + states built).
Player *Running(const HiLOD &hilod)
{
    Player *p = FindPlayer(&hilod);
    if (!p || !p->systems || !p->states || !Active())
        return NULL;
    return p;
}

int CurrentState(HiLOD &hilod)
{
    ::Sk8::Physics::PhysicsState *s = Access::State(hilod);
    return s ? (int)s->GetType() : 0;
}

/// Skate 1 PPI -> the sk83 view: the members Skate 1 has (type_map.tsv "have" rows) and its flags (ppi_flags_skate1).
void SyncPPIFromSkate1(Player &p)
{
    const ::Sk8::Physics::ProcessedPhysIn &s = *p.s1Ppi;
    OBP::ProcessedPhysIn &v = p.ppi;
    v.mSkateboardOrientation = s.mSkateboardOrientation;
    v.mDeckTransform = s.mDeckTransform;
    v.mEffectiveTransform = s.mEffectiveTransform;
    v.mVelocity = s.mVelocity;
    v.mGroundNormal = s.mGroundNormal;
    v.mGroundPosAllStates = s.mGroundPosAllStates;
    v.mUpVector = s.mUpVector;
    v.mCentreOfMass = s.mCentreOfMass;
    v.mCentreOfMassVelocity = s.mCentreOfMassVelocity;
    v.mCollisionHookToHips = s.mCollisionHookToHips;
    v.mTeleportExitState = s.mTeleportExitState;
    v.mNextPhysicsState = s.mNextPhysicsState;
    // mLastPhysicsState / mLastPhysicsCategory are the mod's own (sk83 semantics, see ProcessInput and SetPhysicsState)
    v.mPhysicsState = s.mCurrentPhysicsState;
    v.mPhysicsCategory = s.mPhysicsCategory;
    v.mPhysicsSurfaceType = (int)s.mPhysicsSurfaceType;
    v.mNumWheelsInContact = s.mNumWheelsInContact;
    v.mContactBoneID = s.mContactBoneID;
    v.mStateCount = s.mStateCount;
    v.mUpdateCount = s.mUpdateCount;
    v.mFramesSinceJump = s.mFramesSinceJump;
    v.mTimeDelta = s.mTimeDelta;
    v.mAnimPushSpeed = s.mAnimPushSpeed;
    v.mZSpeed = s.mZSpeed;
    v.mAbsBodySpeed = s.mAbsBodySpeed;
    v.mFlippedControlsScalar = s.mFlippedControlsScalar;
    v.mJumpStrength = s.mJumpStrength;
    v.mStateTimer = s.mStateTimer;
    v.mSlide = s.mSlide;
    v.mStartRevert = s.mStartRevert;
    v.mTrajCollisionTime = s.mTrajCollisionTime;
    // the grind investigation (the decomp's flattened names; Skate 1 keeps the struct; the flag word's
    // mHangPrimitiveExists bit 27 is not mirrored: Skate 1 has no such bit)
    v.mGrindInvestigation_mPrimitiveLocation = s.mGrindInvestigation.mPrimitiveLocation;
    v.mGrindInvestigation_mGrindDir = s.mGrindInvestigation.mGrindDir;
    v.mGrindInvestigation_mGrindType = (int)s.mGrindInvestigation.mGrindType;
    v.mGrindInvestigation_mIsGrindPossible = s.mGrindInvestigation.mIsGrindPossible;
    v.PutFlag(OBP::kPPI_mStartJump, s.mStartJump != 0);
    v.PutFlag(OBP::kPPI_mSkateboardFlipped, s.mSkateboardFlipped != 0);
    v.PutFlag(OBP::kPPI_mSkateboardOrientationValid, s.mSkateboardOrientationValid != 0);
    v.PutFlag(OBP::kPPI_mIsWipingOut, s.mIsWipingOut != 0);
    v.PutFlag(OBP::kPPI_mIsATruckInContact, s.mIsATruckInContact != 0);
    v.PutFlag(OBP::kPPI_mIsDeckInContact, s.mIsDeckInContact != 0);
    v.PutFlag(OBP::kPPI_mIsSkeletonInContact, s.mIsSkeletonInContact != 0);
    v.PutFlag(OBP::kPPI_mTrajectorySelectorReady, s.mTrajectorySelectorReady != 0);
    v.PutFlag(OBP::kPPI_mGrindJump, s.mGrindJump != 0);
    v.PutFlag(OBP::kPPI_mExternalPlayerResetActive, s.mExternalPlayerResetActive != 0);
    v.PutFlag(OBP::kPPI_mIsTeleportFinished, s.mIsTeleportFinished != 0);
    v.PutFlag(OBP::kPPI_mIsReverting, s.mIsReverting != 0);
    v.PutFlag(OBP::kPPI_mPhysicsRequestedTeleport, s.mPhysicsRequestedTeleport != 0);
    v.PutFlag(OBP::kPPI_mIsSkeletonInCollision, s.mIsSkeletonInCollision != 0);
    v.PutFlag(OBP::kPPI_mIsDoingChristAir, s.mIsDoingChristAir != 0);
    v.PutFlag(OBP::kPPI_mGrindIllegal, s.mGrindIllegal != 0);
    v.PutFlag(OBP::kPPI_mGrindStartIllegal, s.mGrindStartIllegal != 0);
    v.PutFlag(OBP::kPPI_mIsBodyFlipping, s.mIsBodyFlipping != 0);
    // PPI flag word 2 bit 3 mAnimIsMirrored: the animation plays mirrored (SkaterAnim mIsMirrored, which sk83's
    // AnimOutPhysIn carries; Skate 1's carries only mBoardIsFlipped = backwards != mirrored). Skate 1's mirror turns
    // the walking clips to face backwards, and sk83's off-board skeleton turns the anim-to-world transform by 180 deg
    // for it (Skeleton::GetEffectiveAnimToWorldTransform, the biped root update); it also picks the hand that holds
    // the board and the mirrored foot flags. Never set before: every mirrored layout (a regular skater, a goofy one
    // riding switch, e.g. after a respawn) walked backwards off the board.
    {
        ::Sk8::Skater::ISkaterAnim *anim = NULL;
        v.PutFlag(OBP::kPPI_mAnimIsMirrored, p.actor != NULL && p.actor->QueryInterface(&anim) && anim != NULL && anim->GetIsMirrored());
    }
}

/// Update2 and later need this frame's complete Skate 1 PPI (H09 runs in the middle of Update1).
void EnsurePPISynced(Player &p)
{
    if (!p.ppiSynced)
    {
        SyncPPIFromSkate1(p);
        p.ppiSynced = true;
        // sk83 Skeleton::ProcessData 0x82E94200 (listing at 0x82E943D8): after the trajectory transform, the anim
        // root's velocity in world space -> Skeleton +0x3F40 (the biped's target velocity while a cadence blend runs):
        // TransformVector(mTrajectoryTransform.w * (1 / PPI mTimeDelta), mAnimToWorldTransform). Skate 1's ProcessData
        // (which has run by now, Update2) computed this frame's trajectory transform.
        // Skate 1's ProcessData resets mTrajectoryTransform to identity ("the trajectory node's motion is not used");
        // sk83 keeps it: mNextTrajectoryTransform (identity at the end of each frame) * poseBuffer[trajectory bone],
        // i.e. this frame's root motion in anim space. The mod computes sk83's value; it is written into Skate 1's
        // member only in a mod state (on the board Skate 1's identity stays).
        OBP::Skeleton &sk = *p.views->skeleton;
        rw::math::vpu::Matrix44Affine traj = rw::math::vpu::GetMatrix44Affine_Identity();
        if (const ::Sk8::Physics::AnimOutPhysIn *a = Access::SkelAnimOutPhysIn(*p.s1Skeleton))
            traj = a->poseBuffer[sk.mTrajNodeBoneId];
        if (IsModState((int)p.s1Ppi->mCurrentPhysicsState))
            sk.mTrajectoryTransform = traj;
        const float dt = p.s1Ppi->mTimeDelta;
        if (dt > 0.0f)
        {
            const rw::math::vpu::Vector3 v = traj.wAxis * rw::math::vpu::VecFloat(1.0f / dt);
            sk.mBipedJobInput2 = rw::math::vpu::TransformVector(v, sk.mAnimToWorldTransform);
        }
    }
}

} // namespace

// ---- H07 / H08 -------------------------------------------------------------------------------------------------------

// H07 ctor, after the first SetPhysicsState: the player's side structure and, with the mod's data loaded, its views,
// systems and states (sk83 PhysicalPlayerHiLOD ctor 0x8309EBC0 builds them there).
void OnPlayerCreated(HiLOD &player)
{
    Player *p = AddPlayer(player);
    if (!p)
    {
        sk8pc::Logf("[offboard] player %d: registry full, stays Skate 1's\n", player.GetPlayerID());
        return;
    }
    if (Skip() & 128)
        return;
    CreatePhysicsViews(*p);
    if (DataLoaded() && !(Skip() & 64))
    {
        p->systems = CreatePlayerSystems(*p);
        if (p->systems)
        {
            PlayerStates *s = new PlayerStates;
            const OBP::PhysicsSystems &sys = p->systems->physicsSystems;
            s->ground = new OBP::PhysState_Biped_Ground(&p->ppi, p->views->skateboard, p->views->skeleton, sys);
            s->air = new OBP::PhysState_Biped_Air(&p->ppi, p->views->skateboard, p->views->skeleton, sys);
            s->landingOnDeck = new OBP::PhysState_LandingOnDeck(&p->ppi, p->views->skateboard, p->views->skeleton, sys);
            p->states = s;
            static bool logged = false;
            if (!logged && getenv("OFFBOARD_TRACE"))
            {
                logged = true;
                const Attrib::Gen::physics_biped attribs(0xD7EDBD362D7D2152ull, 0);
                const ::Sk8::PointNegGraphData16 &g = attribs.SpeedVsInput();
                sk8pc::Logf("[offboard] trace physics_biped SpeedVsInput min %.3f,%.3f max %.3f,%.3f x0..3 %.3f %.3f %.3f %.3f y0..3 %.3f %.3f %.3f %.3f eval(1)=%.3f JumpHeight=%.3f\n",
                            g.min_x, g.min_y, g.max_x, g.max_y, g.x[0], g.x[1], g.x[2], g.x[3], g.y[0], g.y[1], g.y[2], g.y[3],
                            g.Evaluate(1.0f), attribs.JumpHeight());
            }
        }
    }
    sk8pc::Logf("[offboard] player %d created (%s)\n", player.GetPlayerID(),
                p->states ? "OffBoard views, systems and states built" : "registered; mod data not loaded");
}

// H08 dtor, first statement.
void OnPlayerDestroyed(HiLOD &player)
{
    Player *p = FindPlayer(&player);
    if (!p)
        return;
    if (PlayerStates *s = p->states)
    {
        if (IsModStateObject(*p, Access::State(player)))
            Access::State(player) = NULL;   // Skate 1's dtor deletes only its own states
        delete s->ground;
        delete s->air;
        delete s->landingOnDeck;
        delete s;
        p->states = NULL;
    }
    DestroyPlayerSystems(p->systems);
    p->systems = NULL;
    DestroyPhysicsViews(*p);
    RemovePlayer(p);
}

// ---- H09 Update1_ProcessInput (lane B2 section 5, the OffBoard part) ------------------------------------------------
namespace {
/// sk83 Skeleton::UpdateLandingOnSkateboardAdjust 0x82E747D8 (src/skel/skeleton_frame_offboard.cpp) on Skate 1's skeleton.
void UpdateLandingOnSkateboardAdjust(Player &p)
{
    using namespace rw::math::vpu;
    ::Sk8::Physics::Skeleton &s1 = *p.s1Skeleton;
    OBP::ProcessedPhysIn &ppi = p.ppi;
    // only while falling (the centre of mass moving down; Skate 1 keeps no velocity: this frame's step)
    if (getenv("OFFBOARD_TRACE"))
        sk8pc::Logf("[offboard] landing adjust check comDy=%.4f flip=%d\n", (float)(Access::SkelCentreOfMass(s1).GetY() - Access::SkelCentreOfMassPrev(s1).GetY()),
                    ppi.GetFlag(OBP::kPPI_mLandOnSkateboardFlipBoard));
    if (!((Access::SkelCentreOfMass(s1).GetY() - Access::SkelCentreOfMassPrev(s1).GetY()) < 0.0f))
        return;
    if (ppi.GetFlag(OBP::kPPI_mLandOnSkateboardFlipBoard) && !(Skip() & 0x400))   // 0x400: experiment, adjust when flipped too
        return;

    const float timeToLand = ppi.mOB_TimeToLand;
    const Matrix44Affine animBoard = Access::SkelAnimBoardVolume(s1);
    const Matrix44Affine &worldToAnim = Access::SkelWorldToAnim(s1);

    // the physics deck in animation space. Session 37 (user: "when i throw board to the ground then jump on top of it
    // the skater instead of getting onboard teleports upwards in the sky"): sk83 / retail run this in
    // Skeleton::ProcessData, after the update's PPI is filled. Here (H09) Skate 1's PPI deck is not written yet: Update1
    // starts with ProcessedPhysIn::Reset (identity) and Skateboard::PrepareToolkitInput writes the deck part's transform
    // later in the update. The identity deck put the deck's anim-space height at -(root height): wherever the world is
    // below y = 0 the animated board was lifted to it (the user's park, y -63: 62 m), and the mount (803 -> 100) placed
    // the skater from that board 50+ m up; above y = 0 the lift never fired but the board blended to the world axes.
    // So the deck is read from the board body as PrepareToolkitInput will (Part(DECK), last physics step's result).
    // OFFBOARD_TEST_OLDLODADJ=1: the PPI value as before (A / B).
    static const bool oldDeck = getenv("OFFBOARD_TEST_OLDLODADJ") != NULL;
    const ::Sk8::Physics::SkateboardBody *deckBody = p.s1Skateboard ? Access::BoardBody(*p.s1Skateboard) : NULL;
    const Matrix44Affine deck = (deckBody && !oldDeck) ? Matrix44Affine(deckBody->GetAssembly()->Part(::Sk8::Physics::SkateboardBody::DECK).GetTransform())
                                                       : ppi.mDeckTransform;
    Matrix44Affine target = Mult(deck, worldToAnim);
    // the deck offset (PPI +0x360) in animation space, horizontal only; lifted to the deck when the deck is above
    const Vector3 deckOffset = *reinterpret_cast<const Vector3 *>(reinterpret_cast<const char *>(&ppi) + 0x360);
    Vector3 offset = TransformVector(deckOffset, worldToAnim);
    offset.SetY(VecFloat(0.0f));
    const float animBoardY = animBoard.GetW().GetY();
    const float deckY = target.GetW().GetY();
    if (deckY > animBoardY)
        offset.SetY(VecFloat(deckY - animBoardY));
    target.SetW(animBoard.GetW() + offset);

    static const Attrib::Gen::offboard_ext_physics_animation ext(0xD7EDBD362D7D2152ull, 0);   // Skate 1 COLLECTION_KEY_DEFAULT
    const float blend = ext.LandingOnDeckBLendVsTime().Evaluate(timeToLand);

    const Matrix44Affine blended = ::Sk8::OB::Physics::PhysicsUtility::InterpolateMatrix44Affine(animBoard, target, VecFloat(blend));
    Matrix44Affine adjust = Mult(InverseOfMatrixWithOrthonormal3x3(animBoard), blended);
    const float adjustY = adjust.GetW().GetY();
    const float sign = -1.0f;   // kbLOD_NegateY (0x833BF2B8, default on)
    Vector3 w = adjust.GetW();
    w.SetY(VecFloat(0.0f));
    adjust.SetW(w);
    Access::SkelSetSkateboardOffset(s1, adjust, sign * adjustY, 15.0f);   // kLandingAdjustFramesToBlendAwayOffset default
    if (getenv("OFFBOARD_TRACE"))
        sk8pc::Logf("[offboard] landing adjust ttl=%.3f blend=%.3f animBoard=%.3f,%.3f,%.3f target=%.3f,%.3f,%.3f adjust=%.3f,%.3f,%.3f deckAnimY=%.3f deckY=%.3f\n",
                    timeToLand, blend, (float)animBoard.GetW().GetX(), (float)animBoard.GetW().GetY(), (float)animBoard.GetW().GetZ(),
                    (float)target.GetW().GetX(), (float)target.GetW().GetY(), (float)target.GetW().GetZ(),
                    (float)adjust.GetW().GetX(), adjustY, (float)adjust.GetW().GetZ(), deckY, (float)deck.GetW().GetY());
}

/// Session 38c (user, carrying: "still the grab isn't aligned properly with the board"): the board hand as the
/// presentation draws it. The off-board clips keep Skate 3's bone translations (the anim / physics pose has Skate 3's
/// arm), but SkaterPresentation draws only the bones' rotations on Skate 1's rig_Tpose bone lengths (the hips and the
/// board keep their translations): the drawn wrist sits 10-30 mm from the animated one (carry clips; Skate 1's upper arm
/// is 28 mm shorter, its forearm 12 mm longer), and the hand mesh with it, so the board, placed at the animated wrist,
/// hung beside the drawn hand. Here: the animated hand bone's rotation, at the position Skate 1's rig gives it from the
/// hips (each bone = its parent + the parent's rotation of its rig_Tpose translation). False until the skater's rig is
/// read (its playback data's rig_Tpose, the bind pose SkaterAnim uses).
bool DrawnHandBone(Player &p, int handBone, const rw::math::vpu::Matrix44Affine *pose, rw::math::vpu::Matrix44Affine &out)
{
    using namespace rw::math::vpu;
    enum { kMaxBones = 64 };
    struct Rig { const void *pbd; int nb; int parent[kMaxBones]; float t[kMaxBones][3]; };
    static Rig rig = { NULL, 0 };
    ::Sk8::Skater::ISkaterAnim *ia = NULL;
    if (p.actor == NULL || !p.actor->QueryInterface(&ia) || ia == NULL)
        return false;
    const ::Anim::PlaybackData *pbd = static_cast<const ::Sk8::Skater::SkaterAnim *>(ia)->GetPlaybackData();
    if (pbd == NULL)
        return false;
    if (rig.pbd != pbd)
    {
        rig.pbd = NULL;
        const ::Anim::HierarchyData *hir = pbd->GetSkeleton();
        const ::Anim::DataHeaderSt *bind = pbd->GetPose("rig_Tpose");
        const int nb = hir ? (int)hir->GetNbBones() : 0;
        if (bind == NULL || nb <= 0 || nb > kMaxBones)
            return false;
        ::Anim::AnimCmd::FetchSys *fs = pbd->GetFetchSys();
        xcore::XVectorPtr<AnimCmdSys::SQTExt> sqt =
            TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<AnimCmdSys::SQTExt>(nb, "OffBoard rig_Tpose");
        fs->GetSQTsForPose(fs->GetPoseGuid(bind), sqt);
        for (int b = 0; b < nb; ++b)
        {
            rig.parent[b] = hir->GetParent(b);
            rig.t[b][0] = (float)sqt[b].mTrans.GetX();
            rig.t[b][1] = (float)sqt[b].mTrans.GetY();
            rig.t[b][2] = (float)sqt[b].mTrans.GetZ();
        }
        TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(sqt);
        rig.nb = nb;
        rig.pbd = pbd;
    }
    if (handBone < 0 || handBone >= rig.nb)
        return false;
    // the chain from the hand up to the hips (the bone under the trajectory root, drawn at its own translation)
    int chain[kMaxBones];
    int n = 0;
    for (int b = handBone; b >= 0 && rig.parent[b] > 0 && n < kMaxBones; b = rig.parent[b])
        chain[n++] = b;
    if (n == 0 || n == kMaxBones)
        return false;
    Vector3 pos = pose[rig.parent[chain[n - 1]]].GetW();
    for (int i = n - 1; i >= 0; --i)
    {
        const int b = chain[i];
        pos = pos + TransformVector(Vector3(rig.t[b][0], rig.t[b][1], rig.t[b][2]), pose[rig.parent[b]]);
    }
    out = pose[handBone];
    out.SetW(pos);
    return true;
}

/// RETAIL Skeleton::UpdateOffboardAdjust 0x82BD8F10 (sk83 0x82E805D0, src/skel reference; session 38, user: "when skater
/// picks the board the board and hand doesn't align"). Off board (not LandingOnDeck) the animated board follows the
/// animated hand that holds it: the offset is the hand bone relative to its "_Reparented" IK target (the hand as the
/// animation parents it to the board, SkeletonIK 0x82BF1A78), so the board's hand point sits on the skater's real
/// animated hand; the left hand when the animation is mirrored (HoldSkateboard's rule). Retail runs it every update off
/// board in Skeleton::ProcessData, before the landing-on-deck adjust (which then overrides it). It was never ported: the
/// board followed the clip's board bone, placed for Skate 3's arm lengths, while the hand is drawn with Skate 1's. Held,
/// the hand drive hid most of it (8-25 mm, session 34); while picking up (the dismount clips bend the arm, the retrieve
/// clips reach out) the board hung 0.1-0.3 m beside the hand. OFFBOARD_TEST_NOHANDADJUST=1: not run (A / B).
void UpdateOffboardAdjust(Player &p)
{
    using namespace rw::math::vpu;
    static const bool off = getenv("OFFBOARD_TEST_NOHANDADJUST") != NULL;
    static const bool trace = getenv("OFFBOARD_TRACE_PICKUP") != NULL;   // test only
    const OBP::ProcessedPhysIn &ppi = p.ppi;
    const int state = (int)ppi.mPhysicsState;
    if (!IsModState(state) || state == kState_LandingOnDeck)
        return;
    ::Sk8::Physics::Skeleton &s1 = *p.s1Skeleton;
    // Session 38c: the target is the hand as drawn (Skate 1's arm), so the drawn hand holds the board where the
    // animation's hand holds it. OFFBOARD_TEST_ANIMHAND=1: the animated hand (Skate 3's arm; session 38).
    static const bool animHand = getenv("OFFBOARD_TEST_ANIMHAND") != NULL;
    const bool leftHand = ppi.GetFlag(OBP::kPPI_mAnimIsMirrored);
    Matrix44Affine adjust = Access::SkelHandToIKTarget(s1, leftHand);
    Matrix44Affine drawnHand;
    if (!animHand && DrawnHandBone(p, Access::SkelIKHandBone(s1, leftHand), Access::SkelAnimOutPhysIn(s1)->poseBuffer, drawnHand))
        adjust = Mult(InverseOfMatrixWithOrthonormal3x3(Access::SkelIKTargetPose(s1, leftHand)), drawnHand);
    if (trace && p.id == 0)
    {
        // the target (the animation's grip point) in the animated board's frame: where the hand belongs on the deck
        typedef ::Sk8::Physics::SkeletonData SD;
        const bool left = ppi.GetFlag(OBP::kPPI_mAnimIsMirrored);
        const Matrix44Affine *pose = Access::SkelAnimOutPhysIn(s1)->poseBuffer;
        const Matrix44Affine &b = pose[Access::SkeletonData(s1).GetBoneId(SD::PART_SKATEBOARD_ROOT)];
        const Vector3 d = Access::SkelIKTargetPose(s1, left).GetW() - b.GetW();
        sk8pc::Logf("[offboard] handadjust u=%d st=%d mir=%d off=%d w=%.3f,%.3f,%.3f T=%.3f,%.3f,%.3f\n", (int)ppi.mUpdateCount, state,
                    (int)left, (int)off, (float)adjust.GetW().GetX(), (float)adjust.GetW().GetY(), (float)adjust.GetW().GetZ(),
                    (float)Dot(d, Normalize(b.GetX())), (float)Dot(d, Normalize(b.GetY())), (float)Dot(d, Normalize(b.GetZ())));
    }
    if (off)
        return;
    Access::SkelSetSkateboardOffset(s1, adjust, adjust.GetW().GetY(), 15.0f);   // kLandingAdjustFramesToBlendAwayOffset (retail 15)
}
} // namespace

// OFFBOARD_TRACE_PICKUP (test only, glue/carry_gesture.cpp): the drawn hand of a pose buffer.
bool TraceDrawnHandBone(Player &p, int handBone, const rw::math::vpu::Matrix44Affine *pose, rw::math::vpu::Matrix44Affine &out)
{
    return DrawnHandBone(p, handBone, pose, out);
}

// Session 27b: the tipslide contact tolerance for the off-board drop-in hand-over. Skate 1's GrindInvestigator::CheckForTipslide
// takes the coping only within kContactDist_Tipslide (0.05 m) of the deck plane (IsWithinDistToDeck); at the release the
// retail DROPIN_STAND_OUT pose leaves the deck plane 0.053..0.059 m over the coping (S27_DIAG trace: tip hit, "dist
// reject"), so depending on the start distance / stance the board was not caught (bounce, fall, a backslash on the way
// down; caught at 1.5 m, the tipslide was lost again on its second update). While a player's off-board drop-in release
// waits for its coping grind and through that grind (dropInLatch), its investigation (GrindManager::Update,
// later in this Update1) uses kDropInContactDist; every other player and update sees Skate 1's own value. The console
// variable is global, so it is set here for each player before its own investigation runs (the stages run player by
// player: World::Update1PhysicalProcessInput).
static const float kDropInContactDist = 0.08f;
// Skate 1's own variable (grindinvestigator.cpp), linked by name like every cVarRef: a namespace-scope static, so the
// console variable manager links it at start-up (a function-local one is never linked).
static cVarFloatRef sContactDist("Physics_States_Tipslide", "kContactDist_Tipslide", "Contact Dist", 0.05f, 0.0f, 1.0f, NULL);
void SetDropInContactTolerance(const Player *p)
{
    static float sSkate1Value = -1.0f;
    static bool sWide = false;
    const bool wide = p != NULL && p->dropInLatch && Active() && !getenv("OFFBOARD_TEST_NO_DROPIN_CONTACT");
    if (wide == sWide)
        return;
    if (wide)
    {
        sSkate1Value = sContactDist;   // whatever Skate 1 (or its console) has now
        sContactDist.Set(kDropInContactDist);
    }
    else
        sContactDist.Set(sSkate1Value);
    sWide = wide;
}

void ProcessInput(HiLOD &player)
{
    SetDropInContactTolerance(FindPlayer(&player));
    // TEST ONLY (OFFBOARD_TEST_OFF_AFTER=n): switch the mod off after n updates off the board, as the MODS page does
    if (const char *offAfter = getenv("OFFBOARD_TEST_OFF_AFTER"))
    {
        static int offBoardUpdates = 0;
        Player *q = FindPlayer(&player);
        if (q && q->id == 0 && IsModState(CurrentState(player)) && Active() && ++offBoardUpdates == atoi(offAfter))
        {
            sk8pc::Logf("[offboard] TEST: switching the mod off while off the board\n");
            ::sk8mods::SetEnabled("offboard", false);
        }
    }
    // TEST ONLY (OFFBOARD_TEST_RESPAWN="n[:L|R[:yaw]],..."): Skate 1's respawn after a bail (SkaterManager
    // Command_PlayerTeleport: SpawnFootForwardStance, then Actor::Teleport) when player 0 has spent n updates on the board's
    // ground (PHYSICS_GROUND, counted from the start), at its own place turned by yaw degrees, with that foot forward.
    if (getenv("OFFBOARD_TEST_REGULAR"))
    {
        // TEST ONLY: player 0 rides regular (natural stance REGULAR, its natural foot-forward layout)
        static bool done = false;
        Player *q = FindPlayer(&player);
        ::Sk8::Skater::ISkaterAnim *ia = NULL;
        if (!done && q && q->id == 0 && q->actor && q->actor->QueryInterface(&ia) && ia)
        {
            done = true;
            Access::TestSetNaturalStance(*static_cast< ::Sk8::Skater::SkaterAnim *>(ia), ::Sk8::Skater::REGULAR);
            sk8pc::Logf("[offboard] TEST: player 0 rides regular\n");
        }
    }
    if (const char *respawns = getenv("OFFBOARD_TEST_RESPAWN"))
    {
        static int groundUpdates = 0;
        Player *q = FindPlayer(&player);
        if (q && q->id == 0 && q->actor && q->views && q->views->skeleton &&
            CurrentState(player) == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND)
        {
            ++groundUpdates;
            for (const char *t = respawns; t && *t; t = strchr(t, ',') ? strchr(t, ',') + 1 : NULL)
            {
                if (atoi(t) != groundUpdates)
                    continue;
                const char *f = strchr(t, ':');
                const char *end = strchr(t, ',');
                const bool right = f && (!end || f < end) && (f[1] == 'R' || f[1] == 'r');
                const char *y = f && (!end || f < end) ? strchr(f + 1, ':') : NULL;
                const float yaw = (y && (!end || y < end)) ? (float)atof(y + 1) * 0.0174532925f : 0.0f;
                rw::math::vpu::Matrix44Affine xf = q->views->skeleton->mAnimToWorldTransform;
                const rw::math::vpu::Vector3 x = xf.GetX(), z = xf.GetZ();
                const float c = cosf(yaw), s = sinf(yaw);
                xf.SetX(rw::math::vpu::Vector3((float)x.GetX() * c + (float)x.GetZ() * s, (float)x.GetY(), -(float)x.GetX() * s + (float)x.GetZ() * c));
                xf.SetZ(rw::math::vpu::Vector3((float)z.GetX() * c + (float)z.GetZ() * s, (float)z.GetY(), -(float)z.GetX() * s + (float)z.GetZ() * c));
                sk8pc::Logf("[offboard] TEST: respawn after %d ground updates, foot forward %s, turned %.0f deg\n", groundUpdates,
                            right ? "right" : "left", yaw * 57.29578f);
                q->actor->SpawnFootForwardStance(right ? ::Sk8::Skater::FOOTFORWARD_RIGHT : ::Sk8::Skater::FOOTFORWARD_LEFT);
                q->actor->Teleport(xf);
            }
        }
    }
    // TEST ONLY (OFFBOARD_TEST_TELEPORT="n:x:y:z:heading"): as the respawn above, but to the world position x, y, z facing
    // heading degrees (0 = +z, 90 = +x), after n ground updates (session 35: the gate / narrow-passage runs).
    if (const char *tp = getenv("OFFBOARD_TEST_TELEPORT"))
    {
        static int groundUpdates = 0;
        Player *q = FindPlayer(&player);
        if (q && q->id == 0 && q->actor && q->views && q->views->skeleton &&
            CurrentState(player) == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND && ++groundUpdates == atoi(tp))
        {
            float v[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            const char *f = tp;
            for (int i = 0; i < 4 && f; ++i)
            {
                f = strchr(f, ':');
                if (f)
                    v[i] = (float)atof(++f);
            }
            const float h = v[3] * 0.0174532925f;
            rw::math::vpu::Matrix44Affine xf = rw::math::vpu::GetMatrix44Affine_Identity();
            xf.SetX(rw::math::vpu::Vector3(cosf(h), 0.0f, -sinf(h)));
            xf.SetZ(rw::math::vpu::Vector3(sinf(h), 0.0f, cosf(h)));
            xf.SetW(rw::math::vpu::Vector3(v[0], v[1], v[2]));
            sk8pc::Logf("[offboard] TEST: teleport to %.2f,%.2f,%.2f heading %.0f deg\n", v[0], v[1], v[2], v[3]);
            q->actor->Teleport(xf);
        }
    }
    Player *p = Running(player);
    if (!p)
    {
        // MOD_DESIGN 3.2: switched off while off the board -> Skate 1's own respawn path puts him back on the board
        // (Actor::Teleport: next update the PPI teleport flag makes CalcSuggestedState return TELEPORTING).
        Player *q = FindPlayer(&player);
        if (q && q->states && q->actor && IsModState(CurrentState(player)) && !q->teleportRequested)
        {
            q->teleportRequested = true;
            ::rw::math::vpu::Matrix44Affine xf = q->views->skeleton->mAnimToWorldTransform;
            sk8pc::Logf("[offboard] player %d: mod switched off off the board -> teleport back onto the board\n", player.GetPlayerID());
            q->actor->Teleport(xf);
        }
        return;
    }
    p->teleportRequested = false;
    CheckFinite(*p, "Update5 + the next Update1 up to H09");
    // OFFBOARD_TRACE: the 40 updates after leaving a mod state (landing on the deck / mounting evidence)
    if (getenv("OFFBOARD_TRACE") && p->id == 0)
    {
        static int sinceMod = 1000;
        const int st = CurrentState(player);
        sinceMod = IsModState(st) ? 0 : sinceMod + 1;
        if ((sinceMod > 0 && sinceMod < 40) || st == kState_LandingOnDeck)
        {
            const ::Sk8::Physics::Skeleton &s1 = *p->s1Skeleton;
            const rw::math::vpu::Vector3 a2w = p->views->skeleton->mAnimToWorldTransform.wAxis;
            const rw::math::vpu::Vector3 com = Access::SkelCentreOfMass(*p->s1Skeleton);
            sk8pc::Logf("[offboard] post-mod st=%d since=%d maxDisp=%.3f a2w=%.3f,%.3f,%.3f com=%.3f,%.3f,%.3f\n", st, sinceMod,
                        Access::SkelMaxDisplacement(s1), (float)a2w.GetX(), (float)a2w.GetY(), (float)a2w.GetZ(),
                        (float)com.GetX(), (float)com.GetY(), (float)com.GetZ());
        }
    }
    if (Skip() & 32)
        return;
    OBP::ProcessedPhysIn &ppi = p->ppi;
    const OBP::PhysOut_OffBoard &ob = p->offBoard;   // last frame's off-board output

    // sk83 PPI Reset 0x82E9EF80 (the flag words)
    for (int w = 0; w < 5; ++w)
        ppi.mFlags[w] = 0;
    ppi.mFlagsWord5 = 0;
    // ... and the per-frame attribute fields with their Reset values (listing 0x82E9F320..0x82E9F510: zero, except
    // +0xB24 = -1 and +0xB2C / +0xB30 (TurnScale / MagScale) = 1); the attribute pass below overwrites what is present
    {
        const rw::math::vpu::Vector3 zero(0.0f, 0.0f, 0.0f);
        ppi.mBoardAdjustDirection = 0;
        ppi.mJumpAdjustX = ppi.mJumpAdjustZ = ppi.mTransitionInput = ppi.mBodySpin = 0.0f;
        ppi.mCompression = ppi.mSpin = ppi.mTurn = ppi.mOB_Turn = ppi.mOB_Unk_A58 = 0.0f;
        ppi.mLeftFootIkInfluence = ppi.mRightFootIkInfluence = ppi.mOffBoardLookAtX = ppi.mOffBoardLookAtY = 0.0f;
        ppi.mRawTurn = ppi.mHardTurn = ppi.mBalance = ppi.mPush = ppi.mFootBrake = 0.0f;
        ppi.mMoveObjectZ = ppi.mMoveObjectX = ppi.mMoveObjectRot = 0.0f;
        ppi.mGrindTranslation = ppi.mGrindStabilityNudge = ppi.mGrindUpDown = ppi.mGrindGrabLooseEndHeight = 0.0f;
        ppi.mPhysBodySpin = ppi.mWorldGrabY = ppi.mWorldGrabZ = ppi.mWipeoutControlX = ppi.mWipeoutControlY = 0.0f;
        ppi.mOB_JumpX = ppi.mOB_JumpZ = 0.0f;
        ppi.mOB_InputDirection = zero;
        ppi.mOB_LandingParams = zero;
        ppi.mOB_Unk_B20 = 0.0f;
        ppi.mOB_Unk_B24 = -1.0f;
        ppi.mOB_Unk_B28 = 0.0f;
        ppi.mOB_Unk_B2C = 1.0f;
        ppi.mOB_Unk_B30 = 1.0f;
        ppi.mWipeoutGestureStickX = ppi.mWipeoutGestureStickY = ppi.mBodyAdjustX = ppi.mBodyAdjustZ = 0.0f;
    }
    // RETAIL (Skate 3 TU default.xex): OB_BipedWorldX / Z (PPI +2692 / +2688), the world stick the stick mapper reads.
    // Retail routes the intents through graph attributes; the mod's graph is sk83's, so they come from the listener.
    WorldStick(p->id, ppi.mOB_BipedWorldX, ppi.mOB_BipedWorldZ);

    if (!(Skip() & 4))
        SyncPhysicsViews(*p);
    PumpPredictions();
    ppi.mOB_SquashCheckFlag = &kUnknownLayout;
    // step 1 (sk83 Update1 start): the ground analyzer ages its result and collects last frame's queries
    // (0x83077060 on HiLOD+0x734) and the landing manager's per-frame tick (0x830513D8 on +0x730).
    // StartSkeletonLineTests 0x83098920 is not decompiled (PORT-FIX: no skeleton line tests).
    p->systems->offboardGroundAnalyzer->Update();
    p->systems->landingOnDeckManager->Tick();
    // the trajectory selector's per-frame sync (0x8304D440 Tick, called by PhysicalPlayerHiLOD 0x83098648): reads
    // the predictions its Launch queued (PumpPredictions above delivered them) and marks the result ready
    p->systems->offboardTrajectorySelector->Tick();
    SyncPPIFromSkate1(*p);
    p->ppiSynced = false;
    // sk83 Update1 (0x8309CB48): last state = current state (PhysOut State +0x10) and last category = category at the
    // start of every update; SetPhysicsState then puts the old state there when the state changes. Biped::GetLaunchInfo
    // picks the launch kind from these (off board -> the standing-jump speed sqrt(2 g JumpHeight); with Skate 1's stale
    // values it took the from-ground runout launch and jumped ~1 m/s slower).
    {
        const int current = CurrentState(player);
        ppi.mLastPhysicsState = static_cast< ::Sk8::Physics::ePhysicsState>(current);
        ppi.mLastPhysicsCategory = ::Sk8::OB::Physics::PhysicsState::GetPhysicsCategory(static_cast< ::Sk8::Physics::ePhysicsState>(current));
    }

    // step 4: LandingOnDeckManager::GetDeckOffset 0x83051410 -> PPI +0x360 (read by the landing adjust below)
    *reinterpret_cast<rw::math::vpu::Vector3 *>(reinterpret_cast<char *>(&ppi) + 0x360) = p->systems->landingOnDeckManager->GetDeckOffset();

    // step 7: OBP::PhysOut_OffBoard -> PPI, the physics half of the OffBoard flags
    ppi.PutFlag(OBP::kPPI_mIsGrabbingObject, ob.mIsGrabbingObject);
    ppi.PutFlag(OBP::kPPI_mOB_OnGround, ob.mTimeToLand <= 0.0f);
    ppi.PutFlag(OBP::kPPI_mOB_BoardIsHeld, ob.mIsHoldingSkateboard);
    ppi.PutFlag(OBP::kPPI_mOB_OnDeck, ob.mHasLandedOnDeck);
    ppi.PutFlag(OBP::kPPI_mOB_CanLandOnSkateboard, ob.mCanLandOnSkateboard);
    ppi.mOB_TimeToLand = ob.mTimeToLand;
    ppi.PutFlag(OBP::kPPI_mLandOnSkateboardFlipBoard, ob.mLandingFacingBackwards);
    ppi.mOB_BodyVelocity = ob.mAirComVelocity;
    ppi.PutFlag(OBP::kPPI_W4_OB_IsLeavingGround, ob.mIsLeavingGround);

    // step 9: off board the ground position is the skeleton's anim-to-world origin; the time off board
    if (IsModState(CurrentState(player)))
    {
        Access::GroundPosAllStates(player) = p->views->skeleton->mAnimToWorldTransform.wAxis;
        p->timeOffBoard += 1.0f / 60.0f;
    }
    else
    {
        p->timeOffBoard = 0.0f;
    }
    ppi.mTimeOffboard = p->timeOffBoard;
    ppi.mEffectiveAnimTransform = p->views->skeleton->GetEffectiveAnimToWorldTransform();   // step 9: PPI +0xC0
    ppi.mGroundPosAllStates = Access::GroundPosAllStates(player);

    // step 10: the sk83 attribute pass (Skeleton::ProcessAnimAttributes 0x82E8DFF8) into the sk83 PPI view
    if (p->views->animOutPhysIn != NULL && !(Skip() & 2))
        p->views->skeleton->ProcessAnimAttributes(&ppi, &p->views->animOut);

    // step 13 + the anim side channel (graph lane: AirDismounting / OffboardBodyTweakBlend)
    Player::AnimSideChannel &a = p->anim;
    if (a.airDismountRevert)
        ppi.PutFlag(OBP::kPPI_mIsDoingAirDismountRevert, true);
    a.airDismountRevert = false;
    if (a.airBodyTweaking)
        ppi.PutFlag(OBP::kPPI_W4_IsAirBodyTweaking, true);
    if (a.airBodyTweakAbort)
    {
        ppi.PutFlag(OBP::kPPI_mAnimRequestsWipeout, true);
        a.airBodyTweakAbort = false;
    }

    // sk83 Skeleton::ProcessData 0x82E94200, the OffBoard fragment that replaces Skate 1's UpdateGrindAirAdjust: while
    // the skater can land on the board and is not on it yet, the animated board blends onto the physics deck
    // (UpdateLandingOnSkateboardAdjust 0x82E747D8, src/skel reference). Run here because every input is this frame's
    // already; Skate 1's ProcessData then applies the offset (UpdateSkateboardOffsetTransform) and, once on the board,
    // blends it away over kLandingAdjustFramesToBlendAwayOffset frames, so the on-board anim-to-world (anim board at the
    // deck) continues the landing pose instead of jumping.
    UpdateOffboardAdjust(*p);
    if (!(Skip() & 0x200) && ppi.GetFlag(OBP::kPPI_mOB_CanLandOnSkateboard) && !ppi.GetFlag(OBP::kPPI_mOB_OnDeck))
        UpdateLandingOnSkateboardAdjust(*p);

    // the off-board PhysOut block is rebuilt every frame by the states and systems (sk83 resets PhysOut in Update1)
    memset(&p->offBoard, 0, sizeof(p->offBoard));
}

// ---- H13 / H14 CalcSuggestedState (decomp statechanger.cpp 0x8306D158, the OffBoard branches) ------------------------
// RETAIL PhysState_PhysicsGround::Enter 0x82D37538 (sk83 0x8301DAB0), the branch for PPI mLastPhysicsState == 503
// (LANDINGONDECK): the in-plane part (minus its component along PPI mUpVector) of the skater's centre-of-mass velocity
// relative to the board, PPI +608 - +400, times the board mass (PPI +2660, sk83 +0xA40 = Skate 1 mSkateboardMass) and
// physics_feet LandingOnDeckEffectScalar (retail layout +284 / sk83 +292, 0.8), divided by the frame time 1/60 (sk83
// 0x823E1254 / retail 0x820849C8), is added as skateboard force type 19 at the deck point (0, LandingOnDeckOffset
// (+280 / +288, -0.04), 0): over the update it gives the board 0.8 of the skater's speed relative to it. Skate 1 has no
// type 19 (its force list ends at 18 and the type is only used to draw debug arrows): kUnknownTemporaryForce.
void LandingOnDeckGroundForce(Player &p)
{
    if (p.s1Ppi == NULL || p.s1Skateboard == NULL || getenv("OFFBOARD_TEST_NO_LOD_FORCE"))   // TEST ONLY switch: before / after runs
        return;
    static const Attrib::Gen::offboard_ext_physics_feet ext(0xD7EDBD362D7D2152ull, 0);   // Skate 1 COLLECTION_KEY_DEFAULT
    const ::Sk8::Physics::ProcessedPhysIn &in = *p.s1Ppi;
    const rw::math::vpu::Vector3 up = in.mUpVector;
    rw::math::vpu::Vector3 dv = in.mCentreOfMassVelocity - in.mVelocity;
    dv = dv - up * rw::math::vpu::Dot(dv, up);
    const float scale = in.mSkateboardMass * ext.LandingOnDeckEffectScalar() / 0.016666668f;
    const rw::math::vpu::Vector3 force = dv * rw::math::vpu::VecFloat(scale);
    p.s1Skateboard->AddSkateboardForce(::Sk8::Physics::kUnknownTemporaryForce,
                                       ::Sk8::Physics::Skateboard::SkateboardForce(force, rw::math::vpu::Vector3(0.0f, ext.LandingOnDeckOffset(), 0.0f)));
    if (getenv("OFFBOARD_TRACE_MOUNTSPEED"))
        sk8pc::Logf("[offboard] mountspeed landing on deck -> ground: com %.3f board %.3f in-plane dv %.3f m/s, mass %.2f, force %.1f N\n",
                    (float)rw::math::vpu::Magnitude(in.mCentreOfMassVelocity).GetFloat(), (float)rw::math::vpu::Magnitude(in.mVelocity).GetFloat(),
                    (float)rw::math::vpu::Magnitude(dv).GetFloat(), in.mSkateboardMass, (float)rw::math::vpu::Magnitude(force).GetFloat());
}

int SuggestFromModState(::Sk8::Physics::PhysicalPlayerStateChanger &changer, int currentState)
{
    Player *p = FindPlayerByPPI(Access::PPI(changer));
    if (!p || !p->states || !Active())
        return ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR;   // switched off mid-state (glue/toggle.cpp puts him back on the board)
    EnsurePPISynced(*p);
    const OBP::ProcessedPhysIn *in = &p->ppi;
    switch (currentState)
    {
    case kState_BipedGround:
        if (in->GetFlag(OBP::kPPI_mIsWipingOut))
            return ::Sk8::Physics::PHYSICS_STATE_WIPEOUT_GROUND;
        if (!in->GetFlag(OBP::kPPI_W4_BipedInAir))
        {
            if (in->GetFlag(OBP::kPPI_mIsGrabbingObject))
                return currentState;   // OFFBOARD_PUSHING is phase 2 (deferred): stay
            if (!in->GetFlag(OBP::kPPI_mOB_Traj) && !in->GetFlag(OBP::kPPI_mIsUnmounting))
                // MOUNT. RETAIL (0x82D8ADE8 case 500, session 26): onto the ground also with OB_DropIn (word 5 b28, the
                // drop-in release Mount.Ground.OutOfDropIn); sk83 / the mod went to PHYSICS_AIR there (fell into the ramp)
                return (in->GetFlag(OBP::kPPI_W4_MountToGround) || in->GetFlag(OBP::kPPI_Att_OB_DropIn))
                           ? ::Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND : ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR;
            return currentState;
        }
        return kState_BipedAir;

    case kState_BipedAir:
        if (in->GetFlag(OBP::kPPI_mIsWipingOut))
            return ::Sk8::Physics::PHYSICS_STATE_WIPEOUT_GROUND;
        if (!in->GetFlag(OBP::kPPI_mDoLandOnBoard))
        {
            if (in->GetFlag(OBP::kPPI_W4_BipedInAir))
            {
                if (!in->GetFlag(OBP::kPPI_mOB_Traj) && !in->GetFlag(OBP::kPPI_mOB_Air))
                    return ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR;   // MOUNT in the air
                return currentState;
            }
            return kState_BipedGround;
        }
        return kState_LandingOnDeck;

    case kState_LandingOnDeck:
        if (in->GetFlag(OBP::kPPI_mIsWipingOut))
            return ::Sk8::Physics::PHYSICS_STATE_WIPEOUT_GROUND;
        if (in->GetFlag(OBP::kPPI_mOB_OnDeck))
            return ::Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND;
        if (!in->GetFlag(OBP::kPPI_mOB_Air))
            return currentState;
        return kState_BipedAir;

    default:
        return ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR;   // 802 (pushing, phase 2) is never entered
    }
}

/// The transitions INTO the mod's states from Skate 1's (decomp cases PHYSICS_GROUND, GROUND_ANIMATION, PHYSICS_AIR,
/// KNOWN_AIR, grinds), in sk83's priority relative to Skate 1's own suggestion.
int FilterSuggestedState(::Sk8::Physics::PhysicalPlayerStateChanger &changer, int currentState, int suggested)
{
    if (IsModState(currentState))
        return suggested;   // H13 decided
    Player *p = FindPlayerByPPI(Access::PPI(changer));
    if (!p || !p->states || !Active())
        return suggested;
    // RETAIL (session 27): PhysState_Grind_Common::ShouldExit 0x82D40DA0 begins with
    //   if (gi.mGrindType == TIPSLIDE && (geometry flag 0x08000000 (transition below) || PPI word 5 b28 OB_DropIn) &&
    //       mDeckSpeed < 1.0f) return true;
    // so the tipslide that catches the board after an off-board drop-in leaves its contact substate at once (Skate 1's
    // ShouldExit waits for the balance lean / kMinGrindFrames 60: the skater stood on the coping for ~1.2 s). Scoped to
    // the off-board drop-in (dropInLatch, H12); Skate 1's own tipslides are untouched. ShouldExit is Skate 1's: the
    // clause is its auto-exit request, written here (Update2, after GrindManager::Update, before the state's Update).
    static const bool traceDropIn = getenv("OFFBOARD_TRACE_DROPIN") != NULL;
    if (traceDropIn && p->dropInLatch && p->s1Ppi && p->id == 0)
    {
        const ::Sk8::Physics::GrindInvestigation &gi = p->s1Ppi->mGrindInvestigation;
        sk8pc::Logf("[offboard] dropin grind u=%d cur=%d sug=%d possible=%d type=%d entry=%d engage=%d hang=%d deckSpeed=%.2f balance=%.2f wheels=%d\n",
                    p->s1Ppi->mUpdateCount, currentState, suggested, (int)gi.mIsGrindPossible, (int)gi.mGrindType, (int)gi.mGrindEntryType,
                    (int)gi.mShouldGrindStateEngage, (int)gi.mHangPrimitiveExists, p->s1Ppi->mDeckSpeed, p->s1Ppi->mBalance, p->s1Ppi->mNumWheelsInContact);
    }
    if (p->dropInLatch && p->s1Ppi && suggested == ::Sk8::Physics::PHYSICS_STATE_GRIND_TIPSLIDE && !getenv("OFFBOARD_TEST_NO_DROPIN_EXIT") &&
        p->s1Ppi->mGrindInvestigation.mGrindType == ::Sk8::Physics::GRIND_TYPE_TIPSLIDE && p->s1Ppi->mDeckSpeed < 1.0f)
        p->s1Ppi->mGrindInvestigation.mBalanceRequestsAutoExit = 1;
    // Skate 1 side of the same grind (session 27, not retail code): Skate 1's grind reckoning turns the skater's expected
    // board orientation (PPI mSkateboardOrientation) towards the investigation's target up vector (the coping's normal),
    // so once the push has tipped the board down the ramp the ground state's deck-flipped check (Wipeout
    // CheckForDeckFlippedWipeout) saw the board ~90 deg off and wiped out. While the drop-in tips over, the target up is
    // the deck's own up: the skater follows the board into the ramp.
    if (p->dropInLatch && p->s1Ppi && suggested == ::Sk8::Physics::PHYSICS_STATE_GRIND_TIPSLIDE && !getenv("OFFBOARD_TEST_NO_DROPIN_UP"))
        p->s1Ppi->mGrindInvestigation.mTargetUpVector = p->s1Ppi->mDeckTransform.GetY();
    if (suggested == ::Sk8::Physics::PHYSICS_STATE_TELEPORTING || suggested == ::Sk8::Physics::PHYSICS_STATE_FOLLOW_PATH)
        return suggested;   // the shared pre-switch logic (sk83 returns before the switch too)
    if (p->airAfterMount && getenv("OFFBOARD_TRACE") && p->s1Ppi)
    {
        // the board's orientation (deck forward / up / side y) and the deck contact (along the deck's forward / up axes
        // from the deck centre, its height above the deck centre and its normal y)
        const rw::math::vpu::Matrix44Affine &dm = p->s1Ppi->mDeckTransform;
        float cAlong = 0.0f, cUp = 0.0f, cY = 0.0f, cNy = 0.0f;
        if (p->s1Skateboard && Access::BoardBody(*p->s1Skateboard))
        {
            const ::Sk8::Physics::SkateboardBody::CollisionInfo &ci = Access::BoardBody(*p->s1Skateboard)->GetCollisionInfo();
            const rw::math::vpu::Vector3 rel = ci.contactPos[::Sk8::Physics::SkateboardBody::DECK] - dm.GetW();
            cAlong = rw::math::vpu::Dot(rel, dm.GetZ());
            cUp = rw::math::vpu::Dot(rel, dm.GetY());
            cY = rel.GetY();
            cNy = ci.contactNormal[::Sk8::Physics::SkateboardBody::DECK].GetY();
        }
        sk8pc::Logf("[offboard] mountair cur=%d sug=%d timer=%.3f trajColl=%.3f skelContact=%d wheels=%d deck=%d truck=%d selReady=%d "
                    "dfy=%.3f duy=%.3f dxy=%.3f contact along=%.3f up=%.3f dy=%.3f ny=%.3f anim valid=%d afy=%.3f auy=%.3f\n", currentState,
                    suggested, p->s1Ppi->mStateTimer, p->s1Ppi->mTrajCollisionTime, (int)p->s1Ppi->mIsSkeletonInContact,
                    p->s1Ppi->mNumWheelsInContact, (int)p->s1Ppi->mIsDeckInContact, (int)p->s1Ppi->mIsATruckInContact, (int)p->s1Ppi->mTrajectorySelectorReady,
                    (float)dm.GetZ().GetY(), (float)dm.GetY().GetY(), (float)dm.GetX().GetY(), cAlong, cUp, cY, cNy,
                    (int)p->s1Ppi->mSkateboardOrientationValid, (float)p->s1Ppi->mSkateboardOrientation.GetZ().GetY(),
                    (float)p->s1Ppi->mSkateboardOrientation.GetY().GetY());
    }
    // The known air after a mount from off board: Skate 3's skeleton-contact flag stays 0 through it (wm83: three walk
    // mounts, PPI word 0 bit 15 sampled every update; KNOWN_AIR for 9 updates, then the deck lands), while Skate 1's
    // walking legs still touch the ground on its first update (compliant contact -> IsSkeletonInContact), so the state
    // changer's "skeleton in contact" exit threw the mount back to PHYSICS_AIR after one update and the board landed with
    // the in-hand swing speed (2.45 m/s; Skate 3 1.36). Only that exit is kept from firing; the trajectory-lost and
    // landing exits stay.
    if (p->airAfterMount && currentState == ::Sk8::Physics::PHYSICS_STATE_KNOWN_AIR &&
        suggested == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR && p->s1Ppi && p->s1Ppi->mIsSkeletonInContact &&
        !(p->s1Ppi->mTrajCollisionTime < -0.2f) && !p->s1Ppi->mIsBodyFlipping)
        suggested = ::Sk8::Physics::PHYSICS_STATE_KNOWN_AIR;
    EnsurePPISynced(*p);
    const OBP::ProcessedPhysIn *in = &p->ppi;
    const bool traj = in->GetFlag(OBP::kPPI_mOB_Traj);
    const bool air = in->GetFlag(OBP::kPPI_mOB_Air);
    switch (currentState)
    {
    case ::Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND:
        if (traj)
            return kState_BipedGround;
        if (air)
            return kState_BipedAir;
        break;
    case ::Sk8::Physics::PHYSICS_STATE_GROUND_ANIMATION:
        if (suggested == ::Sk8::Physics::PHYSICS_STATE_WIPEOUT_GROUND)
            return suggested;
        if (traj)
            return kState_BipedGround;
        if (air)
            return kState_BipedAir;
        break;
    case ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR:
        if (suggested == ::Sk8::Physics::PHYSICS_STATE_WIPEOUT_GROUND)
            return suggested;
        if (traj)
            return kState_BipedGround;
        if (air && !in->GetFlag(OBP::kPPI_W4_BlockBipedAir))
            return kState_BipedAir;
        break;
    case ::Sk8::Physics::PHYSICS_STATE_KNOWN_AIR:
        // RETAIL (default.xex TU CalcSuggestedState 0x82D8ADE8, case 201): an off-board request less than 0.05 s before
        // the predicted landing bails (300), and OB_Air is tested before OB_Traj (sk83: OB_Traj first, no bail).
        if ((air || traj) && p->s1Ppi && p->s1Ppi->mTrajCollisionTime < 0.05f)
            return ::Sk8::Physics::PHYSICS_STATE_WIPEOUT_GROUND;
        if (air && !in->GetFlag(OBP::kPPI_W4_BlockBipedAir))
            return kState_BipedAir;
        if (traj)
            return kState_BipedGround;
        break;
    case ::Sk8::Physics::PHYSICS_STATE_GRIND_BOARDSLIDE:
    case ::Sk8::Physics::PHYSICS_STATE_GRIND_5050:
    case ::Sk8::Physics::PHYSICS_STATE_GRIND_TIPSLIDE:
    case ::Sk8::Physics::PHYSICS_STATE_GRIND_5_O:
    case ::Sk8::Physics::PHYSICS_STATE_GRIND_BACKSLASH:
        if (suggested == ::Sk8::Physics::PHYSICS_STATE_WIPEOUT_GROUND)
            return suggested;
        if (air)
            return kState_BipedAir;
        if (traj)
            return kState_BipedGround;
        break;
    default:
        break;
    }
    // lane B 7.4: while dismounting a grind is refused (sk83 CheckForGrind); keep the current state
    if (in->GetFlag(OBP::kPPI_mDismount) && suggested >= 400 && suggested < 500 && !(currentState >= 400 && currentState < 500))
        return currentState;
    return suggested;
}

// ---- H27 GameCameraController: the camera subject off board ------------------------------------------------------------
// sk83 0x830E6158: while PhysOut_State +0x3A (wiping out) or +0x49 (IsOffboard) is set, the camera's subject matrix is
// PhysOut_Skeleton +0x1B0 (the effective skeleton root, Skeleton::FillPhysOut) instead of the skateboard's. Skate 1's
// camera follows the skateboard reckoning, which off board is the board held in the hand: its heading is not the
// skater's, the camera turned towards it and the camera-relative stick chased the camera (walking in circles).
// The wipeout half is Skate 1's own (it already follows the hips while wiping out).
const rw::math::vpu::Matrix44Affine *OffBoardCameraSubject(const ::Sk8::Physics::PhysOut *physOut)
{
    if (!Active())
        return NULL;
    const Player *p = FindPlayerByPhysOut(physOut);
    if (p == NULL || !p->state.mIsOffboard)
        return NULL;
    return &p->skeleton.mEffectiveSkeletonRootMatrix;
}

// ---- H25 / H26 Skateboard board-animated flag (sk83 Skateboard +0x102) ------------------------------------------------
namespace {
OBP::Skateboard *SkateboardView(const ::Sk8::Physics::Skateboard &skateboard)
{
    Player *players = Players();
    for (int i = 0; i < kMaxPlayers; ++i)
        if (players[i].used && players[i].s1Skateboard == &skateboard && players[i].views)
            return players[i].views->skateboard;
    return NULL;
}
} // namespace

bool SkateboardAnimated(const ::Sk8::Physics::Skateboard &skateboard)
{
    OBP::Skateboard *view = Active() ? SkateboardView(skateboard) : NULL;
    return view != NULL && view->mSkateboardAnimated;
}

void SkateboardTeleportReset(const ::Sk8::Physics::Skateboard &skateboard)
{
    if (OBP::Skateboard *view = SkateboardView(skateboard))
        view->mSkateboardAnimated = false;
}

// H41: sk83 SkateboardBody::UpdatePostPhysics (0x82EB74A0..0x82EB7668) gives each wheel in contact the angular drag
// kFreeSkateboardWheelInertia (cvar 0x833C0230 "Free wheel inertia", 0.04) while the board is free (body +0x2098 flag
// 0x80, SetFree 0x82EB14E0), 0 otherwise (as Skate 1); in the air 0.006 either way (Skate 1 too). The wheels' spin
// braking reaches the board through the ground friction: a thrown board rolls out (sk83 measured -0.55 m/s^2 on the
// flat). sk83 stores drag * 60 (its rw drag is per second); Skate 1's rw applies it per step (see the SetFree PORT-FIX).
float FreeBoardWheelDrag(const ::Sk8::Physics::Skateboard &skateboard, float drag)
{
    const float kFreeSkateboardWheelInertia = 0.04f;
    OBP::Skateboard *view = Active() ? SkateboardView(skateboard) : NULL;
    if (view != NULL && view->GetSkateboardBody() != NULL && (view->GetSkateboardBody()->mControlFlags & 0x80))
        return kFreeSkateboardWheelInertia;
    return drag;
}

// ---- H11 SetPhysicsState (sk83 0x830992F0) ---------------------------------------------------------------------------
bool SetPhysicsState(HiLOD &player, int newState)
{
    Player *p = FindPlayer(&player);
    if (!p || !p->systems || !p->states)
        return false;
    if (!(Skip() & 8))
        p->systems->skateboardController->EnterNewPhysicsState(static_cast< ::Sk8::Physics::ePhysicsState>(newState));
    ::Sk8::Physics::PhysicsState *&current = Access::State(player);
    const int oldState = current ? (int)current->GetType() : 0;
    // sk83 PhysState_PhysicsGround::Enter (0x8301DAB0) starts with Skateboard::SetStandard: a board the off-board
    // controller let go of (StopController -> LetGoOfSkateboard -> SetFree: free material, free group, free angular drag)
    // is a standard board again once ridden. Skate 1's PhysicsGround::Enter has no such call (its boards are never free),
    // so after a mount the board stayed free. Only a board the mod set free (sk83 flag 0x80) is touched.
    if (newState == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND && p->views && p->views->skateboard &&
        p->views->skateboard->GetSkateboardBody() && (p->views->skateboard->GetSkateboardBody()->mControlFlags & 0x80))
        p->views->skateboard->SetStandard();
    // sk83's air and ground states start with the skeleton's collision set-up (InitAirCollisionUpdate ->
    // SetUpAirCollision 0x82E846E0, SetUpGroundCollision 0x82E84778: assembly and parts in group 5 = GR_SKELETON). Skate 1's
    // versions never touch the group (its skeleton only leaves GR_SKELETON as a ragdoll), so after a mount the skeleton
    // kept the off-board assembly group (sk83 6 = GR_SKELETON_RAGDOLL), which collides with GR_SKATEBOARD: the rider hit
    // his own board (deck in contact, 3 wheels down, measured 2-2.5 m/s^2 braking and the board rocking back and forth
    // where Skate 1 coasts at constant speed). Leaving the mod's states runs sk83's set-up first; Skate 1's own Enter
    // then sets its volumes as usual.
    if (IsModState(oldState) && !IsModState(newState) && p->views)
    {
        if (newState == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR || newState == ::Sk8::Physics::PHYSICS_STATE_KNOWN_AIR)
            p->views->skeletonBody.SetUpAirCollision();
        else
            p->views->skeletonBody.SetUpGroundCollision();
    }
    // RETAIL PhysState_PhysicsGround::Enter (0x82D37538; sk83 0x8301DAB0): coming from LANDINGONDECK (the jump onto the
    // board) the board takes the skater's momentum (LandingOnDeckGroundForce below). Skate 1's Enter has no such part.
    if (oldState == kState_LandingOnDeck && newState == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND)
        LandingOnDeckGroundForce(*p);
    // The mount's air lands (session 36b). Retail's feet IK is on through that air (PhysicsAir / KnownAir::Enter,
    // 0x82D34388 / 0x82D352D0) and fully blended in when the board meets the ground; the mod keeps it off there (H56,
    // NoPostPhysicsFootIK), so Skate 1's feet IK started from blend 0 on the first ground update while its post-physics
    // step already held the feet on the deck target: the feet sat 0.14 / 0.13 / 0.07 m off their drive targets for three
    // updates after an air mount. The feet start fully blended, as in retail. OFFBOARD_TEST_MOUNTIKRAMP=1: Skate 1's ramp.
    if (p->airAfterMount && newState == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND && p->s1Skeleton && !getenv("OFFBOARD_TEST_MOUNTIKRAMP"))
    {
        for (int i = ::Sk8::Physics::Skeleton::IK_BONE_FOOT_LEFT; i <= ::Sk8::Physics::Skeleton::IK_BONE_FOOT_RIGHT; ++i)
        {
            Access::IKEnabled(*p->s1Skeleton)[i] = true;
            Access::IKBlendValue(*p->s1Skeleton)[i] = 1.0f;
        }
    }
    // sk83 PhysState_PhysicsAir::Enter (0x8301CA98) coming from a state other than the on-board ground / jump ones (here:
    // a mount from off board) launches the air from the centre of mass (position, velocity: PPI +0x250 / +0x260) and its
    // Update (0x83023DD8, flag +173) then flies the skeleton along that ballistic COM path (Skeleton::UpdateKnownAir
    // 0x82E91FD8) with the board targeted to its animation, instead of Skate 1's board-led UpdateAnimatedSkateboard. In
    // Skate 1 the board leads, and its COM correction (AddCOMCorrection: impulse = COM-to-deck error / dt) fired on the
    // re-based skeleton's first air frame (error 0.47 m measured -> the board launched at 17 m/s). H36 runs sk83's
    // known-air update instead (AirKnownAirUpdate below), H37 / H38 launch the trajectory selector from that COM path and
    // H39 keeps the KNOWN_AIR that follows centre-of-mass led; the flag lasts through PHYSICS_AIR -> KNOWN_AIR.
    const bool mountAirToKnownAir = p->airAfterMount && oldState == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR &&
                                    newState == ::Sk8::Physics::PHYSICS_STATE_KNOWN_AIR;   // H37: the air found its landing
    p->airAfterMount = mountAirToKnownAir || (IsModState(oldState) && newState == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR);
    p->knownAirOnTrajectory = mountAirToKnownAir;
    if (p->airAfterMount && !mountAirToKnownAir)
    {
        // sk83 PhysicsAir::Enter: the launch is the centre of mass (PPI +0x250) and its velocity (+0x260)
        const rw::math::vpu::Vector3 com = p->s1Ppi->mCentreOfMass, comVelocity = p->s1Ppi->mCentreOfMassVelocity;
        p->knownAirPos[0] = com.GetX(); p->knownAirPos[1] = com.GetY(); p->knownAirPos[2] = com.GetZ();
        p->knownAirVel[0] = comVelocity.GetX(); p->knownAirVel[1] = comVelocity.GetY(); p->knownAirVel[2] = comVelocity.GetZ();
    }
    p->ppi.mLastPhysicsCategory = ::Sk8::OB::Physics::PhysicsState::GetPhysicsCategory(static_cast< ::Sk8::Physics::ePhysicsState>(oldState));
    p->ppi.mLastPhysicsState = static_cast< ::Sk8::Physics::ePhysicsState>(oldState);
    if (IsModState(oldState) || IsModState(newState))
        sk8pc::Logf("[offboard] player %d: physics state %d -> %d\n", player.GetPlayerID(), oldState, newState);
    if (!IsModState(newState))
        return false;   // Skate 1 exits the old state (a mod one too) and enters its own
    ::Sk8::OB::Physics::PhysicsState *next = ModState(*p, newState);
    if (!next)
        return false;
    SyncPPIFromSkate1(*p);
    p->ppi.mLastPhysicsState = static_cast< ::Sk8::Physics::ePhysicsState>(oldState);
    p->ppi.mPhysicsState = p->ppi.mNextPhysicsState = static_cast< ::Sk8::Physics::ePhysicsState>(newState);
    p->ppi.mPhysicsCategory = OBP::PHYSICS_CATEGORY_OFFBOARD;
    if (current)
        current->Exit();
    current = next;
    next->Enter();
    return true;
}

// ---- H10 / H10b Update3 (sk83 stages 3b / 3c) ------------------------------------------------------------------------
namespace {
/// TEST ONLY (OFFBOARD_TRACE_ALIGN=1, session 32): player 0 every update in the on-board air states (200 / 201) and the
/// 3 updates after one: the deck's up, the reckoning's up, the skeleton root's up, the trajectory selector's suggested
/// landing normal, the PPI ground normal, wheels in contact, deck height, time to the predicted landing, whether the air
/// came from a mount (airAfterMount). The analyzer compares the deck's up with the landing surface's normal.
void TraceAirAlign(Player &p, HiLOD &player)
{
    static const bool on = getenv("OFFBOARD_TRACE_ALIGN") != NULL;
    static int after = 99;
    if (!on || p.id != 0 || p.s1Ppi == NULL || p.views == NULL || p.views->skeleton == NULL)
        return;
    const int st = CurrentState(player);
    const bool air = st == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR || st == ::Sk8::Physics::PHYSICS_STATE_KNOWN_AIR;
    after = air ? 0 : after + 1;
    if (after > 3)
        return;
    using namespace rw::math::vpu;
    const ::Sk8::Physics::ProcessedPhysIn &in = *p.s1Ppi;
    const Vector3 du = in.mDeckTransform.GetY(), dz = in.mDeckTransform.GetZ(), dw = in.mDeckTransform.GetW();
    ::Sk8::Physics::Reckoning *rk = Access::Reckoning(player);
    const Vector3 ru = rk ? rk->GetUpVector() : Vector3(0.0f, 0.0f, 0.0f);
    const Vector3 su = p.views->skeleton->mAnimToWorldTransform.GetY();
    ::Sk8::Physics::TrajectorySelector *sel = Access::TrajectorySelector(player);
    // the known air's landing normal (KnownAir::InitTrajectoryInfo); the physics air's suggested one
    const Vector3 ln = sel == NULL ? Vector3(0.0f, 0.0f, 0.0f)
                     : st == ::Sk8::Physics::PHYSICS_STATE_KNOWN_AIR ? sel->GetLandingNormal()
                     : sel->GetSuggestedLandingNormal(Vector3(0.0f, 0.0f, 0.0f));
    const Vector3 gn = in.mGroundNormal;
    const Vector3 rh = rk ? rk->GetHeading() : Vector3(0.0f, 0.0f, 0.0f);
    const Vector3 sz = p.views->skeleton->mAnimToWorldTransform.GetZ();
    sk8pc::Logf("[offboard] alignh u=%d rh=%.4f,%.4f,%.4f sz=%.4f,%.4f,%.4f spin=%.3f flipped=%d\n", in.mUpdateCount,
                (float)rh.GetX(), (float)rh.GetY(), (float)rh.GetZ(), (float)sz.GetX(), (float)sz.GetY(), (float)sz.GetZ(),
                rk ? rk->GetBodySpinSpeed() : 0.0f, (int)in.mSkateboardFlipped);
    sk8pc::Logf("[offboard] align u=%d st=%d mount=%d wheels=%d deck=%.3f,%.3f,%.3f du=%.4f,%.4f,%.4f dz=%.4f,%.4f,%.4f "
                "ru=%.4f,%.4f,%.4f su=%.4f,%.4f,%.4f ln=%.4f,%.4f,%.4f gn=%.4f,%.4f,%.4f tcoll=%.3f\n",
                in.mUpdateCount, st, (int)p.airAfterMount, in.mNumWheelsInContact, (float)dw.GetX(), (float)dw.GetY(), (float)dw.GetZ(),
                (float)du.GetX(), (float)du.GetY(), (float)du.GetZ(), (float)dz.GetX(), (float)dz.GetY(), (float)dz.GetZ(),
                (float)ru.GetX(), (float)ru.GetY(), (float)ru.GetZ(), (float)su.GetX(), (float)su.GetY(), (float)su.GetZ(),
                (float)ln.GetX(), (float)ln.GetY(), (float)ln.GetZ(), (float)gn.GetX(), (float)gn.GetY(), (float)gn.GetZ(),
                in.mTrajCollisionTime);
}
} // namespace

void AfterStateUpdate(HiLOD &player)
{
    if (Player *p = Running(player))
    {
        CheckFinite(*p, "the state update (Update3)");
        if (!(Skip() & 1))
            p->systems->skateboardController->Update();
        CheckFinite(*p, "SkateboardController::Update (H10)");
    }
}

void PostStateUpdate(HiLOD &player)
{
    Player *p = FindPlayer(&player);
    if (!p || !p->states)
        return;
    TraceAirAlign(*p, player);
    ::Sk8::Physics::PhysicsState *s = Access::State(player);
    if (IsModStateObject(*p, s))
    {
        static_cast< ::Sk8::OB::Physics::PhysicsState *>(s)->PostUpdate();
        CheckFinite(*p, "the state PostUpdate (H10b)");
        // OFFBOARD_TRACE=1: the biped's inputs and the skeleton root every 20 updates off board (bring-up evidence)
        static int trace = -1;
        if (trace < 0)
            trace = getenv("OFFBOARD_TRACE") ? 1 : 0;
        if (trace && p->id == 0 && (p->ppi.mUpdateCount % TraceEvery()) == 0)
        {
            const OBP::ProcessedPhysIn &in = p->ppi;
            const rw::math::vpu::Vector3 root = p->views->skeleton->mAnimToWorldTransform.wAxis;
            sk8pc::Logf("[offboard] trace st=%d mag=%.3f*%.3f turn=%.3f*%.3f animTrans=%.3f,%.3f,%.3f traj=%d air=%d unmount=%d root=%.3f,%.3f,%.3f\n",
                        (int)s->GetType(), in.mOB_Unk_A58, in.mOB_Unk_B30, in.mOB_Turn, in.mOB_Unk_B2C,
                        (float)in.mOB_InputDirection.GetX(), (float)in.mOB_InputDirection.GetY(), (float)in.mOB_InputDirection.GetZ(),
                        in.GetFlag(OBP::kPPI_mOB_Traj), in.GetFlag(OBP::kPPI_mOB_Air), in.GetFlag(OBP::kPPI_mIsUnmounting),
                        (float)root.GetX(), (float)root.GetY(), (float)root.GetZ());
            const OBP::Skeleton &sk = *p->views->skeleton;
            const rw::math::vpu::Vector3 tw = sk.mTrajectoryTransform.wAxis;
            const rw::math::vpu::Vector3 tv = sk.mBipedJobInput2;
            sk8pc::Logf("[offboard] trace squash maxDisp=%.3f limit=%.3f\n", Access::SkelMaxDisplacement(*p->s1Skeleton),
                        OBP::GetWipeoutAttribsOB().Wipeout_OffBoardMaxSquash);
            const OBP::PhysOut_OffBoard &ob = p->offBoard;
            sk8pc::Logf("[offboard] trace board held=%d dropping=%d retrieving=%d hiding=%d | ppi hold=%d release=%d throw=%d retrieveReq=%d retrieving=%d dropping=%d\n",
                        (int)ob.mIsHoldingSkateboard, (int)ob.mIsDroppingBoard, (int)ob.mIsRetrievingBoard, (int)ob.mIsHidingBoard,
                        in.GetFlag(OBP::kPPI_mOB_BoardIsHeld), in.GetFlag(OBP::kPPI_mOB_ReleaseBoard),
                        in.GetFlag(OBP::kPPI_mOB_IsSkateboardBeingThrown), in.GetFlag(OBP::kPPI_mOB_RetrieveBoard),
                        in.GetFlag(OBP::kPPI_mOB_RetrievingBoard), in.GetFlag(OBP::kPPI_mOB_DroppingBoard));
            sk8pc::Logf("[offboard] trace cadence period=%.3f target=%.3f blend=%.3f trajW=%.4f,%.4f,%.4f targetVel=%.3f,%.3f,%.3f\n",
                        in.mOB_Unk_B20, in.mOB_Unk_B24, in.mOB_Unk_B28, (float)tw.GetX(), (float)tw.GetY(), (float)tw.GetZ(),
                        (float)tv.GetX(), (float)tv.GetY(), (float)tv.GetZ());
        }
    }
}

// H20 Update4: sk83 0x8309BB98 skips the bad-board-acceleration wipeout in the off-board category.
bool IsOffBoardCategory(HiLOD &player)
{
    return IsModState(CurrentState(player));
}

// H56 Skeleton::UpdatePostPhysics_PostWipeoutCheck: no post-physics foot IK (Skate 1 DoPostPhysicsFootIK) this update.
// - RETAIL (0x82BD83E0, sk83 0x82E8B640): skipped while the PPI physics category is OffBoard (PPI state 800..803 here;
//   the PPI state lags one update behind, so the first update of the state after it is skipped too, as retail).
// - The air after a mount (airAfterMount: PHYSICS_AIR / KNOWN_AIR from an off-board state). Retail switches the feet IK on
//   in PhysicsAir::Enter / KnownAir::Enter (0x82D34388 / 0x82D352D0, SkeletonIK mDoIK = 1), so its post-physics step
//   holds the feet where the mount animation put them on the deck. The mod's mount air keeps the IK off (switching it on
//   there, tried in session 36b: Skate 1's UpdateIK / hand IK pulled the stand mount's hands 0.13-0.16 m and legs 0.11 m
//   off the animation) and Skate 1's step then had only stale on-deck data: on the update the board met the ground it
//   pushed both feet out of the deck, 0.11-0.20 m back and up (walk, run and air mounts; user: "when the skateboard hits
//   the ground ... the feet momentarily get wrong position"). Skipping it leaves the feet as animated; once on the
//   ground Skate 1's own feet IK blends in as after any landing. OFFBOARD_TEST_MOUNTAIRFOOTIK=1 (test) keeps Skate 1's
//   step in the mount air.
bool NoPostPhysicsFootIK(const ::Sk8::Physics::ProcessedPhysIn &ppi)
{
    if (IsModState((int)ppi.mPhysicsState))
        return true;
    static const bool keep = getenv("OFFBOARD_TEST_MOUNTAIRFOOTIK") != NULL;
    const Player *p = (Active() && !keep) ? FindPlayerByPPI(&ppi) : NULL;
    return p != NULL && p->airAfterMount;
}

// ---- H46 PhysState_Grind_Tipslide::Update_InvoluntaryExit (retail 0x82D420A0, session 27) ---------------------------
// Retail rewrote the tipslide's involuntary exit (sk83 0x83007FF8 = Skate 1's: exit nudge + ClearWheelSpin):
//   ClearWheelSpin();
//   if (!(gi.geometry flags & 0x08000000) && !m97) {                  // no transition below the edge
//       skateboard 0x82C05658; ApplyExitNudge(100, 1.5, 125, false, true); m98 = 1 (IsDropInWithoutTransition);
//       if (PPI word 5 b28 OB_DropIn) m99 = 1; return; }
//   if (!m97) { the board's deck / truck state reset (as Enter); m97 = 1 (IsDroppingIn); m99 = 1; }
//   DropInPush();                                                     // 0x82D421B0, every update of the exit
// DropInPush: dir = Dot(skew, deck - gi.mPrimitiveLocation) > 0 ? -skew : skew (from the deck centre towards the
// coping line), force = dir * 100 * cos 45, force.y -= sin 45 (as the binary has it: the vertical term is not scaled),
// Skateboard::ApplyWorldSpaceForceToDeck(force, deck) (0x82C03F98). The skew is the grind frame's (state +80), which
// Grind_Common::Update (0x82D3F4E8) stops refreshing once m97 is set. The push holds the board against the coping
// while it tips over into the ramp instead of the deck-side exit nudge that drops it off.
// The mod runs the drop-in branch only for the tipslide that follows an off-board drop-in release (dropInLatch);
// Skate 1's geometry analyzer has no "transition below" test (retail 0x82C21558 on a new line test), so the retail
// no-transition branch (DropInWithoutTransition) is not ported and every Skate 1 tipslide keeps its own exit.
// Not ported: the deck / truck reset (skateboard +290, body +960..+988; Skate 1's Grind_Common::Enter did it already).
// Returns true when it replaced Skate 1's exit nudge (Skate 1's ClearWheelSpin still follows).
bool TipslideDropIn(::Sk8::Physics::ProcessedPhysIn &ppi, ::Sk8::Physics::Skateboard &skateboard, const rw::math::vpu::Vector3 &grindSkew)
{
    Player *p = Active() ? FindPlayerByPPI(&ppi) : NULL;
    if (p == NULL || !p->dropInLatch || getenv("OFFBOARD_TEST_NO_DROPIN_PUSH"))
        return false;
    using namespace rw::math::vpu;
    if (!p->dropInGrind)
    {
        p->dropInGrind = true;
        p->dropInSkew[0] = grindSkew.GetX();
        p->dropInSkew[1] = grindSkew.GetY();
        p->dropInSkew[2] = grindSkew.GetZ();
        if (p->id == 0)
            sk8pc::Logf("[offboard] drop-in push starts (update %d, deck speed %.2f)\n", ppi.mUpdateCount, ppi.mDeckSpeed);
    }
    const Vector3 skew(p->dropInSkew[0], p->dropInSkew[1], p->dropInSkew[2]);
    const Vector3 deck = ppi.mDeckTransform.GetW();
    const Vector3 dir = Dot(skew, deck - ppi.mGrindInvestigation.mPrimitiveLocation) > 0.0f ? -skew : skew;
    const float c = 0.70710677f, sn = 0.70710677f;   // cos / sin 45 deg (retail constant 45 at 0x820996DC)
    const Vector3 force(dir.GetX() * (100.0f * c), dir.GetY() * (100.0f * c) - sn, dir.GetZ() * (100.0f * c));
    skateboard.ApplyWorldSpaceForceToDeck(force, deck);
    return true;
}

// ---- H12 Update5_ProcessOutput ---------------------------------------------------------------------------------------
extern float gTraceStick[6];   // input/input_offboard.cpp
void UpdateDampedCom(Player &p);   // camera/camera_offboard.cpp
void TraceCars(Player &p, int state);   // glue/car_trace.cpp (OFFBOARD_TRACE_CAR, test only)
void TraceWorld(Player &p, int state);  // glue/world_trace.cpp (OFFBOARD_TRACE_WORLD, test only)
void TraceCarryGrip(Player &p, int state);   // glue/carry_gesture.cpp (OFFBOARD_TRACE_PICKUP, test only)
void UpdateStandingOnObject(Player &p, int state);   // glue/standing_on_object.cpp (retail OffBoard +256..+264)
// H36 PhysState_PhysicsAir::Update, in place of Skate 1's UpdateAnimatedSkateboard in the air after a mount from off
// board: sk83 PhysState_PhysicsAir::Update (0x83023DD8, Enter's flag +173) integrates the launch (pos += vel dt +
// g dt^2 / 2, vel += g dt) and calls Skeleton::UpdateKnownAir (0x82E91FD8; retail 0x82BDE600), ported in
// physicsskeleton.cpp:
//   UpdateRootTransformsKnownAir(pos) (0x82E752F0): anim-to-world = K * R, R = the reckoning transform (Skeleton +0x3FA4
//     is mReckoning, +0x330 its transform), K = anim-to-world * inverse(R) taken on the first known-air update, placed so
//     the anim COM sits on pos. The air states turn the reckoning to the predicted landing normal before this runs
//     (Skate 1 PhysicsAir / KnownAir Update: Reckoning::UpdateAirStates), so the skater and the board posed from him
//     align to the landing surface as in an air on the board;
//   board orientation = anim board * anim-to-world into the PPI, ApplyBoardAnimation(true), TargetPositionWithVelocity
//     (the board flies to its animated pose), the skate root at the board, the proxy, GeneralUpdate.
// Session 32 (user: "if I jump off board and get on mid-air the board won't align with the surface where it lands"):
// the mod had read +0x3FA4 as AnimOutPhysIn and kept the root's rotation from the off-board air
// (UpdateLandingOnDeck(pos, 0, false)), whose Reckoning::UpdateGrindStates also pulled the reckoning back to the
// skater's upright root every update: the board never tilted to the landing. OFFBOARD_TEST_OLDKNOWNAIR=1 (test only)
// runs that old update for A / B runs.
bool AirKnownAirUpdate(::Sk8::Physics::ProcessedPhysIn *ppi)
{
    Player *p = Active() ? FindPlayerByPPI(ppi) : NULL;
    if (p == NULL || !p->airAfterMount || p->views == NULL || p->views->skeleton == NULL || p->views->skateboard == NULL)
        return false;
    using namespace rw::math::vpu;
    const float dt = ppi->mTimeDelta;
    const float g = ppi->mGravity;
    float *x = p->knownAirPos, *v = p->knownAirVel;
    if (!p->knownAirOnTrajectory)   // KNOWN_AIR: x is the trajectory's (H39)
    {
        x[0] += v[0] * dt;
        x[1] += v[1] * dt + 0.5f * g * dt * dt;
        x[2] += v[2] * dt;
        v[1] += g * dt;
    }
    EnsurePPISynced(*p);
    OBP::Skeleton &skeleton = *p->views->skeleton;
    OBP::Skateboard &skateboard = *p->views->skateboard;
    // sk83 PhysState_PhysicsAir::Enter (0x8301CA98) turns the board's angular hook drive on for every air
    // (Skate::EnableAngularDriveOnly(1.0) 0x82EAC6C8: HookEnableAngularDriveSoft, linear drive off), so the board turns to
    // its animated orientation: the mount animation rolls the board from the carry (deck up 0.15 y) to flat (0.87) over
    // the 9 updates of the known air. Skate 1's air gets that drive from UpdateAnimatedSkateboard (SetTargetOrientation(m,
    // 1) each frame), which H36 replaces, and the mount's StopController had switched both drives off: the board kept the
    // carry orientation, its tail touched the ground with the deck centre still 0.29 m up and Skate 1's known air ended
    // there (run mount 2.59 m/s, Skate 3 2.97). Skate 1's SetHookDriveStrength(1) is the same soft angular drive.
    if (p->s1Skateboard)
    {
        p->s1Skateboard->SetHookDriveStrength(1.0f);
        if (Access::BoardBody(*p->s1Skateboard))
            Access::BoardBody(*p->s1Skateboard)->HookDisableLinearDrive();
    }
    static const bool oldKnownAir = getenv("OFFBOARD_TEST_OLDKNOWNAIR") != NULL;
    if (oldKnownAir)
    {
        skeleton.UpdateLandingOnDeck(&p->ppi, Vector3(x[0], x[1], x[2]), 0.0f, false);
        skeleton.mPhysicsSkateboardMtx = skateboard.ApplyBoardAnimation(true);
        skateboard.TargetPositionWithVelocity(skeleton.mPhysicsSkateboardMtx.GetW());
    }
    else
        skeleton.UpdateKnownAir(&p->ppi, Vector3(x[0], x[1], x[2]));
    static int trace = -1;   // OFFBOARD_TRACE=1: the animated board target per update of the mount air
    if (trace < 0)
        trace = getenv("OFFBOARD_TRACE") ? 1 : 0;
    if (trace)
    {
        const Matrix44Affine &o = p->ppi.mSkateboardOrientation, &m = skeleton.mPhysicsSkateboardMtx;
        rw::physics::DriveDynamics &drive = Access::BoardDriveDynamics(*Access::BoardBody(*p->s1Skateboard));
        sk8pc::Logf("[offboard] mountanim valid=%d ofy=%.3f ouy=%.3f target fy=%.3f uy=%.3f y=%.3f drive lin %.1f/%.1f ang %.1f/%.1f\n",
                    p->ppi.GetFlag(OBP::kPPI_mSkateboardOrientationValid), (float)o.GetZ().GetY(), (float)o.GetY().GetY(),
                    (float)m.GetZ().GetY(), (float)m.GetY().GetY(), (float)m.GetW().GetY(),
                    drive.LinearParams().GetSpring(), drive.LinearParams().GetMaxStrength(),
                    drive.AngularParams().GetSpring(), drive.AngularParams().GetMaxStrength());
    }
    return true;
}

// sk83 Physics_States_OffboardAir cvars read by the mount launch below (defaults from their initializers).
namespace {
const float kOBA_TrajPosDelta = -0.65f;            // 0x833CC6B4: trajectory start below the centre of mass
const float kOBA_BoardPosDelta = -0.8f;            // 0x833C9C64: board start below the centre of mass
const float kTrajectoryConeAngleScalar = 0.4f;     // 0x833CC988: narrows the launch cone
const int kOBA_NumTrajForMount = 5;                // 0x833C94D0
}

// H37 PhysState_PhysicsAir::LaunchTrajectorySelector, after the jump-fix branch: sk83 (0x8301CCB0) launches the air
// after a mount (flag +173) with PhysState_PhysicsAir::GetComTrajectoryLaunchInfo (0x83005C70): the skeleton's launch
// info, start velocity = the ballistic COM velocity (+96) plus one 1/60 s of gravity, the cone angles scaled by
// kTrajectoryConeAngleScalar, kOBA_NumTrajForMount trajectories, and (its launch info +224 / +240, flag +269) the
// trajectories and the board starting below the centre of mass (H38). Once the selector has a landing, Skate 1's
// state changer takes the air to KNOWN_AIR, whose Exit gives the landed board the trajectory's speed along the ground
// (sk83 measured: PHYSICS_AIR 2 updates, KNOWN_AIR, ground at 2.8 m/s).
bool AirMountLaunchInfo(const ::Sk8::Physics::ProcessedPhysIn *ppi, ::Sk8::Physics::TrajectoryLaunchInfo &launchInfo)
{
    const Player *p = Active() ? FindPlayerByPPI(ppi) : NULL;
    if (p == NULL || !p->airAfterMount)
        return false;
    const float *v = p->knownAirVel;
    launchInfo.startVel = rw::math::vpu::Vector3(v[0], v[1] + ppi->mGravity * (1.0f / 60.0f), v[2]);
    launchInfo.coneAngleX *= kTrajectoryConeAngleScalar;
    launchInfo.coneAngleZ *= kTrajectoryConeAngleScalar;
    launchInfo.numTrajectories = kOBA_NumTrajForMount;
    return true;
}

// H39 PhysState_KnownAir::UpdateTrajectoryFollow, after the frame index is stepped, in the known air that follows a
// mount: sk83's KnownAir (0x8301D540) is centre-of-mass led for every air: UpdateTrajectoryFollow (0x8300EBA0) puts the
// COM target (+160) at the winning COM trajectory's frame (TrajectorySelector::GetComPos 0x8303FAE0: p0 + v0 t +
// a t^2 / 2, t = index / 60; Skate 1's GetBoardPos with no COM-to-deck offset is that position) plus the trajectory
// error blended away over TrajErrorBlendAwayTime, and Update hands it to Skeleton::UpdateKnownAir (H39's second line:
// AirKnownAirUpdate). Skate 1's board-led follow (the board set to fly to the trajectory in one step) is skipped: it
// threw the board held in the hand at 27 m/s.
bool KnownAirMountFollow(const ::Sk8::Physics::ProcessedPhysIn *ppi, ::Sk8::Physics::TrajectorySelector *selector, int trajIndex,
                         const rw::math::vpu::Vector3 &trajectoryError, float timeInState, float blendAwayTime)
{
    Player *p = Active() ? FindPlayerByPPI(ppi) : NULL;
    if (p == NULL || !p->airAfterMount)
        return false;
    using namespace rw::math::vpu;
    float errorBlend = (blendAwayTime - timeInState) / blendAwayTime;
    errorBlend = errorBlend < 0.0f ? 0.0f : (errorBlend > 1.0f ? 1.0f : errorBlend);
    const Vector3 zero(0.0f, 0.0f, 0.0f);
    const Vector3 com = selector->GetBoardPos(trajIndex, zero, zero, zero, GetMatrix44Affine_Identity()) + trajectoryError * VecFloat(errorBlend);
    p->knownAirPos[0] = com.GetX();
    p->knownAirPos[1] = com.GetY();
    p->knownAirPos[2] = com.GetZ();
    return true;
}

// H38 TrajectorySelector::Launch, after the trajectory start is placed: sk83 (0x8304A898, launch info flag +269 set by
// GetComTrajectoryLaunchInfo) starts the trajectories at the centre of mass + (0, kOBA_TrajPosDelta, 0) and the board at
// the centre of mass + (0, kOBA_BoardPosDelta, 0) instead of Skate 1's ground / speed blend.
void MountTrajectoryStart(const ::Sk8::Physics::ProcessedPhysIn *ppi, const ::Sk8::Physics::TrajectoryLaunchInfo &launchInfo,
                          rw::math::vpu::Vector3 &startTrajectoryPos, rw::math::vpu::Vector3 &startBoardPos)
{
    const Player *p = Active() ? FindPlayerByPPI(ppi) : NULL;
    if (p == NULL || !p->airAfterMount)
        return;
    startTrajectoryPos = launchInfo.comPos + rw::math::vpu::Vector3(0.0f, kOBA_TrajPosDelta, 0.0f);
    startBoardPos = launchInfo.comPos + rw::math::vpu::Vector3(0.0f, kOBA_BoardPosDelta, 0.0f);
}

namespace {
/// OFFBOARD_TRACE_MOVE=1 (bring-up evidence, player 0, every update in every state): the skater's effective root,
/// its heading, the board, the velocities, the presented camera and the left stick before / after H18. Headings are
/// atan2(z.x, z.z) in degrees.
/// Always on (playtest evidence for "walking backwards"): player 0 on the off-board ground, the angle between the
/// movement (root over 4 updates) and the feet's heading (toe base - foot, physics parts 15 / 16, 19 / 20). An episode
/// over 120 deg for 10+ updates at > 1 m/s is logged once with its context (at most 20 per run).
void DetectBackwards(Player &p, int state)
{
    static float hist[4][3];
    static int n = 0, run = 0, logged = 0;
    if (p.id != 0 || p.views == NULL || p.views->skeleton == NULL)
        return;
    const rw::math::vpu::Vector3 r = p.views->skeleton->GetEffectiveAnimToWorldTransform().GetW();
    const float now[3] = { (float)r.GetX(), (float)r.GetY(), (float)r.GetZ() };
    const float *old = hist[n & 3];
    const bool full = n >= 4;
    const float dx = now[0] - old[0], dz = now[2] - old[2];
    memcpy(hist[n & 3], now, sizeof(now));
    ++n;
    if (state != kState_BipedGround || !full || (dx * dx + dz * dz) * 225.0f < 1.0f)   // 4 updates: speed = |d| * 15
    {
        run = 0;
        return;
    }
    using namespace rw::math::vpu;
    typedef ::Sk8::Physics::SkeletonData::PartIndex PI;
    const Vector3 f = Access::GetPrecalculatedVolumeMtx(*p.s1Skeleton, static_cast<PI>(15)).GetW() -
                      Access::GetPrecalculatedVolumeMtx(*p.s1Skeleton, static_cast<PI>(16)).GetW() +
                      Access::GetPrecalculatedVolumeMtx(*p.s1Skeleton, static_cast<PI>(19)).GetW() -
                      Access::GetPrecalculatedVolumeMtx(*p.s1Skeleton, static_cast<PI>(20)).GetW();
    const float move = atan2f(dx, dz) * 57.29578f, feet = atan2f((float)f.GetX(), (float)f.GetZ()) * 57.29578f;
    float d = fmodf(fabsf(move - feet), 360.0f);
    if (d > 180.0f)
        d = 360.0f - d;
    run = d > 120.0f ? run + 1 : 0;
    if (run == 10 && logged < 20)
    {
        ++logged;
        const rw::math::vpu::Matrix44Affine cam = ::Sk8::Presentation::Get()->GetCameraPresentation().GetMatrix();
        const Vector3 rz = p.views->skeleton->GetEffectiveAnimToWorldTransform().GetZ();
        sk8pc::Logf("[offboard] backwards: moving %.0f deg at %.1f m/s, feet %.0f, root %.0f, camera %.0f deg, stick in %.2f,%.2f "
                    "out %.2f,%.2f, mag %.3f turn %.3f, update %d\n", move, sqrtf(dx * dx + dz * dz) * 15.0f, feet,
                    atan2f((float)rz.GetX(), (float)rz.GetZ()) * 57.29578f, atan2f((float)cam.GetZ().GetX(), (float)cam.GetZ().GetZ()) * 57.29578f,
                    gTraceStick[0], gTraceStick[1], gTraceStick[2], gTraceStick[3], p.ppi.mOB_Unk_A58, p.ppi.mOB_Turn, p.s1Ppi->mUpdateCount);
    }
}

/// Always on (playtest evidence, "does A always start a run?"): player 0 off board, one line when the sprint intent
/// (A, PPI word 4 bit 21) comes on and one 0.5 s later: the pad stick after Skate 1's dead zone (and the raw deflection
/// it comes from), the processed stick magnitude (OB_Mag) and the graph's MagScale (0 in the Stand states: then the
/// skater stays put), the Biped's gait / speed / speed intent. At most 200 presses per run.
void TraceSprintPress(Player &p, int state)
{
    static bool last = false;
    static int pending = -1, logged = 0;
    if (p.id != 0 || p.systems == NULL || p.systems->biped == NULL)
        return;
    const bool on = IsModState(state) && p.ppi.GetFlag(OBP::kPPI_W4_Run);
    const int u = p.s1Ppi->mUpdateCount;
    const char *b = reinterpret_cast<const char *>(p.systems->biped);
    const float *bf = reinterpret_cast<const float *>(b);
    const float sx = gTraceStick[0], sy = gTraceStick[1], pad = sqrtf(sx * sx + sy * sy);
    if (on && !last && logged < 200)
    {
        ++logged;
        pending = u + 30;
        sk8pc::Logf("[offboard] A press u=%d st=%d stick=%.2f,%.2f (pad %.2f, raw ~%.2f) mag=%.3f magscale=%.2f gait=%d speed=%.2f intent=%.2f\n",
                    u, state, sx, sy, pad, pad > 0.0f ? pad * 0.7f + 0.25f : 0.0f, p.ppi.mOB_Unk_A58, p.ppi.mOB_Unk_B30,
                    *reinterpret_cast<const int *>(b + 0x21C), bf[0x210 / 4], bf[0x244 / 4]);
    }
    else if (pending >= 0 && u >= pending)
    {
        pending = -1;
        sk8pc::Logf("[offboard] A press +0.5 s u=%d st=%d held=%d stick=%.2f,%.2f mag=%.3f magscale=%.2f gait=%d speed=%.2f intent=%.2f\n",
                    u, state, (int)on, sx, sy, p.ppi.mOB_Unk_A58, p.ppi.mOB_Unk_B30, *reinterpret_cast<const int *>(b + 0x21C),
                    bf[0x210 / 4], bf[0x244 / 4]);
    }
    last = on;
}

void TraceMove(Player &p, int state)
{
    static int on = -1;
    if (on < 0)
        on = getenv("OFFBOARD_TRACE_MOVE") ? 1 : 0;
    if (!on || p.id != 0)
        return;
    const ::Sk8::Physics::ProcessedPhysIn &s = *p.s1Ppi;
    {
        // the SkaterAnim stance flags, logged when they change
        ::Sk8::Skater::ISkaterAnim *ia = NULL;
        const ::Sk8::Skater::SkaterAnim *sa = (p.actor && p.actor->QueryInterface(&ia) && ia) ? static_cast<const ::Sk8::Skater::SkaterAnim *>(ia) : NULL;
        static int last = -1;
        const int now = sa ? ((int)Access::IsAnimBoardBackwards(*sa) | ((int)sa->GetIsMirrored() << 1) | ((int)sa->GetIsSwitch() << 2) |
                              ((int)sa->GetIsRidingFakie() << 3) | ((int)sa->GetNaturalStance() << 4)) : -1;
        if (now != last)
            sk8pc::Logf("[offboard] stance u=%d st=%d bb=%d mir=%d sw=%d fk=%d nat=%d flips=%d\n", s.mUpdateCount, state, now & 1, (now >> 1) & 1,
                        (now >> 2) & 1, (now >> 3) & 1, now >> 4, p.anim.boardBackwardsToggles);
        last = now;
    }
    const rw::math::vpu::Matrix44Affine root = p.views->skeleton->GetEffectiveAnimToWorldTransform();
    const rw::math::vpu::Matrix44Affine cam = ::Sk8::Presentation::Get()->GetCameraPresentation().GetMatrix();
    const rw::math::vpu::Vector3 r = root.GetW(), rz = root.GetZ(), d = s.mDeckTransform.GetW(), dz = s.mDeckTransform.GetZ();
    const rw::math::vpu::Vector3 v = s.mVelocity, c = s.mCentreOfMass, cv = s.mCentreOfMassVelocity, cw = cam.GetW(), cz = cam.GetZ();
    sk8pc::Logf("[offboard] mv u=%d st=%d root=%.3f,%.3f,%.3f yaw=%.1f deck=%.3f,%.3f,%.3f dyaw=%.1f vel=%.3f,%.3f,%.3f com=%.3f,%.3f,%.3f comv=%.3f,%.3f,%.3f "
                "cam=%.3f,%.3f,%.3f cyaw=%.1f cpitch=%.1f ls=%.2f,%.2f lso=%.2f,%.2f rs=%.2f,%.2f turn=%.3f mag=%.3f in=%.3f,%.3f,%.3f bv=%.3f,%.3f,%.3f look=%.2f,%.2f lh=%.4f ys=%.4f fe=%.4f dcom=%.3f,%.3f,%.3f fsj=%d ijv=%.3f,%.3f,%.3f ctd=%.3f,%.3f,%.3f\n",
                s.mUpdateCount, state, (float)r.GetX(), (float)r.GetY(), (float)r.GetZ(),
                atan2f((float)rz.GetX(), (float)rz.GetZ()) * 57.29578f, (float)d.GetX(), (float)d.GetY(), (float)d.GetZ(),
                atan2f((float)dz.GetX(), (float)dz.GetZ()) * 57.29578f, (float)v.GetX(), (float)v.GetY(), (float)v.GetZ(),
                (float)c.GetX(), (float)c.GetY(), (float)c.GetZ(), (float)cv.GetX(), (float)cv.GetY(), (float)cv.GetZ(),
                (float)cw.GetX(), (float)cw.GetY(), (float)cw.GetZ(), atan2f((float)cz.GetX(), (float)cz.GetZ()) * 57.29578f,
                asinf((float)cz.GetY()) * 57.29578f, gTraceStick[0], gTraceStick[1], gTraceStick[2], gTraceStick[3],
                gTraceStick[4], gTraceStick[5], p.ppi.mOB_Turn, p.ppi.mOB_Unk_A58,
                (float)p.ppi.mOB_InputDirection.GetX(), (float)p.ppi.mOB_InputDirection.GetY(), (float)p.ppi.mOB_InputDirection.GetZ(),
                (float)p.ppi.mOB_BodyVelocity.GetX(), (float)p.ppi.mOB_BodyVelocity.GetY(), (float)p.ppi.mOB_BodyVelocity.GetZ(),
                p.ppi.mOffBoardLookAtX, p.ppi.mOffBoardLookAtY, p.camera.traceHeading, p.camera.traceYawStep, p.camera.traceFreeCamElevation,
                p.camera.dampedComOut[0], p.camera.dampedComOut[1], p.camera.dampedComOut[2], s.mFramesSinceJumpCorrect,
                (float)s.mLastIntendedJumpVel.GetX(), (float)s.mLastIntendedJumpVel.GetY(), (float)s.mLastIntendedJumpVel.GetZ(),
                (float)s.mComToDeckDelta.GetX(), (float)s.mComToDeckDelta.GetY(), (float)s.mComToDeckDelta.GetZ());
    // running evidence (session 20): the Biped's gait / cadence / intents (sk83 offsets, as the Skate 3 sampler
    // sk83s20.py reads them), and once its attribute copies (+0x234..+0x5F0) as floats
    if (p.systems != NULL && p.systems->biped != NULL)
    {
        const char *b = reinterpret_cast<const char *>(p.systems->biped);
        const float *bf = reinterpret_cast<const float *>(b);
        const char *ga = reinterpret_cast<const char *>(p.systems->offboardGroundAnalyzer);   // +0x60 OBGroundResult
        static bool attrDone = false;
        if (!attrDone)
        {
            attrDone = true;
            char buf[4096];
            int n = 0;
            for (int o = 0x234; o < 0x5F0 && n < (int)sizeof(buf) - 16; o += 4)
                n += snprintf(buf + n, sizeof(buf) - n, "%g,", bf[o / 4]);
            sk8pc::Logf("[offboard] bpattr %s\n", buf);
        }
        sk8pc::Logf("[offboard] bp u=%d gait=%d ph=%.4f rate=%.4f tph=%.3f spd=%.3f si=%.3f ti=%.3f rt=%.3f rht=%.3f vbt=%.3f tlt=%.3f yr=%.3f "
                    "bv=%.3f,%.3f,%.3f col=%d sl=%d air=%d slope=%.3f stype=%d gflags=%X\n", s.mUpdateCount, *reinterpret_cast<const int *>(b + 0x21C),
                    bf[0x220 / 4], bf[0x224 / 4], bf[0x228 / 4], bf[0x210 / 4], bf[0x244 / 4], bf[0x248 / 4], bf[0x24C / 4], bf[0x250 / 4],
                    bf[0x254 / 4], bf[0x258 / 4], bf[0x200 / 4], bf[0x170 / 4], bf[0x174 / 4], bf[0x178 / 4], (int)b[0x214], (int)b[0x217], (int)b[0x216],
                    ga ? *reinterpret_cast<const float *>(ga + 0x100) : 0.0f, ga ? *reinterpret_cast<const int *>(ga + 0x104) : -1,
                    ga ? *reinterpret_cast<const unsigned *>(ga + 0x10C) : 0u);
    }
    // facing evidence (walking backwards): the feet's heading, toe base - foot of both feet (physics parts 15 / 16,
    // 19 / 20), as atan2(x, z) in degrees
    if (IsModState(state))
    {
        using namespace rw::math::vpu;
        typedef ::Sk8::Physics::SkeletonData::PartIndex PI;
        const Vector3 f = Access::GetPrecalculatedVolumeMtx(*p.s1Skeleton, static_cast<PI>(15)).GetW() -
                          Access::GetPrecalculatedVolumeMtx(*p.s1Skeleton, static_cast<PI>(16)).GetW() +
                          Access::GetPrecalculatedVolumeMtx(*p.s1Skeleton, static_cast<PI>(19)).GetW() -
                          Access::GetPrecalculatedVolumeMtx(*p.s1Skeleton, static_cast<PI>(20)).GetW();
        const Vector3 af = p.views->skeleton->GetAnimPartTransformWorld(15).GetW() - p.views->skeleton->GetAnimPartTransformWorld(16).GetW() +
                           p.views->skeleton->GetAnimPartTransformWorld(19).GetW() - p.views->skeleton->GetAnimPartTransformWorld(20).GetW();
        ::Sk8::Skater::ISkaterAnim *ia = NULL;
        const ::Sk8::Skater::SkaterAnim *sa = (p.actor && p.actor->QueryInterface(&ia) && ia) ? static_cast<const ::Sk8::Skater::SkaterAnim *>(ia) : NULL;
        sk8pc::Logf("[offboard] face u=%d feet=%.1f animfeet=%.1f bb=%d mir=%d sw=%d fk=%d nat=%d flips=%d\n", s.mUpdateCount,
                    atan2f((float)f.GetX(), (float)f.GetZ()) * 57.29578f, atan2f((float)af.GetX(), (float)af.GetZ()) * 57.29578f,
                    sa ? (int)Access::IsAnimBoardBackwards(*sa) : -1, sa ? (int)sa->GetIsMirrored() : -1, sa ? (int)sa->GetIsSwitch() : -1,
                    sa ? (int)sa->GetIsRidingFakie() : -1, sa ? (int)sa->GetNaturalStance() : -1, p.anim.boardBackwardsToggles);
    }
    // board in the hand (bug 5 evidence): the deck in the right hand's frame, physics (deck vs part 7) and animation
    // (anim part 0 SKATEBOARD_ROOT vs anim part 7), position and the deck's z / y axes
    if (IsModState(state))
    {
        using namespace rw::math::vpu;
        const Matrix44Affine hand = Access::GetPrecalculatedVolumeMtx(*p.s1Skeleton, static_cast< ::Sk8::Physics::SkeletonData::PartIndex>(7));
        const Matrix44Affine physRel = Mult(s.mDeckTransform, InverseOfMatrixWithOrthonormal3x3(hand));
        const Matrix44Affine animHand = p.views->skeleton->GetAnimPartTransform(7);
        const Matrix44Affine animBoard = p.views->skeleton->GetAnimPartTransform(0);
        const Matrix44Affine animRel = Mult(animBoard, InverseOfMatrixWithOrthonormal3x3(animHand));
        const Vector3 handErr = hand.GetW() - p.views->skeleton->GetAnimPartTransformWorld(7).GetW();
        const Vector3 deckErr = s.mDeckTransform.GetW() - p.views->skeleton->GetAnimPartTransformWorld(0).GetW();
        sk8pc::Logf("[offboard] handerr u=%d hand=%.3f,%.3f,%.3f deck=%.3f,%.3f,%.3f\n", s.mUpdateCount, (float)handErr.GetX(), (float)handErr.GetY(), (float)handErr.GetZ(), (float)deckErr.GetX(), (float)deckErr.GetY(), (float)deckErr.GetZ());
        sk8pc::Logf("[offboard] hand u=%d phys=%.3f,%.3f,%.3f pz=%.2f,%.2f,%.2f py=%.2f,%.2f,%.2f anim=%.3f,%.3f,%.3f az=%.2f,%.2f,%.2f ay=%.2f,%.2f,%.2f\n",
                    s.mUpdateCount, (float)physRel.GetW().GetX(), (float)physRel.GetW().GetY(), (float)physRel.GetW().GetZ(),
                    (float)physRel.GetZ().GetX(), (float)physRel.GetZ().GetY(), (float)physRel.GetZ().GetZ(),
                    (float)physRel.GetY().GetX(), (float)physRel.GetY().GetY(), (float)physRel.GetY().GetZ(),
                    (float)animRel.GetW().GetX(), (float)animRel.GetW().GetY(), (float)animRel.GetW().GetZ(),
                    (float)animRel.GetZ().GetX(), (float)animRel.GetZ().GetY(), (float)animRel.GetZ().GetZ(),
                    (float)animRel.GetY().GetX(), (float)animRel.GetY().GetY(), (float)animRel.GetY().GetZ());
    }
}
} // namespace

void FillPhysOut(HiLOD &player)
{
    Player *p = Running(player);
    if (!p)
        return;
    CheckFinite(*p, "Update4 incl. HC1 (at H12)");
    OBP::PhysOut *view = &p->physOut;
    const int state = CurrentState(player);
    p->state.mPhysicsState = state;
    p->state.mIsOffboard = IsModState(state);                 // sk83 0x830A095C: category == OFFBOARD
    p->state.mIsOffboardGround = state == kState_BipedGround;  // sk83 0x830A0988
    // OFFBOARD_TRACE_MOUNTSPEED=1 (test): player 0's speeds at each state change and 15 / 30 / 60 updates after a mount
    if (p->id == 0 && getenv("OFFBOARD_TRACE_MOUNTSPEED"))
    {
        static int lastState = -1, sinceMount = 1000;
        const rw::math::vpu::Vector3 com = p->s1Ppi->mCentreOfMassVelocity, board = p->s1Ppi->mVelocity;
        const float comH = sqrtf((float)com.GetX() * (float)com.GetX() + (float)com.GetZ() * (float)com.GetZ());
        const float boardH = sqrtf((float)board.GetX() * (float)board.GetX() + (float)board.GetZ() * (float)board.GetZ());
        if (state != lastState)
        {
            if (IsModState(lastState) && !IsModState(state))
                sinceMount = 0;
            sk8pc::Logf("[offboard] mountspeed state %d -> %d: com h %.3f board h %.3f\n", lastState, state, comH, boardH);
            lastState = state;
        }
        ++sinceMount;
        if (sinceMount <= 5 || sinceMount == 15 || sinceMount == 30 || sinceMount == 60)
            sk8pc::Logf("[offboard] mountspeed +%d updates after the mount: state %d com h %.3f board h %.3f\n", sinceMount, state, comH, boardH);
    }
    p->state.mPhysicsRequestsDismount = SessionMarkerRequestsDismount(*p, state);   // RETAIL 0x82DB6EC0: spawn off board after a teleport
    p->collision.mNumWheelsInContact = p->s1Ppi->mNumWheelsInContact;
    p->systemReckoning.mCentreOfMassVelocity = p->s1Ppi->mCentreOfMassVelocity;
    p->systemReckoning.mUpVector = p->s1Ppi->mUpVector;
    // the systems every state reports (sk83 Update5)
    if (!(Skip() & 16))
    {
        p->systems->skateboardController->FillPhysOut(view);
        p->systems->landingOnDeckManager->FillPhysOut(view);
        p->systems->offboardTrajectorySelector->FillPhysOut(view);   // sk83 0x83099090
        p->systems->biped->FillPhysOut(view);   // sk83 Update5 (HiLOD+0x73C, 0x8305B9A0): proxy velocity, cadence, gait (LocoState)
        UpdateStandingOnObject(*p, state);       // RETAIL ProcessOutput 0x82DB6EC0: PhysOut_OffBoard +256 / +260 / +264
    }
    // RETAIL (session 26): PhysOut_Grinds +324 mIsDroppingIn (sk83 +0x144) is the drop-in grind state's flag (retail
    // FillPhysOut 0x82D42788: Grinds +324 = state +97); the motion graph's Mount.Ground.OutOfDropIn ->
    // OnBoard.Grinding.DroppingIn needs it. Skate 1 has no drop-in grind state: its coping drop-in is a tipslide entered
    // from the ground (GrindInvestigator GRIND_ENTRY_DROP_IN). The flag is set for the grind that follows the off-board
    // drop-in release (OB_DropIn -> PHYSICS_GROUND -> grind within 30 updates) and held until that grind ends; Skate 1's
    // own on-board tipslides never set it (its skating stays as it was).
    {
        // the current state (the PPI's category is still last update's on the first grind update)
        const bool inGrind = state >= ::Sk8::Physics::PHYSICS_STATE_GRIND_BOARDSLIDE && state <= ::Sk8::Physics::PHYSICS_STATE_GRIND_BACKSLASH;
        if (IsModState(state))
        {
            p->dropInLatch = p->ppi.GetFlag(OBP::kPPI_Att_OB_DropIn);
            p->dropInGroundUpdates = 0;
        }
        else if (p->dropInLatch && !inGrind)
        {
            // waiting for the coping tipslide on the board's ground (session 27: also GROUND_ANIMATION, which the release
            // anim's animated board can give for a few updates)
            const bool waiting = p->grinds.mIsDroppingIn == false &&
                                 (state == ::Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND || state == ::Sk8::Physics::PHYSICS_STATE_GROUND_ANIMATION) &&
                                 ++p->dropInGroundUpdates <= 30;
            if (!waiting)
                p->dropInLatch = false;
        }
        if (!inGrind)
            p->dropInGrind = false;   // retail Grind_Common::Enter 0x82D3F318 clears +97 / +98 / +99 for every grind
        // retail FillPhysOut 0x82D42788: Grinds +324 = +97, set by the tipslide's drop-in branch (H46, session 27)
        const bool droppingIn = p->dropInLatch && inGrind && p->dropInGrind;
        if (droppingIn != p->grinds.mIsDroppingIn && p->id == 0)
            sk8pc::Logf("[offboard] dropping in %d (state %d, update %d)\n", (int)droppingIn, state, p->s1Ppi->mUpdateCount);
        p->grinds.mIsDroppingIn = droppingIn;
        // OFFBOARD_TRACE_DROPIN (session 27): Skate 1's wipeout requests of this update on the board (drop-in evidence)
        static const bool traceDropIn = getenv("OFFBOARD_TRACE_DROPIN") != NULL;
        if (traceDropIn && p->id == 0 && !IsModState(state))
        {
            ::Sk8::Physics::Wipeout *w = Access::Wipeout(player);
            for (int t = 0; w && t < ::Sk8::Physics::Wipeout::kNumWipeoutTypes; ++t)
                if (w->DoesPlayerRequestWipeoutOfType(static_cast< ::Sk8::Physics::Wipeout::WipeoutType>(t)))
                    sk8pc::Logf("[offboard] wipeout request %d (state %d, update %d)\n", t, state, p->s1Ppi->mUpdateCount);
        }
    }
    // sk83 Skeleton::FillPhysOut (0x82E8BA08 at 0x82E8C418..0x82E8C49C): PhysOut_Skeleton +0x00 = the effective
    // anim-to-world z axis, +0x1B0 = the whole matrix. Skate 1 has neither field (type_map "add"); they were left zero,
    // so the off-board stick (PlayerUI 0x82A2A7F8) and ActionGraphInputListener's look-at frame used a fallback.
    {
        const rw::math::vpu::Matrix44Affine effective = p->views->skeleton->GetEffectiveAnimToWorldTransform();
        p->skeleton.mEffectiveAnimZ = effective.GetZ();
        p->skeleton.mEffectiveSkeletonRootMatrix = effective;
        if (p->id == 0 && state == kState_BipedGround && getenv("OFFBOARD_TRACE_DISP") && (p->s1Ppi->mUpdateCount % 10) == 0)
        {
            // heading drift evidence: the presented camera's look direction vs the skater's effective root z and the
            // movement direction (the skeleton root's velocity), degrees about y
            const rw::math::vpu::Matrix44Affine cam = ::Sk8::Presentation::Get()->GetCameraPresentation().GetMatrix();
            const rw::math::vpu::Vector3 v = p->s1Ppi->mVelocity;
            sk8pc::Logf("[offboard] heading cam=%.2f rootZ=%.2f vel=%.2f speed=%.2f turn=%.4f\n",
                        atan2f((float)cam.GetZ().GetX(), (float)cam.GetZ().GetZ()) * 57.29578f,
                        atan2f((float)effective.GetZ().GetX(), (float)effective.GetZ().GetZ()) * 57.29578f,
                        atan2f((float)v.GetX(), (float)v.GetZ()) * 57.29578f,
                        sqrtf((float)v.GetX() * (float)v.GetX() + (float)v.GetZ() * (float)v.GetZ()), p->ppi.mOB_Turn);
        }
    }
    Audio::PublishPhysics(player);
    UpdateDampedCom(*p);   // sk83 Update5: PhysOutConditioner_Physics::UpdateDampedComPos 0x830DD9B0 (the off-board camera anchor)
    TraceMove(*p, state);
    DetectBackwards(*p, state);
    TraceSprintPress(*p, state);
    TraceCars(*p, state);
    TraceWorld(*p, state);
    TraceCarryGrip(*p, state);
    if (p->id == 0 && state == kState_BipedGround && getenv("OFFBOARD_TRACE") && (p->s1Ppi->mUpdateCount % TraceEvery()) == 0)
        sk8pc::Logf("[offboard] fill loco=%d cadence=%.3f\n", p->offBoard.mLocoState, p->offBoard.mCadence);
    // OFFBOARD_TRACE_DISP=1: every update off board, the collision drive strength and the per-part translation error
    // (legs / hips / neck) that Skeleton::CalculateHookToHips turns into mMaxDisplacement (squash check evidence)
    {
        static int traceDisp = -1;
        if (traceDisp < 0)
            traceDisp = getenv("OFFBOARD_TRACE_DISP") ? 1 : 0;
        if (traceDisp && p->id == 0 && state >= 200 && state < 300 && p->s1PhysOut)   // on-board air: the TimeToLand condition's inputs
        {
            const ::Sk8::Physics::PhysOut_Air *air = p->s1PhysOut->GetAir();
            sk8pc::Logf("[offboard] onair st=%d trajValid=%d trajCollisionTime=%.3f\n", state, (int)air->GetIsTrajValid(),
                        air->GetTrajCollisionTime());
        }
        if (traceDisp && p->id == 0 && IsModState(state))
        {
            ::Sk8::Physics::Skeleton &s1 = *p->s1Skeleton;
            ::Sk8::Physics::SkeletonState &ss = Access::SkeletonState(s1);
            char buf[512];
            int n = 0;
            for (int i = 1; i < 24 && n < 480; ++i)
            {
                const rw::math::vpu::Vector3 e = ss.GetTranslationError(static_cast< ::Sk8::Physics::SkeletonData::PartIndex>(i));
                n += sprintf(buf + n, "%s%.2f", i > 1 ? "," : "", (float)rw::math::vpu::Magnitude(e).GetFloat());
            }
            sk8pc::Logf("[offboard] disp st=%d upd=%d g=%.3f maxd=%.3f proxy=%d err=%s\n", state, p->s1Ppi->mUpdateCount,
                        Access::SkeletonBody(s1)->GetCollisionInfo().GetGeneralDriveStrength(), Access::SkelMaxDisplacement(s1),
                        (int)p->views->skeleton->mSkeletonProxyVolumeEnabled, buf);
        }
    }
    // OFFBOARD_TRACE: the off-board air output every 5 updates in BIPED_AIR / LANDINGONDECK (bring-up evidence)
    if (p->id == 0 && (state == kState_BipedAir || state == kState_LandingOnDeck) && getenv("OFFBOARD_TRACE") && (p->s1Ppi->mUpdateCount % 5) == 0)
    {
        const OBP::PhysOut_OffBoard &ob = p->offBoard;
        const rw::math::vpu::Vector3 root = p->views->skeleton->mAnimToWorldTransform.wAxis;
        sk8pc::Logf("[offboard] air st=%d ttl=%.3f total=%.3f apex=%.3f landPos=%.2f,%.2f,%.2f startV=%.2f,%.2f,%.2f comV=%.2f,%.2f,%.2f canLand=%d root=%.2f,%.2f,%.2f\n",
                    state, ob.mTimeToLand, ob.mTotalTimeToLand, ob.mTrajTimeToApex, (float)ob.mLandingPos.GetX(), (float)ob.mLandingPos.GetY(),
                    (float)ob.mLandingPos.GetZ(), (float)ob.mTrajStartVelocity.GetX(), (float)ob.mTrajStartVelocity.GetY(), (float)ob.mTrajStartVelocity.GetZ(),
                    (float)ob.mAirComVelocity.GetX(), (float)ob.mAirComVelocity.GetY(), (float)ob.mAirComVelocity.GetZ(), (int)ob.mCanLandOnSkateboard,
                    (float)root.GetX(), (float)root.GetY(), (float)root.GetZ());
    }
}

} // namespace OffBoard
} // namespace Mods
