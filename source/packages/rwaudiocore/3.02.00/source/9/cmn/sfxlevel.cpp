// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sound control: the effect (wet) level of a playing sound on an effect bus.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// SNDfxlevel is in the Skate 2 sfxlevel.cpp (line 30), parameter and local names from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Sets the effect level of a sound on one effect bus: on every voice of the sound and of the other sounds
         sharing its patch key, then pushes their wet gains to the mixer.
  \param shandle  The sound handle.
  \param bus      The effect bus.
  \param level    The effect level (0 to 127).
  \return         The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x83166288
int SNDfxlevel(int shandle, int bus, int level)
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
                sndgs.chan[pSet->voices[channel]].pFxVolume[bus].fxLevel = level * (1.0f / 127.0f);
                SNDPLATFORM_setfxlevel(pSet->voices[channel], bus);
            }
        }
    }
    return chan;
}
