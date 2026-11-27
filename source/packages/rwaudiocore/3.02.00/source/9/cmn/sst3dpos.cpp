// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 streams: SNDSTRM_setazimuth, the 3D position (azimuth) of a stream or of one of its source channels, and the
/// table of the voice that plays each source channel.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sst3dpos.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Snd9::gChannelToVoiceIndexLut
/// is here because the .rdata order puts it after spat2hdr.cpp's data and before ssysinit.cpp's, and this is the
/// first of its users in that range (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

namespace Snd9 {

/// Voice index of each source channel (CHANNEL_CENTER ... CHANNEL_LFE) per channel count; the values are the
/// binary's.
const signed char gChannelToVoiceIndexLut[6][6] = {
    {0, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex},
    {kSndNoVoiceIndex, 0, 1, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex},
    {kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex},
    {kSndNoVoiceIndex, 0, 1, 2, 3, kSndNoVoiceIndex},
    {kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex, kSndNoVoiceIndex},
    {1, 0, 2, 3, 4, 5}
};

} // namespace Snd9

/**
  \brief Sets the azimuth of a stream, or of one of its source channels. A playing stream's voices are panned at
         once: a single channel to the azimuth itself, all channels to their default spacing turned by the azimuth;
         SND_STREAM_AZIMUTH_UNSET returns them to the default spacing.
  \param strmHandle  The stream (index into sndss).
  \param channel     The source channel, CHANNEL_ALL for all of them.
  \param azimuth     The azimuth in degrees, or SND_STREAM_AZIMUTH_UNSET.
  \return            0, kSndErrorParam for a stream that does not exist.
*/
// 0x8317AD80
int SNDSTRM_setazimuth(int strmHandle, Snd9::Channel channel, float azimuth)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
    {
        return kSndErrorParam;
    }

    // CHANPUB::azimuth units: 65536 = a full circle.
    unsigned short chanAzimuth = static_cast<unsigned short>(RoundToInt(azimuth * (65536.0f / 360.0f)));
    pStream->useOldAzimuthBehaviour = 0;
    if (channel == Snd9::CHANNEL_ALL)
    {
        float stateAzimuth = azimuth == SND_STREAM_AZIMUTH_UNSET ? SND_STREAM_AZIMUTH_UNSET : azimuth;
        for (int sourceChannel = 0; sourceChannel < Snd9::CHANNEL_MAX; ++sourceChannel)
        {
            Snd9::StreamSourceChannelState *pState = &pStream->sourceChannelState[sourceChannel];
            pState->azimuth = stateAzimuth;
            pState->isDirect = 0;
        }
    }
    else
    {
        Snd9::StreamSourceChannelState *pState = &pStream->sourceChannelState[channel];
        if (azimuth == SND_STREAM_AZIMUTH_UNSET)
        {
            pState->azimuth = SND_STREAM_AZIMUTH_UNSET;
            pState->isDirect = 0;
        }
        else
        {
            pState->azimuth = azimuth;
            pState->isDirect = 1;
        }
    }

    int chan = SNDVOICEI_get(pStream->shandle);
    if (chan >= 0)
    {
        CHANPUB *pChan = &sndgs.chan[chan];
        if (channel == Snd9::CHANNEL_ALL)
        {
            if (azimuth == SND_STREAM_AZIMUTH_UNSET)
            {
                const unsigned char *pSpacings = Snd9::gAzimuthSpacingsLut[pChan->numchan - 1];
                for (int voiceIndex = 0; voiceIndex < pChan->numchan; ++voiceIndex)
                {
                    int voice = pChan->voices[voiceIndex];
                    sndgs.chan[voice].azimuth = static_cast<unsigned short>(pSpacings[voiceIndex] << 8);
                    Snd9::Hal::SetPan(voice);
                }
            }
            else
            {
                const unsigned char *pSpacings = Snd9::gAzimuthSpacingsLut[pStream->cursf.channels - 1];
                for (int voiceIndex = 0; voiceIndex < pChan->numchan; ++voiceIndex)
                {
                    int voice = pChan->voices[voiceIndex];
                    sndgs.chan[voice].azimuth = static_cast<unsigned short>((pSpacings[voiceIndex] << 8) + chanAzimuth);
                    Snd9::Hal::SetPan(voice);
                }
            }
        }
        else
        {
            int voiceIndex = Snd9::gChannelToVoiceIndexLut[pChan->numchan - 1][channel];
            int voice = pChan->voices[voiceIndex];
            if (voiceIndex != kSndNoVoiceIndex)
            {
                if (azimuth == SND_STREAM_AZIMUTH_UNSET)
                {
                    sndgs.chan[voice].azimuth =
                        static_cast<unsigned short>(Snd9::gAzimuthSpacingsLut[pChan->numchan - 1][voiceIndex] << 8);
                }
                else
                {
                    sndgs.chan[voice].azimuth = chanAzimuth;
                }
                Snd9::Hal::SetPan(voice);
            }
        }
    }
    return 0;
}
