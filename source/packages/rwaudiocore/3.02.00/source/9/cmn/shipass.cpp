// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sound control: the high-pass filter cutoff of a playing sound.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// SNDCTRL_highpass is in the Skate 2 shipass.cpp (line 43), parameter and local names from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Sets the high-pass filter cutoff of a sound: on every voice of the sound and of the other sounds sharing its
         patch key.
  \param shandle         The sound handle.
  \param highPassCutOff  The cutoff frequency in Hz.
  \return                The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x8317A4E0
int SNDCTRL_highpass(int shandle, int highPassCutOff)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        int setvoice = -1;
        while (iSNDpatchkey(chan, &setvoice))
        {
            SNDPLATFORM_highpass(setvoice, highPassCutOff);
        }
    }
    return chan;
}
