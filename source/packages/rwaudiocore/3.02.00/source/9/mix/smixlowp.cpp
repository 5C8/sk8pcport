// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MIX_setlowpass: sets a mixer voice's low-pass, adding its one-pole (RC) low-pass filter on first use and removing
/// it when the filter is fully open.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and the parameter and local names come from the Skate 2 PDB (rwaudiocore 4.04.00
/// source\9\mix\smixlowp.cpp:11).

#include "rw/audio/core/system.h"
#include "../cmn/sndcmn.h"
#include "smixer.h"
#include "sflpf.h"

/// SFILTERNODE::priority of a voice's low-pass filter.
enum
{
    kLowPassPriority = 40
};

/// SFILTER_modifyLPFRC gain of unity (256 = 1.0).
enum
{
    kLpfUnityGain = 256
};

/**
  \brief Sets a voice's low-pass: a leakage of 1.0 or more (no filtering) removes and frees the voice's low-pass
         filter; otherwise the filter is created and added to the voice's chain if it has none, then set.
  \param voice    The mixer voice.
  \param leakage  The filter's input coefficient (the cut-off as a fraction of half the sample rate); 1.0 and more
                  turn the filter off.
*/
// 0x8316AE58
void MIX_setlowpass(int voice, float leakage)
{
    SNDMIXVOICE *pVoice = &sndmix.smv[voice];

    if (leakage < 1.0f)
    {
        if (!pVoice->plps)
        {
            pVoice->plps = (LPFRCSTATE *)SNDMEMI_alloc("Mixer Lowpass Filter State", sizeof(LPFRCSTATE));
            pVoice->plps->sfn.restorefn = 0;
            pVoice->plps->sfn.priority = kLowPassPriority;
            pVoice->plps->sfn.requester = 0;
            SFILTER_createLPFRC(pVoice->plps);
            SFILTER_add(&pVoice->filterhead, &pVoice->plps->sfn);
        }

        // The sample rate in 24.8 and rate * leakage in 25.7 fixed point: SFILTER_modifyLPFRC takes twice their
        // ratio, which gives back the leakage.
        int params[3];
        params[1] = RoundToInt(rw::audio::core::System::GetInstance()->GetSampleRate()) << 8;
        params[0] = RoundToInt(rw::audio::core::System::GetInstance()->GetSampleRate() * leakage) << 7;
        params[2] = kLpfUnityGain;
        SFILTER_modifyLPFRC(pVoice->plps, params);
    }
    else if (pVoice->plps)
    {
        SFILTER_remove(&pVoice->filterhead, &pVoice->plps->sfn);
        SNDMEMI_free(pVoice->plps);
        pVoice->plps = 0;
    }
}
