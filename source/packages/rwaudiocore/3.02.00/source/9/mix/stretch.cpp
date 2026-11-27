// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's time-stretch filter: plays a sample faster or slower without changing its pitch by skipping or
/// repeating windows of it, cross-fading at each cut. Where a window may be cut is precomputed in the sample's side
/// band data (one offset byte per window pair).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and static names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\stretch.cpp);
/// the four static helpers and SFILTER_timestretchsetratio sit between smixer.cpp and supf.cpp in the binary
/// (UNPROVEN: setratio is not in the Skate 2 file).

#include <string.h>
#include "../cmn/sndcmn.h"
#include "sfstrtch.h"

enum
{
    /// Bytes of the mixer's ping-pong buffers (MIX_create), which the source data normally goes to.
    kPingPongBufBytes = 8380,
};

/// Magnitude of a float as the binary computes it (a select, not fabs).
#define STRETCH_ABS(x) ((x) >= 0.0f ? (x) : -(x))

/**
  \brief Cross-fades from one window to the next over a window: the first part fades src1 into itself delta frames
         on, the last delta frames fade the end of src1 into the start of src2. A positive delta fades out (gain 1 to
         0), a negative one fades in.
  \param src1        The window being left.
  \param src2        The window that follows.
  \param dest        Destination, windowsize frames.
  \param windowsize  Frames in a window.
  \param delta       Frames skipped (positive) or repeated (negative).
*/
// 0x8313C958
static void crossfade(float *src1, float *src2, float *dest, int windowsize, int delta)
{
    const float one = 1.0f;
    float gain;
    float step;
    if (delta > 0)
    {
        gain = 1.0f;
        step = -1.0f / (float)windowsize;
    }
    else
    {
        delta = -delta;
        gain = 0.0f;
        step = 1.0f / (float)windowsize;
    }

    int i;
    for (i = delta; i < windowsize; ++i)
    {
        dest[i - delta] = src1[i - delta] * (one - gain) + src1[i] * gain;
        gain += step;
    }
    for (i = 0; i < delta; ++i)
    {
        dest[i - delta + windowsize] = src1[i - delta + windowsize] * (one - gain) + src2[i] * gain;
        gain += step;
    }
}

/**
  \brief Decides what to do with the next window pair: keep it, skip part of it (stretch ratio 1 or more) or repeat
         part of it (below 1), whichever keeps the accumulated timing error smallest; the cut offset comes from the
         side band.
  \param windowsize   Frames in a window.
  \param stretchratio Source frames per output frame.
  \param ppsideband   The side band read position; advanced by one byte, or two when a window is repeated.
  \param sampleerror  The accumulated timing error in frames; updated.
  \return             Frames to skip (positive), to repeat (negative) or 0.
*/
// 0x8313CC08
static int determineaction(int windowsize, float stretchratio, unsigned char **ppsideband, float *sampleerror)
{
    unsigned char *psideband = *ppsideband;
    int delta = windowsize / 2 + *psideband;
    if (stretchratio < 1.0f)
    {
        float keeperror = *sampleerror + (float)windowsize - (float)windowsize * stretchratio;
        float repeaterror = (float)(2 * windowsize - delta) + *sampleerror - (float)windowsize * stretchratio * 2.0f;
        if (STRETCH_ABS(keeperror) < STRETCH_ABS(repeaterror))
        {
            *sampleerror = keeperror;
            *ppsideband = psideband + 1;
            return 0;
        }
        *sampleerror = repeaterror;
        *ppsideband = psideband + 2;
        return -delta;
    }

    float keeperror = *sampleerror + (float)windowsize - (float)windowsize * stretchratio;
    float skiperror = (float)(windowsize + delta) + *sampleerror - (float)windowsize * stretchratio;
    if (STRETCH_ABS(keeperror) < STRETCH_ABS(skiperror))
    {
        *sampleerror = keeperror;
        *ppsideband = psideband + 1;
        return 0;
    }
    *sampleerror = skiperror;
    *ppsideband = psideband + 1;
    return delta;
}

/**
  \brief Builds the next output window from the source: a straight copy, or a copy with delta frames skipped or
         repeated around a cross-fade. The first window comes from the input buffer when a previous skip left one
         there.
  \param ts            The time-stretch state.
  \param ppsampledata  The source read position; advanced past the frames used.
  \param delta         determineaction's result.
*/
// 0x8313CD28
static void applyaction(TIMESTRETCHSTATE *ts, float **ppsampledata, int delta)
{
    float *pcurrent;
    float *pnext;
    if (ts->inputsamples > 0)
    {
        pcurrent = ts->input;
        pnext = *ppsampledata;
    }
    else
    {
        pcurrent = *ppsampledata;
        pnext = pcurrent + ts->windowsize;
    }

    if (delta == 0)
    {
        memcpy(ts->output, pcurrent, ts->windowsize * sizeof(float));
        ts->outputsamples = ts->windowsize;
        ts->framesleft -= ts->windowsize;
        *ppsampledata = pnext;
    }
    else if (delta > 0)
    {
        memcpy(ts->output, pcurrent, delta * sizeof(float));
        crossfade(pcurrent, pnext, &ts->output[delta], ts->windowsize, delta);
        ts->outputsamples = ts->windowsize + delta;
        ts->framesleft -= ts->windowsize;
        *ppsampledata = pnext;
    }
    else
    {
        crossfade(pcurrent, pnext, ts->output, ts->windowsize, delta);
        memcpy(&ts->output[ts->windowsize], pnext - delta, (ts->windowsize + delta) * sizeof(float));
        ts->framesleft -= 2 * ts->windowsize;
        ts->outputsamples = 2 * ts->windowsize + delta;
        *ppsampledata = pnext + ts->windowsize;
    }
    ts->inputsamples = 0;
    ts->outputstart = 0;
}

