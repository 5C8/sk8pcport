// offboard_hooks.h -- the OffBoard mod's interface to Skate 1 (Skate1PC): every function a marked hook point
// in Skate 1's code calls, and nothing else. Designed in skate3-offboard-decomp
// docs/MOD_DESIGN.md; force-included through the generated sk8mods_config.h (mods/mods.cmake).
//
// Rules (docs/MOD_DESIGN.md section 1):
//   - Force-included into every game TU only when the mod is built (SK8_MOD_OFFBOARD=ON, through the generated
//     sk8mods_config.h). Skate 1's files never #include it; their hook lines are SK8_MOD_offboard(...), which
//     expands to nothing when the mod is off.
//   - Forward declarations only: this header must not pull Skate 1 headers into every TU. State numbers are
//     passed as int (an ePhysicsState value), complex template arguments as void pointers.
//   - Each function is safe to call before OnBoot, for players the mod does not know, and while the mod is
//     switched off in the settings: it then does nothing / returns the "Skate 1 unchanged" answer.
#pragma once

namespace InputDevices { struct CacheLine; }
namespace rw { namespace math { namespace vpu { class Vector3; class Matrix44Affine; } } }
namespace Anim {
class DataBase;
class PlaybackData;
class Animatable;
struct DataHeaderSt;
namespace AnimTree { class Animation; class Clip; class ChannelBlend; class Attributes; class BlendPoseBuffer; }
}
namespace Util { template <int size> class FastString; }
namespace Sk8 {
namespace Camera { class ShotDatabase; class ShotInstance; }
namespace Skater { class MgAttributes; }
class Actor;
class Entity;
class Intents;
namespace Input { class InputSK8; }
namespace Physics {
class PhysicalPlayerHiLOD;
class PhysicalPlayerStateChanger;
class PhysOutConditioner_Physics;
class Skateboard;
class Skeleton;
struct PhysOut;
struct ProcessedPhysIn;
}
}

