// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Snd9Service: the SND9 service plug-in's run-time description, creation and release, and the
/// timer client that runs SND9's servers and mixer once per mixer frame (the copy to the voice's output is in
/// snd9process.cpp, the tool-side description in snd9toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB (snd9.cpp) and the names
/// of the locals are reconstructions. The descriptions are the binary's data (.data 0x8447C17C-0x8447C1B3); the map
/// gives GUID, OUTPUT_CHANNELS and MIXBUFSIZE storage in this obj (.rdata 0x8229FB14-0x8229FB1D, unreferenced), so
/// they have out-of-class definitions.

#include <stddef.h>
#include "rw/audio/core/plugins/snd9.h"
#include "rw/audio/core/system.h"
#include "snd/sndo.h"
#include "../9/cmn/sndcmn.h"
#include "../9/mix/smixer.h"

namespace rw {
namespace audio {
namespace core {

const unsigned int Snd9Service::GUID;
const unsigned char Snd9Service::OUTPUT_CHANNELS;
const unsigned short Snd9Service::MIXBUFSIZE;

/// Channel configuration: no input, the SND9 mixer's six output channels.
ChannelMapPair Snd9Service::sChannelMaps[] =
{
    { 0, OUTPUT_CHANNELS },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Snd9Service::sPlugInDescRunTime =
{
    "Snd9Service",
    Snd9Service::GetSize,
    Snd9Service::CreateInstance,
    NULL,                   // no pre-process
    Snd9Service::Process,
    Snd9Service::sChannelMaps,
    NULL,                   // no attributes
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Snd9Service::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    0,                      // attributes
    0,                      // events
    0,
    0,
    0
};

/// Alignment of the mix buffer (one cache line).
enum { kMixBufAlignment = 128 };

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugInRunTime).
  \return  The description.
*/
// 0x83161E50
PlugInDescRunTime *Snd9Service::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs the service: allocates the SND9 mixer's output blocks, takes the system's sample rate and
  installs the timer client that runs SND9 before each mixer frame.
  \param pPlugIn  The plug-in's memory.
  \return         False when the mix buffer could not be allocated.
*/
// 0x83195C68
bool Snd9Service::CreateInstance(PlugIn *pPlugIn, void *)
{
    Snd9Service *pThis = static_cast<Snd9Service *>(pPlugIn);
    Initialize(pThis, 0);

    pThis->mpMixBufStart = static_cast<float *>(pThis->GetSystem()->Alloc(MIXBUFSIZE,
                                                                          "rw::audio::core::Snd9Service::mpMixBufStart",
                                                                          kMixBufAlignment));
    if (!pThis->mpMixBufStart)
        return false;

    // One mixer frame per SND9 output channel. Process copies block n to the voice's output channel n, so the
    // SND9 mixer outputs are placed in the order that channel layout needs.
    pThis->mpMixBuf[0] = pThis->mpMixBufStart + 1 * MIXER_FRAME_SIZE;
    pThis->mpMixBuf[1] = pThis->mpMixBufStart + 2 * MIXER_FRAME_SIZE;
    pThis->mpMixBuf[2] = pThis->mpMixBufStart + 4 * MIXER_FRAME_SIZE;
    pThis->mpMixBuf[3] = pThis->mpMixBufStart + 3 * MIXER_FRAME_SIZE;
    pThis->mpMixBuf[4] = pThis->mpMixBufStart;
    pThis->mpMixBuf[5] = pThis->mpMixBufStart + 5 * MIXER_FRAME_SIZE;

    pThis->mSampleRate = pThis->GetSystem()->GetSampleRate();
    pThis->mTimerTick = 0;
    pThis->mTimerSamplesMixed = 0;
    pThis->mSamplesToTimer = 0;

    pThis->mTimerClient.SetContext(pThis);
    pThis->mTimerClient.SetCallback(RwacTimerClient);
    pThis->GetSystem()->AddTimerClient(&pThis->mTimerClient, TimerClient::STAGE_BEFORE_PROCESS);
    return true;
}

/**
  \brief Releases the service: removes the timer client, uninstalls SND9 and frees the mix buffer.
*/
// 0x831834D0
void Snd9Service::ReleaseEvent()
{
    GetSystem()->RemoveTimerClient(&mTimerClient);
    SNDSYS_restore();

    if (mpMixBufStart)
        System::GetInstance()->Free(mpMixBufStart);
}

/**
  \brief Recreates the SND9 mixer for a new output sample rate (same voices and output channels as
  SNDSYSI_init sets up).
  \param sampleRate  The new sample rate (Hz).
*/
// 0x831956F0
void Snd9Service::UpdateSnd9SampleRate(float sampleRate)
{
    MIX_destroy();

    MIXCONFIG mc;
    mc.inputchannels = sndgs.sso.set.voicesmaincpu;
    mc.outputchannels = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
    // Rounded to the nearest Hz in a local (as RoundToInt; the binary converts into a stack temporary first).
    int outputRate = sampleRate >= 0.0f ? static_cast<int>(sampleRate + 0.5f) : static_cast<int>(sampleRate - 0.5f);
    mc.outputrate = outputRate;
    mc.chanovercallback = SNDVOICEI_free;
    mc.outputinterleaved = 0;
    MIX_create(&mc);
}

/**
  \brief Timer client run before each mixer frame: follows sample rate changes, services SND9, and mixes one frame
  of SND9 output into the mix buffer, running SND9's 100 Hz and variable timer servers at their sample positions.
  \param pContext  The Snd9Service.
*/
// 0x83195790
void Snd9Service::RwacTimerClient(void *pContext, float)
{
    Snd9Service *pThis = static_cast<Snd9Service *>(pContext);

    float *pMixBuf0 = pThis->mpMixBuf[0];
    float *pMixBuf1 = pThis->mpMixBuf[1];
    float *pMixBuf2 = pThis->mpMixBuf[2];
    float *pMixBuf3 = pThis->mpMixBuf[3];
    float *pMixBuf4 = pThis->mpMixBuf[4];
    float *pMixBuf5 = pThis->mpMixBuf[5];
    float sampleRate = pThis->GetSystem()->GetSampleRate();
    void *pOutput[OUTPUT_CHANNELS] = { pMixBuf0, pMixBuf1, pMixBuf2, pMixBuf3, pMixBuf4, pMixBuf5 };

    if (sampleRate != pThis->mSampleRate)
    {
        pThis->UpdateSnd9SampleRate(sampleRate);
        pThis->mSampleRate = sampleRate;
        pThis->mTimerTick = 0;
        pThis->mTimerSamplesMixed = 0;
        pThis->mSamplesToTimer = 0;
    }

    SNDSYS_service();

    int samplesLeft = MIXER_FRAME_SIZE;
    do
    {
        if (pThis->mSamplesToTimer <= 0)
        {
            // A 100 Hz tick is due.
            ++pThis->mTimerTick;
            SNDSYSI_100hzserver();
            SNDSYSI_variabletimerservice();

            // Samples from here to the next tick's sample position (tick * rate / 100), in whole groups of 16. The
            // mask has seven digits, so it also clears the top four bits (as the binary).
            pThis->mSamplesToTimer = (RoundToInt(sampleRate) * pThis->mTimerTick / 100 - pThis->mTimerSamplesMixed) & 0xFFFFFF0;
            pThis->mTimerSamplesMixed += pThis->mSamplesToTimer;

            // Restart the count now and then (every 300 seconds) so the product cannot overflow.
            if (pThis->mTimerTick > 30000)
            {
                pThis->mTimerTick = 0;
                pThis->mTimerSamplesMixed = 0;
            }
        }

        int samples = pThis->mSamplesToTimer < samplesLeft ? pThis->mSamplesToTimer : samplesLeft;
        pThis->mSamplesToTimer -= samples;
        samplesLeft -= samples;

        MIX_audio(pOutput, samples);
        SNDPKTPLAYI_flushcallbackdata();

        pMixBuf0 += samples;
        pMixBuf1 += samples;
        pMixBuf2 += samples;
        pMixBuf3 += samples;
        pMixBuf4 += samples;
        pMixBuf5 += samples;
        pOutput[0] = pMixBuf0;
        pOutput[1] = pMixBuf1;
        pOutput[2] = pMixBuf2;
        pOutput[3] = pMixBuf3;
        pOutput[4] = pMixBuf4;
        pOutput[5] = pMixBuf5;
    }
    while (samplesLeft > 0);
}

} // namespace core
} // namespace audio
} // namespace rw
