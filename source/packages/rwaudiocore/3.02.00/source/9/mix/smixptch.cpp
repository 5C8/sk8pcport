// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MIX_setpitch and MIX_settimemult: set a mixer voice's pitch (its resample filter, added on first use) and its
/// time-stretch ratio.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name and MIX_setpitch's parameter names come from the Skate 2 PDB (rwaudiocore 4.04.00
/// source\9\mix\smixptch.cpp:8). MIX_settimemult follows it in the binary, before stretch.cpp's later run (Skate 2
/// dropped it; placement UNPROVEN).

#include "../cmn/sndcmn.h"
#include "smixer.h"
#include "sfrsf.h"

enum
{
    /// Highest resample step: four times the source rate (16.16 fixed point).
    kMaxPitchMult = 0x40000,
    /// SFILTERNODE::priority of a voice's resample filter.
    kResamplePriority = 160,
    /// sndmix.resamplequality from which the cubic resampler is used.
    kCubicResampleQuality = 50
};

/**
  \brief Sets a voice's pitch: creates the voice's resample filter on first use (cubic when the resample quality is
         high enough, else linear) and sets its step.
  \param voice      The mixer voice.
  \param pitchmult  Resample step in 16.16 fixed point (0x10000 = unity), clamped to 0x40000.
*/
// 0x8316B028
void MIX_setpitch(int voice, int pitchmult)
{
    SNDMIXVOICE *pVoice = &sndmix.smv[voice];
    int cubic = 0;

    if (pitchmult > kMaxPitchMult)
        pitchmult = kMaxPitchMult;

    if (!pVoice->prss)
    {
        pVoice->prss = (RSFSTATE *)SNDMEMI_alloc("Resample Filter State", sizeof(RSFSTATE));
        if (sndmix.resamplequality >= kCubicResampleQuality)
            cubic = 1;
        pVoice->prss->sfn.restorefn = 0;
        pVoice->prss->sfn.priority = kResamplePriority;
        pVoice->prss->sfn.requester = 0;
        SFILTER_rsfinit(pVoice->prss, pitchmult, cubic);
        SFILTER_add(&pVoice->filterhead, &pVoice->prss->sfn);
    }
    SFILTER_rsfsetpitch(pVoice->prss, pitchmult);
}

/**
  \brief Sets a voice's time-stretch ratio; a voice without a time-stretch filter is left alone.
  \param voice     The mixer voice.
  \param timemult  Source frames per output frame, 0x1000 = 1.0.
*/
// 0x8316B148
void MIX_settimemult(int voice, int timemult)
{
    SNDMIXVOICE *pVoice = &sndmix.smv[voice];
    if (pVoice->ptss)
        SFILTER_timestretchsetratio(pVoice->ptss, timemult);
}
