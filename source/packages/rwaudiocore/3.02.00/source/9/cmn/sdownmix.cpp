// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 downmix: the default azimuths of a multichannel sound's voices.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// Snd9::Util::SetDefaultAzimuths is in the Skate 2 sdownmix.cpp (line 10), parameter name from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

namespace Snd9 {

/// Default azimuth (high byte) of each voice of a sound, per channel count (row = channels - 1): mono centre;
/// stereo left/right; quad front left/right, back left/right; 5.1 front left, centre, front right, back left, back
/// right, LFE. 0x01 fills the slots of unused channels and the unsupported 3- and 5-channel rows. Values dumped from
/// the binary (0x8226F014). Its .rdata sits between satospkr.cpp's and sdriver.cpp's data; this file is the one in
/// that ALPHA range that uses it (UNPROVEN: any file from sattrdef.cpp to sdownmix.cpp fits).
// 0x8226F014
const unsigned char gAzimuthSpacingsLut[6][6] =
{
    { 0x00, 0x01, 0x01, 0x01, 0x01, 0x01 },
    { 0xE0, 0x20, 0x01, 0x01, 0x01, 0x01 },
    { 0x01, 0x01, 0x01, 0x01, 0x01, 0x01 },
    { 0xE0, 0x20, 0xA0, 0x60, 0x01, 0x01 },
    { 0x01, 0x01, 0x01, 0x01, 0x01, 0x01 },
    { 0xE0, 0x00, 0x20, 0xA0, 0x60, 0x00 },
};

/**
  \brief Spreads a sound's voices over the default azimuths of its channel count (gAzimuthSpacingsLut).
  \param pVoice  The sound's master voice.
*/
// 0x8312A9B8
void Util::SetDefaultAzimuths(CHANPUB *pVoice)
{
    const unsigned char *pSpacings = gAzimuthSpacingsLut[pVoice->numchan - 1];
    for (int channel = 0; channel < pVoice->numchan; ++channel)
    {
        // The table holds the high byte of the 16-bit azimuth.
        sndgs.chan[pVoice->voices[channel]].azimuth = static_cast<unsigned short>(pSpacings[channel] << 8);
    }
}

} // namespace Snd9
