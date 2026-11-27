// highcam_internal.h - shared between the High Cam mod's own files (not a hook interface).
#pragma once

namespace Sk8 { namespace Camera { class Rig; } namespace Physics { struct PhysOut; } }

namespace Mods {
namespace HighCam {

/// The mod's data is loaded and the setting is on (highcam.cpp).
bool Active();

/// The high-shot weight (0..1, HC6 / HC7) of the camera whose rig is `rig`, 0 when none (highcam.cpp).
float HighShotWeightOfRig(const Sk8::Camera::Rig *rig);

/// Whether the skater is off the board (an OffBoard mod physics state, 800..; false without that mod): the off-board
/// camera is the OffBoard mod's, and no High Cam hook acts on it.
bool SkaterOffBoard(const Sk8::Physics::PhysOut *physOut);

/// Reads Skate 3's drop predictor parameters from the overlay (data/script/camera/highcam_droppredictor.txt, made by
/// sk8convert --skate3) at boot (droppredictor.cpp). False when the file is missing or malformed: the predictor is
/// then off and the mod's data does not count as loaded.
bool LoadDropData();

/// HC4 / HC14, High Cam switched on live: whether the anchor change of this update is the live switch's (its bias not set
/// yet); SetLiveSwitchBias records the rig elevation bias of the low shot's side (radians); LiveSwitchBias is it x (1 -
/// the transition amount), 0 when no live switch is running (highcam.cpp).
bool LiveSwitchAnchorChange(const Sk8::Camera::Rig *rig);
void SetLiveSwitchBias(const Sk8::Camera::Rig *rig, float bias);
float LiveSwitchBias(const Sk8::Camera::Rig *rig);
/// The right stick's up / down value of the rig's skater (Skate 3's Subject::GetLookStickPosition .y), 0 without input.
float LookStickUpDown(const Sk8::Camera::Rig *rig);

/// HC14: whether the anchor of the camera whose rig is `rig` changed since the last call (cleared by the call).
bool TakeAnchorChange(const Sk8::Camera::Rig *rig);

} // namespace HighCam
} // namespace Mods
