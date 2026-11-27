// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 streams: SNDSTRM_setvol, the volume of a stream or of one of its source channels.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstvol.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Sets a stream source channel's volume and stops its fade.
  \param pState  The source channel.
  \param volume  The volume (0 to 1).
*/
// 0x8312DF88
static void StreamSetSourceChannelVol(Snd9::StreamSourceChannelState *pState, float volume)
{
    pState->vol = volume;
    if (pState->fader.incrementPerUpdate != 0.0f)
    {
        Snd9::Util::RemoveVariableTimerClient(&pState->fader.variableTimerClient);
        pState->fader.incrementPerUpdate = 0.0f;
    }
}

/**
  \brief Sets the volume of a stream, or of one of its source channels, and stops their fades; a playing stream's
         voices take the volume at once.
  \param strmHandle  The stream (index into sndss).
  \param channel     The source channel, CHANNEL_ALL for all of them.
  \param volume      The volume (0 to 1).
  \return            0, kSndErrorParam for a stream that does not exist.
*/
// 0x8317B448
int SNDSTRM_setvol(int strmHandle, Snd9::Channel channel, float volume)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
    {
        return kSndErrorParam;
    }

    if (channel == Snd9::CHANNEL_ALL)
    {
        for (int sourceChannel = 0; sourceChannel < Snd9::CHANNEL_MAX; ++sourceChannel)
        {
            StreamSetSourceChannelVol(&pStream->sourceChannelState[sourceChannel], volume);
        }
    }
    else
    {
        StreamSetSourceChannelVol(&pStream->sourceChannelState[channel], volume);
    }

    int chan = SNDVOICEI_get(pStream->shandle);
    if (chan >= 0)
    {
        CHANPUB *pChan = &sndgs.chan[chan];
        if (channel == Snd9::CHANNEL_ALL)
        {
            for (int voiceIndex = 0; voiceIndex < pChan->numchan; ++voiceIndex)
            {
                int voice = pChan->voices[voiceIndex];
                CHANPUB *pVoice = &sndgs.chan[voice];
                if (pVoice->programmedVol != volume)
                {
                    pVoice->programmedVol = volume;
                    Snd9::Util::FastVol(pVoice);
                    Snd9::Hal::SetVol(voice);
                }
            }
        }
        else
        {
            int voiceIndex = Snd9::gChannelToVoiceIndexLut[pChan->numchan - 1][channel];
            if (voiceIndex != kSndNoVoiceIndex)
            {
                int voice = pChan->voices[voiceIndex];
                CHANPUB *pVoice = &sndgs.chan[voice];
                pVoice->fadePer100Hz = 0.0f;
                if (pVoice->programmedVol != volume)
                {
                    pVoice->programmedVol = volume;
                    Snd9::Util::FastVol(pVoice);
                    Snd9::Hal::SetVol(voice);
                }
            }
        }
    }
    return 0;
}
