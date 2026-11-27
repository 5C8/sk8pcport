// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's splitter filter: hands the frames of one filter chain to two consumers, pulling them once and
/// keeping a copy for the second request (the counterpart of the mixer filter, sfmixer.cpp).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); the three functions
/// sit between sfmixer.cpp's and sfupmpgp.cpp's code in the bulk unit's later filter run, which fits the ALPHA order
/// (UNPROVEN). Names of locals are reconstructions.

#include <string.h>
#include "../cmn/sndcmn.h"
#include "sfsplit.h"

/// Requester number the splitter passes to its input.
enum
{
    kSplitterInput = 1
};

/**
  \brief Filters frames: the first of a pair of requests pulls the input's frames into psrcp (pdstp as its scratch
         buffer), copies them to pdstp and keeps a copy; the second request gets the copy.
  \param pstate     The filter's SPLITSTATE.
  \param frames     Frames to filter.
  \param psrcp      Input frames (filled by the next filter).
  \param pdstp      Output frames.
  \param requester  Unused.
  \return           The frames filtered, or the input's result when it gave none.
*/
// 0x83169038
int SFILTER_splitter(void *pstate, int frames, void *psrcp, void *pdstp, int requester)
{
    SPLITSTATE *pss = (SPLITSTATE *)pstate;

    // The copy was taken by the previous request: this one pulls new frames.
    if (pss->mustempty)
    {
        pss->mustempty = 0;
        pss->isempty = 1;
    }
    int bufsize = frames * sizeof(float);
    if (pss->sizebuf < frames)
    {
        if (pss->pdatabuf)
        {
            rw::audio::core::System::GetInstance()->Free(pss->pdatabuf);
        }
        pss->pdatabuf = rw::audio::core::System::GetInstance()->Alloc(bufsize, "Splitter Filter Buffer");
        pss->sizebuf = frames;
    }

    if (pss->isempty)
    {
        int result = pss->sfn.pfnnext->filterfn(pss->sfn.pfnnext, frames, pdstp, psrcp, kSplitterInput);
        if (result <= 0)
        {
            return result;
        }
        memcpy(pdstp, psrcp, bufsize);
        memcpy(pss->pdatabuf, psrcp, bufsize);
        pss->isempty = 0;
    }
    else
    {
        memcpy(pdstp, pss->pdatabuf, bufsize);
        pss->mustempty = 1;
    }
    return frames;
}

/**
  \brief Frees the filter's copy buffer.
  \param pstate  The filter's SPLITSTATE.
*/
// 0x83169168
void SFILTER_splitrestore(void *pstate)
{
    SPLITSTATE *pss = (SPLITSTATE *)pstate;
    if (pss->pdatabuf)
    {
        rw::audio::core::System::GetInstance()->Free(pss->pdatabuf);
    }
}

/**
  \brief Sets up a splitter filter's node (not linked) without a buffer; the first request pulls frames.
  \param pss  The filter's state.
  \return     0.
*/
// 0x83169198
int SFILTER_createSPLIT(SPLITSTATE *pss)
{
    pss->sfn.pfnnext = 0;
    pss->sfn.pfnnext2 = 0;
    pss->sfn.pfnprev1 = 0;
    pss->sfn.pfnprev2 = 0;
    pss->sfn.clean = 0;
    pss->sfn.restorefn = SFILTER_splitrestore;
    pss->sfn.filterfn = SFILTER_splitter;
    pss->sizebuf = 0;
    pss->pdatabuf = 0;
    pss->mustempty = 0;
    pss->isempty = 1;
    return 0;
}
