// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDautovol: fades a sound's volume to a target over a number of 100 Hz ticks.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sautovol.cpp; Skate 2 dropped the
/// code); SNDautovol sits between saemssp.cpp's and sdriver.cpp's code, which fits the ALPHA order (UNPROVEN). Names
/// of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Starts a volume fade on every voice of a sound and of the other sounds sharing its patch key: the 100 Hz
         server (SNDSYSI_100hzserver) moves each voice's volume to the target in equal steps.
  \param shandle  The sound handle.
  \param ticks    Duration of the fade in 100 Hz ticks (at least 1).
  \param vol      Target volume (0 to 127).
  \return         The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x83165B98
int SNDautovol(int shandle, int ticks, int vol)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        float targetVol = vol * (1.0f / 127.0f);
        if (ticks <= 0)
            ticks = 1;

        int setchan = -1;
        while (iSNDpatchkey(chan, &setchan))
        {
            CHANPUB *pSet = &sndgs.chan[setchan];
            for (int channel = 0; channel < pSet->numchan; ++channel)
            {
                CHANPUB *pVoice = &sndgs.chan[pSet->voices[channel]];
                pVoice->fadeTargetVol = targetVol;
                pVoice->fadePer100Hz = (targetVol - pVoice->programmedVol) / (float)ticks;
            }
        }
    }
    return chan;
}