/**
  \brief Copies frames of the output window to the destination.
  \param ts             The time-stretch state.
  \param poutputframes  Frames still wanted; reduced by the frames copied.
  \param ppoutputdata   The destination; advanced past the frames copied.
  \return               Frames copied.
*/
// 0x8313CE90
static int transferframes(TIMESTRETCHSTATE *ts, int *poutputframes, float **ppoutputdata)
{
    float *psrc = &ts->output[ts->outputstart];
    float *pdst = *ppoutputdata;
    int frames = ts->outputsamples;
    if (*poutputframes <= frames)
    {
        frames = *poutputframes;
    }
    memcpy(pdst, psrc, frames * sizeof(float));
    ts->outputstart += frames;
    ts->outputsamples -= frames;
    *poutputframes -= frames;
    *ppoutputdata += frames;
    return frames;
}

/**
  \brief How many more source frames stretching the next frames needs, with the side band's decisions simulated
         on copies of the side band position and timing error.
  \param ptsstate      The TIMESTRETCHSTATE.
  \param outputframes  Output frames wanted.
  \return              Source frames to fetch (beyond those already in the input buffer).
*/
// 0x8313CF18
int stretchframesneeded(void *ptsstate, int outputframes)
{
    TIMESTRETCHSTATE *ts = (TIMESTRETCHSTATE *)ptsstate;
    int delta = 0;
    if (outputframes > ts->outputsamples)
    {
        outputframes -= ts->outputsamples;
        unsigned char *psideband = ts->psideband;
        int framesleft = ts->framesleft;
        float sampleerror = ts->sampleerror;
        int framesneeded = 0;
        if (outputframes > 0)
        {
            int windowsize = ts->windowsize;
            while (framesleft >= windowsize)
            {
                int frames;
                if (framesleft < 2 * windowsize)
                {
                    frames = ts->windowsize;
                    delta = 0;
                }
                else
                {
                    delta = determineaction(windowsize, ts->stretchratio, &psideband, &sampleerror);
                    if (delta >= 0)
                    {
                        frames = ts->windowsize;
                    }
                    else
                    {
                        frames = 2 * ts->windowsize;
                    }
                }
                framesneeded += frames;
                framesleft -= frames;
                if (outputframes > frames + delta)
                {
                    outputframes -= frames + delta;
                    if (outputframes <= 0)
                    {
                        break;
                    }
                }
                else
                {
                    outputframes = 0;
                    break;
                }
            }

            // A skip keeps the next window in the input buffer.
            if (delta > 0)
            {
                framesneeded += windowsize;
            }
            if (outputframes > 0)
            {
                if (outputframes > framesleft)
                {
                    framesneeded += framesleft;
                }
                else
                {
                    framesneeded += outputframes;
                }
            }
        }

        // Frames already in the input buffer need not be fetched.
        if (framesneeded > ts->inputsamples)
        {
            return framesneeded - ts->inputsamples;
        }
    }
    return 0;
}

/**
  \brief Stretches source frames into output frames: first what is left of the output window, then window by window
         while the side band has windows; past the side band's end the source is copied unchanged.
  \param ptsstate      The TIMESTRETCHSTATE.
  \param outputframes  Output frames wanted.
  \param psampledata   Source frames (stretchframesneeded of them).
  \param poutputdata   Destination.
  \return              Output frames written.
*/
// 0x8313D018
int stretch(void *ptsstate, int outputframes, float *psampledata, float *poutputdata)
{
    TIMESTRETCHSTATE *ts = (TIMESTRETCHSTATE *)ptsstate;
    int frameswritten = transferframes(ts, &outputframes, &poutputdata);
    if (outputframes != 0)
    {
        int delta = 0;
        while (outputframes > 0)
        {
            if (ts->framesleft < ts->windowsize)
            {
                break;
            }
            if (ts->framesleft < 2 * ts->windowsize)
            {
                delta = 0;
            }
            else
            {
                delta = determineaction(ts->windowsize, ts->stretchratio, &ts->psideband, &ts->sampleerror);
            }
            applyaction(ts, &psampledata, delta);
            frameswritten += transferframes(ts, &outputframes, &poutputdata);
        }

        // A skip leaves the next window for the next call.
        if (delta > 0)
        {
            memcpy(ts->input, psampledata, ts->windowsize * sizeof(float));
            psampledata += ts->windowsize;
            ts->inputsamples = ts->windowsize;
        }

        // Past the end of the side band the source plays unstretched.
        if (outputframes > 0)
        {
            if (outputframes > ts->framesleft)
            {
                outputframes = ts->framesleft;
            }
            memcpy(poutputdata, psampledata, outputframes * sizeof(float));
            frameswritten += outputframes;
            ts->framesleft -= outputframes;
        }
    }
    return frameswritten;
}

