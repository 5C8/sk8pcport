// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's resample filter: a voice's pitch shift, which pulls source frames through the rest of its chain
/// and resamples them with the cubic (rsfcc) or linear (rsflc) loop, keeping the last source frames as history.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// SFILTER_rsf is in the Skate 2 sfrsf.cpp (line 20; parameter and local names of the Skate 2 PDB);
/// SFILTER_rsfsetpitch just before it and SFILTER_rsfinit after it (placement UNPROVEN). The source filter that
/// follows in the binary is in sfsrc.cpp (Skate 2 file name, ALPHA order). Other names of locals are
/// reconstructions.

#include "sfrsf.h"

/// RSFSTATE::incr16_16 of unity pitch (1.0 in 16.16 fixed point).
#define RSF_UNITY_PITCH 0x10000

/// Source frames RSFSTATE::history keeps.
enum
{
    kRsfHistoryFrames = 4
};

/**
  \brief Sets the resample step.
  \param prs        The filter's state.
  \param pitchmult  The step per output frame (16.16 fixed point: 0x10000 = unity).
*/
// 0x8313BD00
void SFILTER_rsfsetpitch(RSFSTATE *prs, int pitchmult)
{
    prs->incr16_16 = pitchmult;
}

/**
  \brief Filters frames: pulls the source frames the step needs from the rest of the chain (after the history
         frames), resamples them into pdstp and keeps the last source frames as the next call's history. At unity
         pitch the rest of the chain fills pdstp directly. When the chain gives no frames the history is cleared.
  \param pstate        The filter's RSFSTATE.
  \param outputframes  Frames to make.
  \param psrcp         Source frame buffer (filled by the next filter).
  \param pdstp         Output frames.
  \param requester     Unused (the node's own requester is passed on).
  \return              outputframes, or the next filter's result when it gave none.
*/
// 0x8313BD08
int SFILTER_rsf(void *pstate, int outputframes, void *psrcp, void *pdstp, int requester)
{
    RSFSTATE *prs = (RSFSTATE *)pstate;
    float *psrc = (float *)psrcp;
    float *pdst = (float *)pdstp;
    int result = outputframes;

    if (prs->incr16_16 == RSF_UNITY_PITCH)
    {
        // The history frames from the centre on come first; the first call has none.
        int frames = outputframes;
        if (!prs->firstdone)
        {
            frames = outputframes - prs->centersample + kRsfHistoryFrames;
        }
        else
        {
            for (int i = 0; i < kRsfHistoryFrames - prs->centersample; i++)
            {
                *pdst++ = prs->history[prs->centersample + i];
            }
        }

        if (prs->sfn.pfnnext)
        {
            result = prs->sfn.pfnnext->filterfn(prs->sfn.pfnnext, frames, psrcp, pdst, prs->sfn.requester);
        }
        if (result <= 0)
        {
            if (!prs->firstdone)
            {
                prs->firstdone = 1;
            }
            prs->history[0] = 0.0f;
            prs->history[1] = 0.0f;
            prs->history[2] = 0.0f;
            prs->history[3] = 0.0f;
            return result;
        }

        float *plast;
        if (!prs->firstdone)
        {
            plast = &pdst[outputframes - prs->centersample];
            prs->firstdone = 1;
        }
        else
        {
            plast = &pdst[outputframes - kRsfHistoryFrames];
        }
        prs->history[0] = plast[0];
        prs->history[1] = plast[1];
        prs->history[2] = plast[2];
        prs->history[3] = plast[3];
        return outputframes;
    }

    // Source frames the step reaches, the history in front of them.
    int srcframes = (prs->incr16_16 * outputframes + prs->acc16_16) >> 16;
    if (!prs->firstdone)
    {
        srcframes = srcframes - prs->centersample + kRsfHistoryFrames;
        for (int i = 0; i < prs->centersample; i++)
        {
            *psrc++ = 0.0f;
        }
    }
    else
    {
        psrc[0] = prs->history[0];
        psrc[1] = prs->history[1];
        psrc[2] = prs->history[2];
        psrc[3] = prs->history[3];
        psrc += kRsfHistoryFrames;
    }

    if (srcframes > 0 && prs->sfn.pfnnext &&
        (result = prs->sfn.pfnnext->filterfn(prs->sfn.pfnnext, srcframes, pdstp, psrc, prs->sfn.requester)) <= 0)
    {
        if (!prs->firstdone)
        {
            prs->firstdone = 1;
        }
        prs->history[0] = 0.0f;
        prs->history[1] = 0.0f;
        prs->history[2] = 0.0f;
        prs->history[3] = 0.0f;
        return result;
    }

    // Resample from the centre sample on.
    if (prs->firstdone)
    {
        psrc += prs->centersample - kRsfHistoryFrames;
    }
    else
    {
        prs->firstdone = 1;
    }
    // Declared in this order (Skate 2 PDB order; it decides the stack slots).
    unsigned int accfrac = prs->acc16_16 << 16;
    unsigned int accwhole = 0;
    prs->rsf(outputframes, psrc, pdst, &accwhole, &accfrac, prs->incr16_16 >> 16, prs->incr16_16 << 16);
    prs->acc16_16 = (accwhole << 16) | (accfrac >> 16);

    float *plast = &psrc[(prs->acc16_16 >> 16) - prs->centersample];
    prs->history[0] = plast[0];
    prs->history[1] = plast[1];
    prs->history[2] = plast[2];
    prs->history[3] = plast[3];
    // Keep only the fraction: the whole frames were consumed.
    prs->acc16_16 &= 0xFFFF;
    return outputframes;
}

/**
  \brief Sets up a resample filter's node (no restore function) at the start of a voice: no history yet, the cubic
         loop (one history frame before the centre) or the linear one.
  \param prs        The filter's state.
  \param pitchmult  Unused (SFILTER_rsfsetpitch sets the step).
  \param cubic      Non-zero for the cubic loop.
*/
// 0x8313C028
void SFILTER_rsfinit(RSFSTATE *prs, int pitchmult, int cubic)
{
    prs->sfn.filterfn = SFILTER_rsf;
    prs->sfn.restorefn = 0;
    prs->acc16_16 = 0;
    prs->firstdone = 0;
    prs->centersample = 0;
    if (!cubic)
    {
        prs->rsf = rsflc;
    }
    else
    {
        prs->rsf = rsfcc;
        prs->centersample = 1;
    }
    for (int i = 0; i < kRsfHistoryFrames; i++)
    {
        prs->history[i] = 0.0f;
    }
}
