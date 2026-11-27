// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sound control: stopping a playing sound.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// SNDstop is in the Skate 2 sstop.cpp (line 25), parameter and local names from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Stops a sound: every voice of the sound and of the other sounds sharing its patch key.
  \param shandle  The sound handle.
  \return         The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x8317B2F0
int SNDstop(int shandle)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        int setvoice = -1;
        while (iSNDpatchkey(chan, &setvoice))
        {
            SNDPLATFORM_stop(setvoice);
        }
    }
    return chan;
}
