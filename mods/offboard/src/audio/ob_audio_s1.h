// audio/ob_audio_s1.h - the Skate 1 side of the OffBoard audio glue (ob_audio_s1.cpp): everything that needs Skate 1's
// audio system headers, kept out of the translation unit that sees the sk83 attribute views (ob_audio.cpp; Skate 1's
// generated aud_clothing and the sk83 view of it share a name).
#pragma once

namespace rw {
namespace audio {
namespace core {
class PlugIn;
}
}
}
class Splice;

namespace Mods {
namespace OffBoard {
namespace Audio {

/// Mounts data\audio\offboard.big and loads its three members once (SK83_AEMS_OffBoard.csi subscribed to Csis,
/// fstep_skateshoe1_sm.abk added to AEMS, sk83_offboard.bnk parsed into the mod's splice table). Logs the sizes.
/// Returns whether the bank is in (false for good after a failure).
bool LoadBankFiles();

/// Skate 1's AudioCore master submix (what Skate 1's own splices play into).
rw::audio::core::PlugIn *MasterSubMix();

/// A Skate 1 splice of the mod's bank for the sk83 splice (bank type 0 / 1 / 7, index): a random variant of
/// kSk83SpliceRemap, playing into subMix. NULL when the bank is not loaded, the splice is not in it, or its samples
/// cannot be hosted. *variant gets the mod bank index (-1 for none).
::Splice *CreateSplice(int sk83Type, int sk83Index, rw::audio::core::PlugIn *subMix, int *variant);

/// Skate 1's audio material of a collision surface ID (AudioSystem::GetAudioMaterial of its audio surface type);
/// eAudioMaterialType_Max (83) for none.
int AudioMaterialOfSurface(unsigned int surfaceID);

/// What Skate 1's AudioPresentation has of skater skaterID (the audio state's SkaterAudioStateData::skaterID).
struct PresSkater
{
    float pos[3];      // SkaterData::skaterPos (skeleton hips)
    float vel[3];      // SkaterData::skaterVel (centre of mass velocity)
    float speed;       // SkaterData::playerSpeed
    bool local;
};
bool GetPresentationSkater(int skaterID, PresSkater &out);

} // namespace Audio
} // namespace OffBoard
} // namespace Mods
