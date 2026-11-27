// audio/ob_audio_glue.h - the OffBoard mod's audio glue (MOD_DESIGN 1.8 "Audio", hook H19).
//
// SFXObj_OffBoard (the port of sk83's off-board sound object, src/port/src/game/audio/SFXObj/) runs inside Skate 1's
// audio state machine as player SFX object 9. This glue gives it what sk83's audio framework gave it and Skate 1's
// lacks:
//   * registration with Skate 1's CSTATEMGR_Base (the first time H19 PlayerSFXFlags() is asked);
//   * the mod's audio data, data\audio\offboard.big (fstep_skateshoe1_sm.abk, SK83_AEMS_OffBoard.csi,
//     sk83_offboard.bnk), loaded on the object's first SetupSFX;
//   * sk83 splices (Splicer::Splice(type, index)) played as Skate 1 splices (Splice(SPLICE_Data *, submix)) made from
//     the mod's own splice bank (kSk83SpliceRemap);
//   * the off-board fields of sk83's SFXCTL_PlayerPhysics, from a per-player record the physics side publishes
//     (PublishPhysics, called from the H12 FillPhysOut hook) and Skate 1's AudioPresentation.
// Everything answers "nothing" while the mod's data is not loaded / the mod is switched off / the skater is unknown.
#pragma once

namespace Sk8 {
namespace Physics {
class PhysicalPlayerHiLOD;
}
namespace OB {
namespace Audio {
struct SFXCTL_PlayerPhysics;
}
}
}

namespace Mods {
namespace OffBoard {
namespace Audio {

/// H19 helper: registers SFXObj_OffBoard with Skate 1 when needed; returns the object flag bit (1 << 9) or 0.
int PlayerSFXFlags();

/// SFXObj_OffBoard::SetupSFX side: loads data\audio\offboard.big once (abk + csi + bnk). Returns whether it is in.
bool EnsureBankLoaded();

/// Physics side (call from the H12 FillPhysOut hook, after the mod's FillPhysOut, every frame for every player):
/// runs sk83's PhysOutConditioner_Audio::UpdateFeet on the player's PhysOut view and publishes what the off-board
/// sound object reads (feet, surfaces, terrain, jump / hippy / holding-board flags, foot speeds).
void PublishPhysics(::Sk8::Physics::PhysicalPlayerHiLOD &player);

/// Audio side (SFXObj_OffBoard::UpdateParams): fills the sk83 controller record of the skater with presentation
/// index skaterID. Returns false (and a neutral record) when the mod is off or the skater is not one the mod knows.
bool FillPhysicsView(int skaterID, ::Sk8::OB::Audio::SFXCTL_PlayerPhysics &view);

} // namespace Audio
} // namespace OffBoard
} // namespace Mods
