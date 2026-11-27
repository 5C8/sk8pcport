// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sound control: SNDrelease, which starts the release envelopes of a sound.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists srelease.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Releases a sound: every voice of the sound and of the other sounds sharing its patch key moves on to its
         release envelope segment (unless it is already there or past it); a sound whose voice has no release
         envelope is stopped.
  \param handle  The sound handle.
  \return        The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x8317AB10
int SNDrelease(int handle)
{
    int chan = SNDVOICEI_get(handle);
    if (chan >= 0)
    {
        int setchan = -1;
        while (iSNDpatchkey(chan, &setchan))
        {
            CHANPUB *pSet = &sndgs.chan[setchan];
            for (int channel = 0; channel < pSet->numchan; ++channel)
            {
                CHANPUB *pVoice = &sndgs.chan[pSet->voices[channel]];
                if (pVoice->releaseenvelope < 0)
                {
                    // No release envelope: stop the sound.
                    if (pVoice->handle >= 0)
                    {
                        SNDPLATFORM_stop(setchan);
                        break;
                    }
                }
                else if (pVoice->curenvelope < pVoice->releaseenvelope)
                {
                    pVoice->curenvelope = pVoice->releaseenvelope;
                    ENVELOPE *pEnvelope = &pVoice->paenvelope[pVoice->releaseenvelope];
                    pVoice->envduration = pEnvelope->duration;
                    // envvol has 16 fraction bits.
                    pVoice->envpertick = ((pEnvelope->targetvol << 16) - pVoice->envvol) / pVoice->envduration;
                }
            }
        }
    }
    return chan;
}
