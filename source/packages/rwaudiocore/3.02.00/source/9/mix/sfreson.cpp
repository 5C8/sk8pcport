// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's resonance filter: a two-pole band-pass software effect filter (sfxrevc.cpp).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); the four functions
/// sit between sflpffir8.cpp's and sfrsf.cpp's code, which fits the ALPHA order (UNPROVEN). Names of locals are
/// reconstructions.

#include "../cmn/sndcmn.h"
#include "sfreson.h"

/// Added to every input frame so the feedback never decays into denormals.
#define RESON_DENORMAL_OFFSET 1.0e-20f

/// Scale of the gain parameter (1/256: 256 is unity gain).
#define RESON_GAIN_SCALE 0.00390625f

/**
  \brief Runs the two-pole filter y[n] = a0 (x[n]) + 2 r cos(theta) y[n-1] - r^2 y[n-2] over frames; frames pass
         unfiltered when the band width or the resonance frequency is out of range.
  \param prs     The filter's state.
  \param frames  Frames to filter.
  \param psrcp   Input frames (float).
  \param pdstp   Output frames (float).
*/
// 0x8313B7D0
void resonx87(RESONSTATE *prs, int frames, void *psrcp, void *pdstp)
{
    float *psrc = (float *)psrcp;
    float *pdst = (float *)pdstp;
    if (prs->bw < (float)prs->samplerate * (2.0f / PI) && prs->resonfreq > 0.0f &&
        prs->resonfreq < (float)(prs->samplerate >> 1))
    {
        for (int i = 0; i < frames; i++)
        {
            pdst[i] = (psrc[i] + RESON_DENORMAL_OFFSET) * prs->a0 + (prs->r * prs->costheta * 2.0f) * prs->ynminus1 -
                      prs->r * prs->r * prs->ynminus2;
            prs->ynminus2 = prs->ynminus1;
            prs->ynminus1 = pdst[i];
        }
    }
    else
    {
        for (int i = 0; i < frames; i++)
        {
            pdst[i] = psrc[i];
        }
    }
}

/**
  \brief Filters frames: the rest of the chain fills psrcp (pdstp as its scratch buffer), then the resonance
         filter filters them into pdstp.
  \param pstate     The filter's RESONSTATE.
  \param frames     Frames to filter.
  \param psrcp      Input frames (filled by the next filter, if any).
  \param pdstp      Output frames.
  \param requester  Unused (the node's own requester is passed on).
  \return           The frames filtered, or the next filter's result when it gave none.
*/
// 0x8313BAB8
int SFILTER_reson(void *pstate, int frames, void *psrcp, void *pdstp, int requester)
{
    RESONSTATE *prs = (RESONSTATE *)pstate;
    if (prs->sfn.pfnnext)
    {
        frames = prs->sfn.pfnnext->filterfn(prs->sfn.pfnnext, frames, pdstp, psrcp, prs->sfn.requester);
        if (frames <= 0)
        {
            return frames;
        }
    }
    resonx87(prs, frames, psrcp, pdstp);
    return frames;
}

/**
  \brief Sets up a resonance filter's node (no restore function, not linked) and clears its history.
  \param prs  The filter's state.
  \return     0.
*/
// 0x8313BB20
int SFILTER_createRESON(RESONSTATE *prs)
{
    prs->xn = 0.0f;
    prs->ynminus1 = 0.0f;
    prs->ynminus2 = 0.0f;
    prs->sfn.filterfn = SFILTER_reson;
    prs->sfn.pfnnext = 0;
    prs->sfn.pfnnext2 = 0;
    prs->sfn.pfnprev1 = 0;
    prs->sfn.pfnprev2 = 0;
    prs->sfn.clean = 0;
    prs->sfn.restorefn = 0;
    return 0;
}

/**
  \brief Sets the resonance frequency, band width and gain, and designs the filter: the pole radius from the band
         width, the pole angle from the frequency, and a0 normalizing the peak gain.
  \param prs      The filter's state.
  \param pparams  pparams[0] >> 8: the resonance frequency, pparams[1] >> 8: the sample rate, pparams[2] >> 8: the
                  band width (Hz), pparams[3]: the gain (256 = unity).
*/
// 0x8313BB68
void SFILTER_modifyRESON(RESONSTATE *prs, int *pparams)
{
    int resonfreq = pparams[0] >> 8;
    int samplerate = pparams[1] >> 8;
    int bw = pparams[2] >> 8;
    float gain = (float)pparams[3] * RESON_GAIN_SCALE;
    prs->samplerate = samplerate;
    prs->bw = (float)bw;
    prs->resonfreq = (float)resonfreq;

    prs->r = 1.0f - prs->bw * PI / (float)samplerate;
    float rsquared = prs->r * prs->r;
    prs->costheta = SNDI_cos(prs->resonfreq * (2.0f * PI) / (float)prs->samplerate) *
                    (prs->r * 2.0f / (rsquared + 1.0f));
    // sin(theta) = sqrt(1 - cos^2(theta)).
    prs->a0 = SNDI_rootof1plusx(-(prs->costheta * prs->costheta)) * (1.0f - rsquared) * gain;
}
