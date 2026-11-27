// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MIX_sethighpass: sets a mixer voice's high-pass cut-off, adding its FIR high-pass filter on first use and removing
/// it when the cut-off is off.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and the parameter and local names come from the Skate 2 PDB (rwaudiocore 4.04.00
/// source\9\mix\smixhip.cpp:9).

#include "rw/audio/core/system.h"
#include "../cmn/sndcmn.h"
#include "smixer.h"
#include "sfhpffir8.h"

/// SFILTERNODE::priority of a voice's high-pass filter.
enum
{
    kHighPassPriority = 80
};

/**
  \brief Sets a voice's high-pass cut-off: a cut-off of 0 or less removes and frees the voice's high-pass filter;
         otherwise the filter is created and added to the voice's chain if it has none, then set to the cut-off.
  \param voice       The mixer voice.
  \param cutofffreq  Cut-off frequency in Hz; 0 or less turns the filter off.
*/
// 0x8316ACC0
void MIX_sethighpass(int voice, int cutofffreq)
{
    SNDMIXVOICE *pVoice = &sndmix.smv[voice];

    if (cutofffreq > 0)
    {
        if (!pVoice->phps)
        {
            pVoice->phps = (HPFSTATE *)SNDMEMI_alloc("Highpass Filter State", sizeof(HPFSTATE));
            pVoice->phps->sfn.restorefn = 0;
            pVoice->phps->sfn.priority = kHighPassPriority;
            pVoice->phps->sfn.requester = 0;
            SFILTER_createHPFFIR8(pVoice->phps);
            SFILTER_add(&pVoice->filterhead, &pVoice->phps->sfn);
        }

        // Cut-off and sample rate in 24.8 fixed point (SFILTER_modifyHPFFIR8 takes the cut-off as twice the
        // frequency in 25.7, so the ratio is to the Nyquist rate).
        int params[2];
        params[0] = cutofffreq << 8;
        params[1] = RoundToInt(rw::audio::core::System::GetInstance()->GetSampleRate()) << 8;
        SFILTER_modifyHPFFIR8(pVoice->phps, params);
    }
    else if (pVoice->phps)
    {
        SFILTER_remove(&pVoice->filterhead, &pVoice->phps->sfn);
        SNDMEMI_free(pVoice->phps);
        pVoice->phps = 0;
    }
}
