// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sound control: the programmed pitch of a playing sound.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// SNDpitchmult is in the Skate 2 spitch.cpp (line 41), parameter and local names from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Sets the programmed pitch of a sound: on every sound sharing its patch key, recomputing the final pitch
         and pushing it to the voices.
  \param shandle    The sound handle.
  \param pitchmult  The pitch multiplier (4096 = unity).
  \return           The sound's master voice, kSndErrorParam when the handle is not valid, 0 as soon as a sound of
                    the patch key already has this pitch (the rest are left as they are).
*/
// 0x8317A7F0
int SNDpitchmult(int shandle, int pitchmult)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        int setvoice = -1;
        while (iSNDpatchkey(chan, &setvoice))
        {
            CHANPUB *pSet = &sndgs.chan[setvoice];
            if (pSet->progpitch == pitchmult)
            {
                return 0;
            }
            pSet->progpitch = static_cast<unsigned short>(pitchmult);
            iSNDcalcpitch(setvoice);
            SNDPLATFORM_setpitch(setvoice);
        }
    }
    return chan;
}
