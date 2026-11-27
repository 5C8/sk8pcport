// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 patch keys: stepping through the sounds that share a patch key.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// iSNDpatchkey is in the Skate 2 spatkey.cpp (line 7), parameter names from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Steps through the master voices of the sounds sharing chan's patch key (playing, with a valid handle).
  \param chan      The master voice of a sound.
  \param psetchan  The previous voice found (start with -1); receives the next one.
  \return          1 when *psetchan is a voice, 0 when there are no more. A sound without a patch key yields only
                   itself.
*/
// 0x8312CAA8
int iSNDpatchkey(int chan, int *psetchan)
{
    int patchkey = sndgs.chan[chan].patchkey;
    if (patchkey != 0)
    {
        while (++*psetchan < sndgs.voicestotal)
        {
            CHANPUB *pSet = &sndgs.chan[*psetchan];
            if (pSet->patchkey == patchkey && pSet->status == kChanStatusPlaying && pSet->handle >= 0)
            {
                return 1;
            }
        }
        return 0;
    }
    if (*psetchan < 0)
    {
        *psetchan = chan;
        return 1;
    }
    return 0;
}
