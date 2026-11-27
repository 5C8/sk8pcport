// highcam_hooks.h -- the High Cam mod's interface to Skate 1: every function a marked hook point
// (// MOD(highcam)) in Skate 1's code calls, and nothing else. Force-included into every game TU only when the
// mod is built (SK8_MOD_HIGHCAM=ON, through the generated sk8mods_config.h); forward declarations only.
//
// Skate 3's "High Cam" option (profile setting, festate_options.cpp) switches its camera graph from
// cameragraph_low.xml to cameragraph_high.xml (stategraph condition IsCameraTypeActive): the same states with higher
// shots. The mod loads those shots (data\mods\highcam\, highcam_definitions.lua) and, while switched on, offers the
// high shot wherever Skate 1's camera graph offers the low one it replaces. Off: Skate 1's shots, unchanged.
#pragma once

namespace Sk8 { namespace Camera { class ShotManager; class ShotDatabase; class ShotDefinition; class GameCameraController; class FrameComposer; class Rig; class LogicalCameraPositioner; } }
namespace Sk8 { namespace Physics { class OctreeLineQueryBuffer; struct PhysOut; } }
namespace rw { namespace collision { class VolumeLineQuery; } }
namespace rw { namespace math { namespace vpu { class Vector3; class Matrix44Affine; } } }

namespace Mods {
namespace HighCam {

/// sk8appman.cpp (HC1): registers the mod (mods.ini / --mod highcam=on|off / MODS row) and its data overlay.
void OnBoot();
/// ShotDatabase::Load (HC2), after Skate 1's shot file ran: runs the High Cam shot file into the same database.
void LoadShots();
/// ShotManager::AddShotChoice (HC3): the shot to offer instead of `name` (its high variant while the mod is on and the
/// database has it), else `name`.
const char *ShotName(const char *name, const Sk8::Camera::ShotDatabase *database);
/// ShotManager::SetShot (HC5), when no transitionOut was given: the transition time Skate 3's high graph uses
/// leaving the previous shot's state (air 1.0 s, grinds 0.3 s; into grinds 1.0 / 0.5 s), else `duration` (the new shot's own).
float TransitionTime(Sk8::Camera::ShotManager *manager, const Sk8::Camera::ShotDefinition *previous, const Sk8::Camera::ShotDefinition *next, float duration);

/// GameCameraController anchor update (HC6): adjusts the camera anchor `anchorPos` (anchor `anchorId`, Skate 1's blend of the
/// anchor points) while a converted high shot plays: (a) Skate 3's arm pivot: Skate 3 hangs its arm 0.3 m along the up
/// axis, Skate 1 1.0 m (anchor 0.5 + rig YOffset 0.5): -0.7 m x the high-shot weight along the skeleton root's up axis
/// `up` on the board anchors; (b) Skate 3's anchor change: Skate 3 takes the new anchor at once, without a velocity, and
/// its rig re-derives the arm from the camera (Iris::Rig::UpdateAnchorChange, HC14); Skate 1 blends the anchor points over
/// up to 0.5 s from an anchor that already holds (a). A change to the grind anchor while a high shot plays takes the current
/// anchor point `anchorPointPos` and sets `teleported` (the anchor velocity keeps its last value); other changes carry the gap.
void AdjustAnchor(Sk8::Camera::GameCameraController *controller, int anchorId, const rw::math::vpu::Vector3 &up,
                  const rw::math::vpu::Vector3 &anchorPointPos, float dT, bool &teleported,
                  rw::math::vpu::Vector3 &anchorPos);
/// GameCameraController::UpdateRig (HC8): runs Skate 3's drop predictor (Sk8::Camera::DropPredictor, src/droppredictor.cpp)
/// for this camera: an elevation offset for the converted chase shots, else moving back to 0.
void UpdateDropPredictor(Sk8::Camera::GameCameraController *controller, float dT);
/// Rig::UpdateCameraPositioner (HC9): radians added to the tracked arm elevation (Skate 3 adds the drop predictor's
/// offset after its elevation tracker: CameraMan::UpdateRig sets the rig's elevation offset +320), 0 when none.
float RigElevationOffset(const Sk8::Camera::Rig *rig);
/// Rig::UpdateReferenceHeight (HC16), after Skate 1's step: retail Skate 3 (Rig::UpdateReferenceHeight 0x82E03F20) moves the
/// reference height to its target at once on the ground, in the air and in grinds (sk83 and Skate 1: 0.3 / 0.05 of the
/// way per update): `referenceHeight` (in / out) goes the rest of the way to `targetHeight` x the high-shot weight.
void ReferenceHeight(const Sk8::Camera::Rig *rig, float targetHeight, bool blending, float &referenceHeight);
/// FrameComposer::CalculateReferencePoint (HC7): x the high-shot weight of this composer's camera, the board point becomes
/// the deck position (Skate 1 keeps it from rising above the last ground position on the ground; retail Skate 3 frames
/// the deck itself) and both the board and the grind point move ReferenceBoardOffset (1.0 m on every high shot) along
/// the system up vector.
void AdjustReferencePoints(const Sk8::Camera::FrameComposer *composer, const Sk8::Physics::PhysOut *physOut,
                           rw::math::vpu::Vector3 &boardPos, rw::math::vpu::Vector3 &grindPos);
/// ShotInstance::GetBlendRawValue, BT_SPEED (HC17): for a converted high shot, retail's speed blend value
/// |subject velocity . subject forward| (Skate 1: the subject speed), else `speed`.
float BlendSpeed(const char *shotName, Sk8::Camera::Rig *rig, float speed);

/// Rig::UpdateCameraPositioner (HC10), before the positioner update: binds `positioner` to `rig`'s camera for this update
/// (whether a converted high shot plays, Skate 3's collision start positions from the rig's physics output).
void BindPositioner(const Sk8::Camera::Rig *rig, const Sk8::Camera::LogicalCameraPositioner *positioner, const rw::math::vpu::Matrix44Affine &anchor);
/// LogicalCameraPositioner::AttemptPositionCamera (HC11), with collision checks on: while a converted high shot plays,
/// Skate 3's arm test (src/armcollision.cpp: lines from its collision starts, the centre of mass, the head and the root
/// + 0.15 m, any clear line keeps the camera) on `cameraPos` (in / out); true with the ePositionResult in `result`, false
/// for Skate 1's own test.
bool ArmCollision(const Sk8::Camera::LogicalCameraPositioner *positioner, float radius, float minDistance, bool retrying,
                  Sk8::Physics::OctreeLineQueryBuffer &buffer, rw::collision::VolumeLineQuery *lineQuery,
                  rw::math::vpu::Vector3 &cameraPos, int &result);
/// LogicalCameraPositioner::PositionCamera (HC12): the positioner is running Skate 3's test this update (Skate 3 has no
/// move to the avoidance heading / elevation for a too-close camera).
bool OwnsPositioner(const Sk8::Camera::LogicalCameraPositioner *positioner);
/// LogicalCameraPositioner::UpdateDistanceTracker (HC13): while the positioner runs Skate 3's test, Skate 3's arm length
/// tracker (both ways, clamped and smoothed; Skate 1 pulls the arm in at once): true with the new length in `out`.
bool DistanceTracker(const Sk8::Camera::LogicalCameraPositioner *positioner, float dT, float value, float requested, float &out);

} // namespace HighCam
} // namespace Mods
