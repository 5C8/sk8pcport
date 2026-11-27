// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sound control: the dry (unprocessed) level of a playing sound.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// SNDCTRL_drylevel is in the Skate 2 sctrldry.cpp (line 43), parameter and local names from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Sets the dry level of a sound: on every voice of the sound and of the other sounds sharing its patch key,
         then pushes their volumes to the voices.
  \param shandle  The sound handle.
  \param level    The dry level.
  \return         The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x831861C8
int SNDCTRL_drylevel(int shandle, int level)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        int setvoice = -1;
        while (iSNDpatchkey(chan, &setvoice))
        {
            CHANPUB *pSet = &sndgs.chan[setvoice];
            for (int channel = 0; channel < pSet->numchan; ++channel)
            {
                int voice = pSet->voices[channel];
                sndgs.chan[voice].drylevel = static_cast<signed char>(level);
                Snd9::Hal::SetVol(voice);
            }
        }
    }
    return chan;
}
