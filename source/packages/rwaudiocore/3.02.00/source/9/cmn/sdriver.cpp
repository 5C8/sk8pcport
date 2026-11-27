// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 platform driver: plays, stops, pitches, filters and pans a channel's voices on the SND9 software mixer
/// (Snd9::Hal and the SNDPLATFORM_ / SNDDRV_ functions).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Snd9::Hal::SetVolInternal, SetPan, SNDPLATFORM_restore, _packetplay, _setpitch, _timemult, _lowpass, _highpass,
/// _stop and SNDDRV_getsamplechan are in the Skate 2 sdriver.cpp; the other functions and snddrv were placed here
/// by their names and the bulk unit's emission order (UNPROVEN). Parameter names of the Skate 2 PDB where it has
/// the function; other names are reconstructions.

#include <string.h>
#include "snd/sndo.h"
#include "rw/audio/core/system.h"
#include "sndcmn.h"
#include "../mix/smixer.h"

/// How MIX_playinit plays a voice's data (names are reconstructions).
enum
{
    kMixPlayPacket = 0, ///< Packets a packet player feeds (SNDPLATFORM_packetplay).
    kMixPlaySample = 1  ///< A sample in memory, with its loop start (SNDPLATFORM_playtimbre).
};

/// Voices a sound can have (CHANPUB::voices): one per sample channel.
enum
{
    kDrvMaxSampleChannels = 6
};

SNDDRV snddrv;

namespace Snd9 {

/**
  \brief Sets the output level of a global effect processor's bus on the mixer's reverb instance.
  \param pFxProcessorData  The GlobalFxProcessorData of the processor.
  \param channel           The speaker channel whose level changed, CHANNEL_ALL for all of them.
  \return                  0.
*/
// 0x83166010
int Hal::SetFxOutputLevel(void *pFxProcessorData, Channel channel)
{
    GlobalFxProcessorData *pData = static_cast<GlobalFxProcessorData *>(pFxProcessorData);
    if (channel != CHANNEL_ALL)
    {
        MIX_setFxOutputLevel(mapChannelToOutput(channel), pData->fxBusOutputLevel[channel], pData->instanceHandle);
    }
    else
    {
        for (int output = 0; output < CHANNEL_MAX; ++output)
        {
            MIX_setFxOutputLevel(output, pData->fxBusOutputLevel[output], pData->instanceHandle);
        }
    }
    return 0;
}

/**
  \brief Creates the mixer's reverb instance of a global effect processor's bus.
  \param pFxProcessorData  The GlobalFxProcessorData of the processor.
  \param pCustom           The custom reverb parameters.
  \return                  The reverb instance.
*/
// 0x83179610
void *Hal::SetCustomFx(void *pFxProcessorData, void *pCustom)
{
    GlobalFxProcessorData *pData = static_cast<GlobalFxProcessorData *>(pFxProcessorData);
    SNDSYS_entercritical();
    void *pInstance = MIX_initreverb(RoundToInt(rw::audio::core::System::GetInstance()->GetSampleRate()),
                                     pData->busId, pCustom);
    SNDSYS_leavecritical();
    return pInstance;
}

/**
  \brief Releases the mixer's reverb instance of a global effect processor's bus.
  \param pFxProcessorData  The GlobalFxProcessorData of the processor.
*/
// 0x831796D8
void Hal::Reset(void *pFxProcessorData)
{
    GlobalFxProcessorData *pData = static_cast<GlobalFxProcessorData *>(pFxProcessorData);
    SNDSYS_entercritical();
    MIX_restorereverb(pData->busId, pData->instanceHandle);
    SNDSYS_leavecritical();
}

/**
  \brief Applies a voice's dry level: it is part of the voice's volume.
  \param voice  The voice.
*/
// 0x83179768
void Hal::SetDry(int voice)
{
    SetVol(voice);
}

/**
  \brief Sets the mixer's dry gains of a voice: its channel's final volume scaled by the dry level (127 = full),
         times the voice's gain on each output channel.
  \param voice  The voice.
*/
// 0x831660E0
void Hal::SetVolInternal(int voice)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    float vol = pChan->drylevel * pChan->finalvol * (1.0f / 127.0f);
    SNDDRVVOICE *pDrvVoice = &snddrv.voice[voice];
    for (int output = 0; output < gTotalOutputChannels; ++output)
    {
        SNDMIX_setdrygain(voice, output, pDrvVoice->balances[output] * vol);
    }
}

/**
  \brief Recomputes a voice's gain on each output channel from its azimuth (an LFE voice feeds only the LFE),
         then applies the volume.
  \param voice  The voice.
*/
// 0x83179770
void Hal::SetPan(int voice)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    float *pBalances = snddrv.voice[voice].balances;
    if (pChan->isLfe)
    {
        for (int output = 0; output < gTotalOutputChannels; ++output)
        {
            pBalances[output] = 0.0f;
        }
        pBalances[kOutputLfe] = 1.0f;
    }
    else
    {
        SNDI_aztospkrvol(pChan->azimuth, pBalances);
    }
    SetVol(voice);
}

} // namespace Snd9

