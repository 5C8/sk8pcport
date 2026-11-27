// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sound control: the programmed volume of a playing sound, and the HAL function that pushes a voice's volume
/// to the mixer.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// both functions are in the Skate 2 svol.cpp (SNDvol line 7, Snd9::Hal::SetVol line 77, so defined in that
/// order; the bulk unit emitted SetVol in an earlier run), parameter and local names from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Sets the programmed volume of a sound: on every voice of the sound and of the other sounds sharing its
         patch key, stopping any fade; voices whose volume changes get their final volume recomputed and pushed
         to the mixer.
  \param shandle  The sound handle.
  \param vol      The volume (0 to 127).
  \return         The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x8317BC08
int SNDvol(int shandle, int vol)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        float programmedVol = vol * (1.0f / 127.0f);
        int setvoice = -1;
        while (iSNDpatchkey(chan, &setvoice))
        {
            CHANPUB *pSet = &sndgs.chan[setvoice];
            for (int channel = 0; channel < pSet->numchan; ++channel)
            {
                int voice = pSet->voices[channel];
                CHANPUB *pChan = &sndgs.chan[voice];
                pChan->fadePer100Hz = 0.0f;
                if (pChan->programmedVol != programmedVol)
                {
                    pChan->programmedVol = programmedVol;
                    iSNDcalcvol(voice);
                    Snd9::Hal::SetVol(voice);
                }
            }
        }
    }
    return chan;
}

namespace Snd9 {

/**
  \brief Pushes a voice's volume to the mixer: its dry gains, then its wet gain on every effect bus.
  \param voice  The voice.
*/
// 0x83167E58
void Hal::SetVol(int voice)
{
    SetVolInternal(voice);
    for (int bus = 0; bus < gMaxFxBuses; ++bus)
    {
        SNDPLATFORM_setfxlevel(voice, bus);
    }
}

} // namespace Snd9
