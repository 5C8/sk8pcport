// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 streams: SNDSTRM_autovol, a volume fade of a stream, and the timer client that runs it.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstautov.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include <stddef.h>
#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

namespace Snd9 {

/**
  \brief One step of a stream source channel's volume fade (a variable timer client): moves the volume by the
         fade's increment, stops at the target, applies the volume to the channel's voice, and removes the client
         once the fade is over.
  \param pClientData  The source channel (StreamSourceChannelState).
*/
// 0x8317B088
void StreamFader(void *pClientData)
{
    StreamSourceChannelState *pState = static_cast<StreamSourceChannelState *>(pClientData);
    pState->vol += pState->fader.incrementPerUpdate;
    if (pState->fader.incrementPerUpdate < 0.0f ? pState->vol <= pState->fader.targetVol
                                                : pState->vol >= pState->fader.targetVol)
    {
        pState->fader.incrementPerUpdate = 0.0f;
        pState->vol = pState->fader.targetVol;
    }

    // The source channel's stream: the state is sourceChannelState[sourceChannel] of it.
    SNDSTREAMCHANNEL *pStream = reinterpret_cast<SNDSTREAMCHANNEL *>(
        reinterpret_cast<char *>(pState - pState->sourceChannel) - offsetof(SNDSTREAMCHANNEL, sourceChannelState));
    int chan = SNDVOICEI_get(pStream->shandle);
    if (chan >= 0)
    {
        CHANPUB *pChan = &sndgs.chan[chan];
        int voiceIndex = gChannelToVoiceIndexLut[pChan->numchan - 1][pState->sourceChannel];
        if (voiceIndex != kSndNoVoiceIndex)
        {
            int voice = pChan->voices[voiceIndex];
            CHANPUB *pVoice = &sndgs.chan[voice];
            pVoice->programmedVol = pState->vol;
            Util::FastVol(pVoice);
            Hal::SetVol(voice);
        }
    }

    if (pState->fader.incrementPerUpdate == 0.0f)
    {
        Util::RemoveVariableTimerClient(&pState->fader.variableTimerClient);
    }
}

} // namespace Snd9

/**
  \brief Fades a stream's volume: every source channel moves from its volume to the target over the given time,
         stepped by the variable timer (Snd9::StreamFader); with no time the volume is set at once.
  \param strmHandle  The stream (index into sndss).
  \param ticks       Length of the fade in variable timer periods; 0 or less sets the volume.
  \param vol         Target volume, 0 to 127.
  \return            0, kSndErrorParam for a stream that does not exist.
*/
// 0x83188788
int SNDSTRM_autovol(int strmHandle, int ticks, int vol)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
    {
        return kSndErrorParam;
    }

    float targetVol = vol * (1.0f / 127.0f);
    if (ticks <= 0)
    {
        return SNDSTRM_setvol(strmHandle, Snd9::CHANNEL_ALL, targetVol);
    }

    for (int sourceChannel = 0; sourceChannel < Snd9::CHANNEL_MAX; ++sourceChannel)
    {
        Snd9::StreamSourceChannelState *pState = &pStream->sourceChannelState[sourceChannel];
        if (pState->fader.incrementPerUpdate != 0.0f)
        {
            Snd9::Util::RemoveVariableTimerClient(&pState->fader.variableTimerClient);
        }

        pState->fader.incrementPerUpdate = targetVol - pState->vol;
        pState->fader.incrementPerUpdate = pState->fader.incrementPerUpdate * (1.0f / ticks) * Snd9::gVariableTimerPeriod;
        pState->fader.targetVol = targetVol;
        if (pState->fader.incrementPerUpdate != 0.0f)
        {
            pState->fader.variableTimerClient.pClientFunc = Snd9::StreamFader;
            pState->fader.variableTimerClient.pClientData = pState;
            Snd9::Util::AddVariableTimerClient(&pState->fader.variableTimerClient);
        }
    }
    return 0;
}