/**
  \brief Allocates the platform state of every voice ("Platform voices", cleared).
  \return  0.
*/
// 0x83179820
int SNDPLATFORM_init()
{
    SNDSYS_entercritical();
    snddrv.voice =
        static_cast<SNDDRVVOICE *>(SNDMEMI_alloc("Platform voices", sizeof(SNDDRVVOICE) * sndgs.voicestotal));
    memset(snddrv.voice, 0, sizeof(SNDDRVVOICE) * sndgs.voicestotal);
    SNDSYS_leavecritical();
    return 0;
}

/**
  \brief Frees the platform state of the voices.
  \return  0.
*/
// 0x83179900
int SNDPLATFORM_restore()
{
    SNDSYS_entercritical();
    SNDMEMI_free(snddrv.voice);
    SNDSYS_leavecritical();
    return 0;
}

/**
  \brief Starts a bank patch on a channel's voices: each voice plays its sample channel from the bank's sample
         data, with the patch's sustain loop and time-stretch data; pitch, time multiplier and filters are set
         before the voices start.
  \param pPatch          The patch.
  \param pSampleData     The sample data the patch's offsets are relative to.
  \param voice           The channel's master voice.
  \param lowpasscutoff   Low-pass cutoff frequency in Hz.
  \param highpasscutoff  High-pass cutoff frequency in Hz.
  \return                0.
*/
// 0x831863A0
int SNDPLATFORM_playtimbre(SNDIPATCHHEADER *pPatch, void *pSampleData, int voice, int lowpasscutoff,
                           int highpasscutoff)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    char *pSamples = static_cast<char *>(pSampleData);
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        // The loop offsets count from the first channel's sample.
        MIX_playinit(pChan->voices[channel], pPatch->samplerep, kMixPlaySample,
                     pSamples + pPatch->sampleoffset[channel],
                     pSamples + pPatch->loopoffset[channel] + pPatch->sampleoffset[0],
                     pPatch->ptimestretchdata[channel], pChan->numchan, pChan->frames, pPatch->sustainstart,
                     pPatch->sustainend, pPatch->platformver, channel);
        Snd9::Hal::SetPan(pChan->voices[channel]);
    }
    SNDPLATFORM_setpitch(voice);
    SNDPLATFORM_timemult(voice, pChan->timemult);
    SNDPLATFORM_lowpass(voice, lowpasscutoff);
    SNDPLATFORM_highpass(voice, highpasscutoff);
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_play(pChan->voices[channel]);
    }
    return 0;
}

/**
  \brief Starts a packet-fed sound on a channel's voices (no sustain loop), then sets pitch, time multiplier and
         filters before the voices start.
  \param voice           The channel's master voice.
  \param timemult        Time multiplier (4096 = unity).
  \param lowpasscutoff   Low-pass cutoff frequency in Hz.
  \param highpasscutoff  High-pass cutoff frequency in Hz.
  \param pssa            The sample attributes (time-stretch data per channel, platform version).
  \return                0.
*/
// 0x831864D0
int SNDPLATFORM_packetplay(int voice, int timemult, int lowpasscutoff, int highpasscutoff, SNDSAMPLEATTR *pssa)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_playinit(pChan->voices[channel], pChan->samplerep, kMixPlayPacket, NULL, NULL, pssa->ptsdata[channel],
                     pChan->numchan, pChan->frames, -1, -1, pssa->platformver, channel);
        Snd9::Hal::SetPan(pChan->voices[channel]);
    }
    SNDPLATFORM_setpitch(voice);
    SNDPLATFORM_timemult(voice, timemult);
    SNDPLATFORM_lowpass(voice, lowpasscutoff);
    SNDPLATFORM_highpass(voice, highpasscutoff);
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_play(pChan->voices[channel]);
    }
    return 0;
}

/**
  \brief Applies a channel's final pitch to its voices: the mixer's pitch multiplier is the ratio of the sample
         rate to the output rate (16.16 fixed point) scaled by the final pitch (4096 = unity).
  \param voice  The channel's master voice.
  \return       0.
*/
// 0x831799A0
int SNDPLATFORM_setpitch(int voice)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    int outputRate = static_cast<int>(rw::audio::core::System::GetInstance()->GetSampleRate());
    unsigned int pitchmult =
        (static_cast<unsigned int>(pChan->samplerate) << 16) / outputRate * pChan->finalpitch >> 12;
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_setpitch(pChan->voices[channel], pitchmult);
    }
    return 0;
}

/**
  \brief Sets the time multiplier (4096 = unity) of a channel's voices.
  \param voice     The channel's master voice.
  \param timemult  The time multiplier.
  \return          0.
*/
// 0x83179A40
int SNDPLATFORM_timemult(int voice, int timemult)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_settimemult(pChan->voices[channel], timemult);
    }
    return 0;
}