/**
  \brief Sets the stretch ratio.
  \param ptss   The time-stretch state.
  \param ratio  Source frames per output frame, 0x1000 = 1.0.
*/
// 0x8313D178
void SFILTER_timestretchsetratio(TIMESTRETCHSTATE *ptss, int ratio)
{
    ptss->stretchratio = (float)ratio * (1.0f / 4096.0f);
}

/**
  \brief The time-stretch filter (SFILTERNODE::filterfn): fetches the source frames the next output frames need from
         the next filter (into the mixer's ping-pong buffer, or the filter's own buffer when that is too small) and
         stretches them; a short result is padded with silence.
  \param pstate        The TIMESTRETCHSTATE.
  \param outputframes  Output frames wanted.
  \param psrcpassed    Buffer for the source frames.
  \param pdstpassed    Destination.
  \return              outputframes, 0 when a packet player has not got the frames yet, or the next filter's result
                       when it delivered nothing.
*/
// 0x8316B190
int SFILTER_timestretch(void *pstate, int outputframes, void *psrcpassed, void *pdstpassed, int)
{
    TIMESTRETCHSTATE *ptss = (TIMESTRETCHSTATE *)pstate;

    // Past the side band the filter only forwards (the binary asks for kTimeStretchPriority frames, kept).
    if (ptss->framesleft == 0)
    {
        return ptss->sfn.pfnnext->filterfn(ptss->sfn.pfnnext, kTimeStretchPriority, pdstpassed, psrcpassed,
                                           ptss->sfn.requester);
    }

    int framesneeded = stretchframesneeded(ptss, outputframes);

    // A streamed voice waits until its packet player holds enough frames.
    if (ptss->packetinstancehandle >= 0)
    {
        SNDPACKETCHAN *ppc = sndpps.ppc[ptss->packetinstancehandle];
        if (framesneeded > (int)(ppc->outstandingplatformframes + ppc->outstandingframes))
        {
            return 0;
        }
    }

    if (framesneeded > 0)
    {
        if (framesneeded * (int)sizeof(float) > ptss->staticPingPongBufSize)
        {
            int size = (framesneeded & ~63) + 64;
            if (ptss->srcBufSize < size)
            {
                Snd9::Util::ReallocBuf((void **)&ptss->plocalsrc, &ptss->srcBufSize, size, sizeof(float));
            }
            psrcpassed = ptss->plocalsrc + 2;
        }
        int result = ptss->sfn.pfnnext->filterfn(ptss->sfn.pfnnext, framesneeded, pdstpassed, psrcpassed,
                                                 ptss->sfn.requester);
        if (result <= 0)
        {
            return result;
        }
    }

    int frames = stretch(ptss, outputframes, (float *)psrcpassed, (float *)pdstpassed);
    if (frames < outputframes)
    {
        memset((float *)pdstpassed + frames, 0, (outputframes - frames) * sizeof(float));
    }
    return outputframes;
}

/**
  \brief Frees the filter's own source buffer (SFILTERNODE::restorefn).
  \param pstate  The TIMESTRETCHSTATE.
*/
// 0x8316B2E0
void SFILTER_timestretchrestore(void *pstate)
{
    TIMESTRETCHSTATE *ptss = (TIMESTRETCHSTATE *)pstate;
    if (ptss->plocalsrc)
    {
        SNDMEMI_free(ptss->plocalsrc);
        ptss->plocalsrc = 0;
        ptss->srcBufSize = 0;
    }
}

/**
  \brief Sets up a time-stretch filter on a sample's side band data: byte 1 is half the window size, bytes 2 to 5
         the frames it covers (big-endian), the cut offsets follow from byte 6. The ratio starts at 1.0.
  \param ptss        The time-stretch state.
  \param psideband   The side band data.
  \param voice       The voice, or -1 for a streamed voice (no packet player check).
  \return            0.
*/
// 0x8316B340
int SFILTER_timestretchinit(TIMESTRETCHSTATE *ptss, unsigned char *psideband, int voice)
{
    ptss->sfn.filterfn = SFILTER_timestretch;
    ptss->sfn.restorefn = SFILTER_timestretchrestore;
    if (voice >= 0)
    {
        ptss->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(voice));
    }
    else
    {
        ptss->packetinstancehandle = -1;
    }
    ptss->stretchratio = 1.0f;
    ptss->psideband = psideband + 6;
    ptss->sampleerror = 0.0f;
    ptss->windowsize = 2 * psideband[1];
    ptss->framesleft = SNDI_getb(psideband + 2, 4);
    ptss->inputsamples = 0;
    ptss->outputsamples = 0;
    ptss->outputstart = 0;
    ptss->plocalsrc = 0;
    ptss->srcBufSize = 0;
    ptss->staticPingPongBufSize = kPingPongBufBytes;
    return 0;
}