namespace Mods {
namespace OffBoard {

// ---- constants (also usable in case labels) ---------------------------------------------------------------
// The mod's physics states: a free range so Skate 1's ePhysicsState is untouched (Skate 1 uses 500..503 for
// Sleeping / Nonspecific / Teleporting / UpperLimit). sk83 numbers in brackets.
enum
{
    kState_BipedGround   = 800,   // sk83 500 PHYSICS_STATE_BIPED_GROUND
    kState_BipedAir      = 801,   // sk83 501 PHYSICS_STATE_BIPED_AIR
    kState_Pushing       = 802,   // sk83 502 PHYSICS_STATE_OFFBOARD_PUSHING (phase 2)
    kState_LandingOnDeck = 803,   // sk83 503 PHYSICS_STATE_LANDINGONDECK
    kCategory            = 800,   // sk83 500 PHYSICS_CATEGORY_OFFBOARD
    kFiltered_OffBoard    = 6,    // sk83 filtered OFFBOARD (Skate 1's enum ends at NUM = 6)
    kFiltered_OffBoardAir = 7     // sk83 filtered OFFBOARD_AIR
};

inline bool IsModState(int state) { return state >= kState_BipedGround && state <= kState_LandingOnDeck; }
// H56 Skeleton::UpdatePostPhysics_PostWipeoutCheck (physics/skeleton/physicsskeleton.cpp): true = no post-physics foot
// IK this update (Skate 1's DoPostPhysicsFootIK: feet on the deck held to it, a foot gone into the deck pushed out).
// Retail Skate 3 (0x82BD83E0, sk83 0x82E8B640) skips it in the off-board category (PPI state 800..803); the push-out
// kicked each foot 0.2 m off the board for one or two updates as the air-mount animation put it on (session 36). Also
// skipped in the air that follows a mount (PHYSICS_AIR / KNOWN_AIR, Player::airAfterMount): see physics_hooks.cpp.
bool NoPostPhysicsFootIK(const Sk8::Physics::ProcessedPhysIn &ppi);

// ---- boot / data --------------------------------------------------------------------------------------------
void OnBoot();                                                   // H01 sk8appman.cpp, after skater.vlt
void AddSkaterAnimDatabases(Anim::PlaybackData &playbackData);   // H02 Sim.cpp, per skater, after animationDB
bool IsAnimNodeType(int headerType);                              // H03 DataBase::SetDBContent, unknown type
Anim::AnimTree::Animation *BuildAnimNode(const Anim::DataBase &db, void *treePool,
                                         const Anim::DataHeaderSt *hdr, const void *constructionMap);  // H04
bool ClipAddTimeByPhase(Anim::AnimTree::Clip &clip);               // H05 Clip::AddTime, phase-driven clips
// H54 Sim.cpp, each hand (0 left, 1 right): Skate 3's hand poses past Skate 1's 45 (SkaterOffBoard<Side>Hand.abin, clip
// OB_POSES), registered after Skate 1's so the off-board clips' hand keys 45.. (the deck grip) name them. ExtraHandPoses
// = the room the hand's anim command system needs for them (0 = none); RegisterHandPoses adds the database to the hand's
// playback data and registers the frames (treePool = Sim.cpp's PoolStack<Animation>). Skate 1's clips name 0..44 only.
unsigned int ExtraHandPoses(int hand);                              // H54 MaxRegisteredSQTBuffers
void RegisterHandPoses(int hand, Anim::PlaybackData &playbackData, void *treePool);   // H54 after the Poses loop

/// H06 Animatable::AddTime: the phase (cadence) of the animatable whose tree is being advanced, for H05.
class PhaseScope
{
public:
    explicit PhaseScope(const Anim::Animatable *animatable);
    ~PhaseScope();
private:
    PhaseScope(const PhaseScope &);
    PhaseScope &operator=(const PhaseScope &);
    float mSavedPhase;
    bool mSavedValid;
};

// ---- physics --------------------------------------------------------------------------------------------------
void OnPlayerCreated(Sk8::Physics::PhysicalPlayerHiLOD &player);   // H07 ctor, after the first SetPhysicsState
void OnPlayerDestroyed(Sk8::Physics::PhysicalPlayerHiLOD &player); // H08 dtor, first statement
void ProcessInput(Sk8::Physics::PhysicalPlayerHiLOD &player);      // H09 Update1, after the ground position
void AfterStateUpdate(Sk8::Physics::PhysicalPlayerHiLOD &player);  // H10 Update3, after mPhysicsState->Update()
void PostStateUpdate(Sk8::Physics::PhysicalPlayerHiLOD &player);   // H10b Update3, last statement (state PostUpdate)
bool SetPhysicsState(Sk8::Physics::PhysicalPlayerHiLOD &player, int newState);   // H11: true = done by the mod
void FillPhysOut(Sk8::Physics::PhysicalPlayerHiLOD &player);       // H12 Update5, after the state's FillPhysOut
bool IsOffBoardCategory(Sk8::Physics::PhysicalPlayerHiLOD &player); // H20 Update4: no bad-board wipeout off board (sk83 0x8309BB98)
bool SkeletonUpdatePostPhysics(Sk8::Physics::PhysicalPlayerHiLOD &player);  // HC1 Update4: true = the mod ran the off-board one
int SuggestFromModState(Sk8::Physics::PhysicalPlayerStateChanger &changer, int currentState);          // H13
int FilterSuggestedState(Sk8::Physics::PhysicalPlayerStateChanger &changer, int currentState, int suggested);  // H14
int FilteredStateOf(Sk8::Physics::PhysOutConditioner_Physics &conditioner, int physicsState);         // H16
// H25 / H26 Skateboard (sk83 UpdatePostPhysics 0x82EB7EE0: `else if (HasAcceleratedStrangely() && !+0x102)`; TeleportReset
// 0x82EB63B0 clears +0x102): the mod's board-animated flag (set by the ported EnableBoardAnimation*).
bool SkateboardAnimated(const Sk8::Physics::Skateboard &skateboard);                                // H25
void SkateboardTeleportReset(const Sk8::Physics::Skateboard &skateboard);                           // H26
// H41 SkateboardBody::UpdatePostPhysics (sk83 0x82EB74A0): the angular drag of a wheel touching the ground; a board the
// mod set free (sk83 flag 0x80) gets kFreeSkateboardWheelInertia, anything else Skate 1's 0.
float FreeBoardWheelDrag(const Sk8::Physics::Skateboard &skateboard, float drag);                  // H41
// H27 / H28 camera (sk83 0x830E6158: off board the camera subject is PhysOut_Skeleton +0x1B0, the effective skeleton
// root, position and rotation): the subject matrix (H27, GameCameraController) and the skateboard anchor position (H28,
// SkateboardAnchorPoint::GetRawPosition). NULL = Skate 1 unchanged.
const rw::math::vpu::Matrix44Affine *OffBoardCameraSubject(const Sk8::Physics::PhysOut *physOut);   // H27
// H28..H32 sk83's off-board camera (camera/camera_offboard.cpp; the off-board shots keep sk83's CompassNorth 6 / Anchor 5):
const rw::math::vpu::Vector3 *OffBoardCameraAnchor(const Sk8::Physics::PhysOut *physOut);   // H28 damped COM, NULL = unchanged
// (H29 / H31 / H32 are keyed by the camera Rig: Skate 1 runs more than one GameCameraController on a skater)
float CameraLeashHeading(const void *rig);                                                   // H29 compass north 6
void UpdateCameraOffBoard(const void *rig, const Sk8::Physics::PhysOut *physOut, int compassNorth, const char *shotName,
                          const rw::math::vpu::Vector3 &cameraPosition, float dt);           // H31 leash + free cam
float CameraFreeCamElevation(const void *rig);                                               // H32 radians (0 = unchanged)
// H42..H44 off board the camera follows the skater only (sk83's off-board camera has no board in it): the camera's
// board point (H42: FrameComposer's board / grind point, the launch distance, the take-off height and the air
// collision tests) is the presented anchor 1.0 m down the up vector (the deck, carried over to the skater during the
// mount / dismount hand-over), the compass gets no deck spin and the skater's velocity (H43), and the signed subject
// speed compares with the skater's facing (H44). NULL = Skate 1 unchanged.
const rw::math::vpu::Vector3 *OffBoardCameraBoardPoint(const Sk8::Physics::PhysOut *physOut);   // H42
// H45 FrameComposer::DoSingleFraming: what the shot's reference point moves by when the shot's sk83 row looks at the
// damped COM (camera_shots ReferenceWeightDampedCOM; the converter folds it into COMWeight): its share of the weights
// times (damped COM - COM). Zero for any other shot, without a player or with the mod off.
rw::math::vpu::Vector3 OffBoardCameraReferenceDelta(const Sk8::Actor *actor, const Sk8::Camera::ShotInstance &shot);

// ---- session marker (glue/session_marker.cpp) --------------------------------------------------------------------
// RETAIL (Skate 3 TU default.xex): SessionMarker::VerifySkatingSessionMarkerRules 0x8289B928 also lets the marker be set
// in the off-board category when the state is BIPED_GROUND; the use rule (IsSafeToUseSessionMarker 0x828977A8) does not
// look at the category. PlayerUI's set stores "on board" (= !PhysOut_State +75, the IsOffboard byte Actor::IsOnBoard
// 0x8258E9A8 reads) with the marker (SetSessionMarker 0x8289B6D8, +5452), the use passes it to
// StateMessage_TeleportToPosition 0x825582D0, and PhysState_Teleporting::FillPhysOut 0x82D43280 exits the teleport to
// PHYSICS_GROUND (on board) or BIPED_GROUND (off board).
int SessionMarkerRule(const Sk8::Physics::PhysOut *physOut, bool use);    // H47: -1 = Skate 1's rule, else 0 / 1
void SessionMarkerStored(const rw::math::vpu::Matrix44Affine &marker);     // H47 SetSessionMarker: a marker was stored
const rw::math::vpu::Matrix44Affine *SessionMarkerTransform(const Sk8::Actor &actor);   // H48 set: NULL = Skate 1's
void SessionMarkerUsed(const Sk8::Actor &actor, const rw::math::vpu::Matrix44Affine &marker);   // H48 use: teleport sent
void TeleportExitOffBoard(const Sk8::Physics::ProcessedPhysIn *ppi, const rw::math::vpu::Matrix44Affine &resetTransform);   // H49: the teleport finishes

// ---- the world's player position (session 33) --------------------------------------------------------------------
// H50 Actor::GetPosition / GetTransform (entity/actor.cpp): the position every world system follows (stream focus,
// living-world census spawn / cull, key distances, pedestrian reactions, mini map, ...). Off board (and in a wipeout
// that began off board) the skater's root as retail Skate 3's Actor (PhysOut_Skeleton root matrix; effective = the
// effective one); NULL = Skate 1's board transform (always on board). glue/world_focus.cpp.
const rw::math::vpu::Matrix44Affine *OffBoardActorTransform(const Sk8::Actor &actor, bool effective);
// H51 SkaterMotionGraph::AddMgAttribute (entity/skatermotiongraph.h): Skate 1 keeps a frame's motion graph attributes in a
// fixed vector of 10 with no overflow. Off-board graph paths (retail graphs + the OnCar layer) can ask for more: false =
// the vector is full and the row is dropped (logged once per name) instead of written past the end. True while it fits.
bool MgAttributeFits(const Sk8::Skater::MgAttributes &attributes, const Util::FastString<30> &name);
// H52 Skeleton::UpdateWipeout (physics/skeleton/physicsskeleton.cpp), in place of UpdateRootTransforms: in a wipeout that
// began off board the ragdoll's root follows the body's centre of mass as retail Skate 3 / Skate 2
// (Skeleton::UpdateRootTransformsWipeout), not the board (dropped, thrown or hidden 1000 m up). false = Skate 1's update.
bool WipeoutRootFromBody(Sk8::Physics::Skeleton &skeleton, float dt);
// H53 RAINMan::UpdateOnRoadPoints (livingworld/RainMan.cpp): the points traffic brakes for. Skate 1 (and retail) see only
// the board's deck. Off board: bit 1 = also the skater's root in point (not while he stands on a car, so cars can be
// ridden), bit 0 = leave out the deck (a board held in the hand or hidden). 0 = Skate 1's (always on board).
int OffBoardRoadPoints(const Sk8::Actor &actor, rw::math::vpu::Vector3 &point);
// H55 CharacterGesture::Update (state/content/MotionGraphBehaviours.cpp): off board the hand carrying the board counts as
// busy, so a gesture plays Skate 1's one-handed animation on the free hand and the board hand keeps its grip (user
// decision, session 34). Bit 0 = the right (back-side) gesture channel is blocked, bit 1 = the left; 0 = Skate 1's choice.
int GestureBoardHands(const Sk8::Entity *entity);
// H57 ChannelBlend::EvalBlendPose (anim/animtree/channelblend.cpp), guards `buffer.Blend(channelBuffer, mBlendCoef)`: a
// one-handed gesture channel of a skater carrying the board off board blends the hand poses of every stream but the
// carrying hand's, which keeps the grip of the animation below (session 37b). false = Skate 1's Blend runs.
bool GestureBlendPose(const Anim::AnimTree::ChannelBlend *node, Anim::AnimTree::BlendPoseBuffer &buffer,
                      Anim::AnimTree::BlendPoseBuffer &channelBuffer, float coef);

// ---- input / audio ----------------------------------------------------------------------------------------------
void FillIntents(int playerId, Sk8::Input::InputSK8 *input, Sk8::Intents &actionGraphIntents);   // H17
void PlayerStickInput(int playerIndex, InputDevices::CacheLine &cacheLine);                      // H18
int PlayerSFXFlags();                                                                             // H19
// H21/H22 ChannelBlend (sk83 Init / InitForTransition keep TransitionTo's third bool in flag bit 6 and
// GetAttributes 0x82FFE4E8 then merges the channel animation's attributes over the base's): Skate 1 has neither.
void ChannelBlendInit(const Anim::AnimTree::ChannelBlend *node);                                  // H21 Init
bool ChannelBlendAttributes(const Anim::AnimTree::ChannelBlend *node, const Anim::AnimTree::Animation *baseAnim,
                            const Anim::AnimTree::Animation *channelAnim, Anim::AnimTree::Attributes &attributes,
                            unsigned char f);                                                    // H22 GetAttributes: true = done
// H23/H24 SkeletonCollision::Update (sk83 0x82E7F4D8 off-board fragments; HC1 sets the context around the body's
// UpdatePostPhysics): the off-board ground-plane test and the off-board contact part velocity.
bool SkelCollisionWalking();                                                                       // sk83 info.mIsOffboard
bool SkelCollisionOffBoardAny();                                                                   // mIsOffboard || mIsOffboardAir
bool IsGroundPlaneOffBoard(const rw::math::vpu::Vector3 &contactPos, const rw::math::vpu::Vector3 &groundPos,
                           const rw::math::vpu::Vector3 &groundNormal);                            // H23
rw::math::vpu::Vector3 SkelCollisionPartVelocity();                                                // H24

// ---- access to Skate 1 internals ----------------------------------------------------------------------------------
/// The one friend of the Skate 1 classes whose private members the ported sk83 code reads or drives
/// (F01..F09: `SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)`). It adds no member and changes no
/// layout; it is defined in the mod (src/access.h) as static accessors, one per member the mod uses.
struct Access;

} // namespace OffBoard
} // namespace Mods