/**
  \brief Sets the low-pass filter of a channel's voices: the cutoff as a fraction of the output's Nyquist frequency.
  \param voice          The channel's master voice.
  \param lowpasscutoff  The cutoff frequency in Hz.
*/
// 0x83179AD0
void SNDPLATFORM_lowpass(int voice, int lowpasscutoff)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    float nyquistRecip = 1.0f / (rw::audio::core::System::GetInstance()->GetSampleRate() * 0.5f);
    float leakage = nyquistRecip * lowpasscutoff;
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_setlowpass(pChan->voices[channel], leakage);
    }
}

/**
  \brief Sets the high-pass filter cutoff of a channel's voices.
  \param voice           The channel's master voice.
  \param highpasscutoff  The cutoff frequency in Hz.
*/
// 0x83179B78
void SNDPLATFORM_highpass(int voice, int highpasscutoff)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_sethighpass(pChan->voices[channel], highpasscutoff);
    }
}

/**
  \brief Frees a voice (the mixer holds no extra state for it).
  \param voice  The voice.
*/
// 0x8312ABF8
void SNDDRV_mixvoicefree(int voice)
{
    SNDVOICEI_free(voice);
}

/**
  \brief The platform's output capabilities: none beyond the defaults.
  \return  0.
*/
// 0x8312AC00
int SNDPLATFORM_outputcaps()
{
    return 0;
}

/**
  \brief The master voice of the sound a voice belongs to.
  \param voice  The voice.
  \return       Its master voice (the voice itself when it is a master).
*/
// 0x8312AC08
int SNDDRV_getmastervoice(int voice)
{
    int master = sndgs.chan[voice].masterchan;
    if (master == -1)
    {
        return voice;
    }
    return master;
}

/**
  \brief Which sample channel of its sound a voice plays.
  \param voice  The voice.
  \return       The index of the voice in its master's voices, 0 for a master voice.
*/
// 0x8312AC38
int SNDDRV_getsamplechan(int voice)
{
    int master = sndgs.chan[voice].masterchan;
    if (master != -1)
    {
        CHANPUB *pMaster = &sndgs.chan[master];
        for (int channel = 1; channel < kDrvMaxSampleChannels; ++channel)
        {
            if (pMaster->voices[channel] == voice)
            {
                return channel;
            }
        }
    }
    return 0;
}

/**
  \brief Stops a channel's voices on the mixer, then frees them.
  \param voice  The channel's master voice.
  \return       0.
*/
// 0x83179BE0
int SNDPLATFORM_stop(int voice)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_stop(pChan->voices[channel]);
    }
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        SNDVOICEI_free(pChan->voices[channel]);
    }
    return 0;
}

/**
  \brief Adds a filter to every voice of a channel (the sample channel index identifies each voice's instance).
  \param voice       The channel's master voice.
  \param pFilterDef  The filter.
  \return            0.
*/
// 0x83179C78
int SNDPLATFORM_filteradd(int voice, SNDFILTERDEF *pFilterDef)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_filteradd(pChan->voices[channel], channel, pFilterDef);
    }
    return 0;
}

/**
  \brief Removes a filter from every voice of a channel.
  \param voice     The channel's master voice.
  \param filterId  The filter's id.
  \return          0.
*/
// 0x83179CE8
int SNDPLATFORM_filterremove(int voice, int filterId)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    for (int channel = 0; channel < pChan->numchan; ++channel)
    {
        MIX_filterremove(pChan->voices[channel], filterId);
    }
    return 0;
}

/**
  \brief Applies the output settings: the mixer takes the resample quality; once the sound system is installed,
         the other settings cannot change and go back to their previous values.
  \return  0.
*/
// 0x83166198
int SNDPLATFORM_outputset()
{
    int resamplequality = sndgs.sso.set.resamplequality;
    MIX_setresamplequality(resamplequality);
    if (sndgs.installed)
    {
        sndgs.sso.set = sndgs.prevset;
        sndgs.sso.set.resamplequality = static_cast<unsigned char>(resamplequality);
    }
    return 0;
}

/**
  \brief Sets the mixer's wet gain of a voice on an effect bus: the voice's effect level times its final volume.
  \param voice  The voice.
  \param bus    The effect bus.
  \return       0.
*/
// 0x831661F0
int SNDPLATFORM_setfxlevel(int voice, int bus)
{
    CHANPUB *pChan = &sndgs.chan[voice];
    SNDMIX_setwetgain(voice, bus, pChan->pFxVolume[bus].fxLevel * pChan->finalvol);
    return 0;
}

/**
  \brief The frame a voice is playing.
  \param voice  The voice.
  \return       The frame, -1 when the voice has no data.
*/
// 0x83166250
int SNDPLATFORM_getcurframe(int voice)
{
    return MIX_getframe(voice);
}

namespace Snd9 {

// Output channels of the SND9 mixer: the 5.1 mix of the console's (and the PC's) Dac. Storage not placed by the
// reconstruction, nothing in the library assigns it (an initialised .data value; UNPROVEN: 6, the mixer's
// CHANNEL_MAX).
unsigned char gTotalOutputChannels = 6;

} // namespace Snd9
