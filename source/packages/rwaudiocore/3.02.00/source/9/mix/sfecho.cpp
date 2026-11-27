// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's echo filter: a user filter (SNDFILTERDEF) that runs a voice's frames through a feedback delay
/// line (an all-pass comb: out = delayed - fb * (in + fb * delayed)).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code). SNDI_echo and
/// SFILTER_echo sit after sfamplf.cpp's code in the bulk unit's first filter run, the restore, create and modify
/// functions in the later filter run (after sfbpffir8.cpp's); both places fit the ALPHA order (UNPROVEN). Names of
/// locals are reconstructions.

#include <string.h>
#include "../cmn/sndcmn.h"
#include "sfecho.h"

/// Added to every delay line input so the feedback never decays into denormals.
#define ECHO_DENORMAL_OFFSET 1.0e-20f

/// Scale of the feedback parameter (0..127) to a level.
#define ECHO_FEEDBACK_SCALE (1.0f / 127.0f)

/// The delay line is a whole number of these frames (SNDI_echo works four frames at a time).
#define ECHO_BLOCK_FRAMES 16

/**
  \brief Echoes frames that fit before the end of the delay line, four at a time: each input frame plus the fed-back
         delayed frame goes into the delay line, the output is the delayed frame minus the feedback share of that.
         The map flags it inline (out of line copy kept, called by SFILTER_echo).
  \param pes     The filter's state.
  \param frames  Frames to echo (a multiple of four).
  \param psrcp   Input frames.
  \param pdstp   Output frames.
*/
// 0x8313A580
inline void SNDI_echo(ECHOSTATE *pes, int frames, void *psrcp, void *pdstp)
{
    float *psrc = (float *)psrcp;
    float *pdst = (float *)pdstp;
    float *pend = pdst + frames;
    float *pdelay = pes->pdelaybuf + pes->sampleindex;

    while (pdst < pend)
    {
        float in0 = pdelay[0] * pes->fblevels + psrc[0] + ECHO_DENORMAL_OFFSET;
        float in1 = pdelay[1] * pes->fblevels + psrc[1] + ECHO_DENORMAL_OFFSET;
        float in2 = pdelay[2] * pes->fblevels + psrc[2] + ECHO_DENORMAL_OFFSET;
        float in3 = pdelay[3] * pes->fblevels + psrc[3] + ECHO_DENORMAL_OFFSET;
        pdst[0] = pes->fbneglevels * in0 + pdelay[0];
        pdst[1] = pes->fbneglevels * in1 + pdelay[1];
        pdst[2] = pes->fbneglevels * in2 + pdelay[2];
        pdst[3] = pes->fbneglevels * in3 + pdelay[3];
        pdelay[0] = in0;
        pdelay[1] = in1;
        pdelay[2] = in2;
        pdelay[3] = in3;
        psrc += 4;
        pdst += 4;
        pdelay += 4;
    }
}

/**
  \brief Filters frames: the rest of the chain fills psrcp (pdstp as its scratch buffer), then the frames are echoed
         into pdstp, wrapping around the delay line.
  \param pstate     The filter's ECHOSTATE.
  \param frames     Frames to filter.
  \param psrcp      Input frames (filled by the next filter, if any).
  \param pdstp      Output frames.
  \param requester  Unused (the node's own requester is passed on).
  \return           The frames filtered, or the next filter's result when it gave none.
*/
// 0x8313A8F8
int SFILTER_echo(void *pstate, int frames, void *psrcp, void *pdstp, int requester)
{
    ECHOSTATE *pes = (ECHOSTATE *)pstate;
    if (pes->sfn.pfnnext)
    {
        int result = pes->sfn.pfnnext->filterfn(pes->sfn.pfnnext, frames, pdstp, psrcp, pes->sfn.requester);
        if (result <= 0)
        {
            return result;
        }
    }

    float *psrc = (float *)psrcp;
    float *pdst = (float *)pdstp;
    for (int framesleft = frames; framesleft > 0;)
    {
        if (pes->sampleindex >= pes->bufsamples)
        {
            pes->sampleindex = 0;
        }
        int chunk = pes->bufsamples - pes->sampleindex;
        if (chunk > framesleft)
        {
            chunk = framesleft;
        }
        SNDI_echo(pes, chunk, psrc, pdst);
        pes->sampleindex += chunk;
        framesleft -= chunk;
        psrc += chunk;
        pdst += chunk;
    }
    return frames;
}

/**
  \brief Frees the filter's delay line.
  \param pstate  The filter's ECHOSTATE.
*/
// 0x83168B18
void SFILTER_echorestore(void *pstate)
{
    ECHOSTATE *pes = (ECHOSTATE *)pstate;
    if (pes->punaligneddelaybuf)
    {
        rw::audio::core::System::GetInstance()->Free(pes->punaligneddelaybuf);
        pes->punaligneddelaybuf = 0;
        pes->pdelaybuf = 0;
    }
}

/**
  \brief Sets up an echo filter's node (not linked); the delay line comes with the first SFILTER_modifyECHO.
  \param pes  The filter's state.
  \return     0.
*/
// 0x83168B78
int SFILTER_createECHO(ECHOSTATE *pes)
{
    pes->sfn.pfnnext = 0;
    pes->sfn.pfnnext2 = 0;
    pes->sfn.pfnprev1 = 0;
    pes->sfn.pfnprev2 = 0;
    pes->sfn.clean = 0;
    pes->sfn.restorefn = SFILTER_echorestore;
    pes->sfn.filterfn = SFILTER_echo;
    pes->punaligneddelaybuf = 0;
    pes->pdelaybuf = 0;
    return 0;
}

/**
  \brief Sets the feedback and the delay: the delay line is reallocated (cleared) with a prime number of 16-frame
         blocks near the delay time.
  \param pes      The filter's state.
  \param pparams  The filter parameters: feedback (pparams[0] >> 1, 0..127), delay time (pparams[1] >> 8) and sample
                  rate (pparams[2] >> 8), as SNDI_findprime takes them.
*/
// 0x83168BC0
void SFILTER_modifyECHO(ECHOSTATE *pes, int *pparams)
{
    int feedback = pparams[0] >> 1;
    int delaytime = pparams[1] >> 8;
    int samplerate = pparams[2] >> 8;

    SFILTER_echorestore(pes);
    float fblevels = (float)feedback * ECHO_FEEDBACK_SCALE;
    pes->fblevels = fblevels;
    pes->fbneglevels = -fblevels;
    pes->bufsamples = SNDI_findprime(delaytime, samplerate / ECHO_BLOCK_FRAMES) * ECHO_BLOCK_FRAMES;
    int bufsize = pes->bufsamples * sizeof(float);

    // 16 more bytes so that the delay line can start on a 16-byte boundary.
    pes->punaligneddelaybuf = static_cast<float *>(rw::audio::core::System::GetInstance()->Alloc(
        bufsize + 16, "Echo Filter Delay Buffer"));
    pes->pdelaybuf = (float *)(((unsigned int)pes->punaligneddelaybuf + 15) & ~15);
    memset(pes->pdelaybuf, 0, bufsize);
    pes->sampleindex = 0;
}
