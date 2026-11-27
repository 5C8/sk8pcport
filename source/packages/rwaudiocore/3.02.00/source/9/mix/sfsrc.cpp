// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's source filter: the input of a software effect graph, which reads the frames the voices mixed into
/// an effect bus's send buffer.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); the three functions
/// sit between sfrsf.cpp's and sfupealayer3.cpp's code, which fits the ALPHA order (UNPROVEN). Names of locals are
/// reconstructions.

#include <string.h>
#include "sfsrc.h"

/**
  \brief Copies frames from the read position into pdstp and moves the position on.
  \param pstate     The filter's SRCSTATE.
  \param frames     Frames to copy.
  \param psrcp      Unused.
  \param pdstp      Output frames.
  \param requester  Unused.
  \return           frames.
*/
// 0x8313C088
int SFILTER_src(void *pstate, int frames, void *psrcp, void *pdstp, int requester)
{
    SRCSTATE *pss = (SRCSTATE *)pstate;
    // Spelled as a shift: the binary computes the size and the pointer step separately.
    memcpy(pdstp, pss->pdata, frames << 2);
    pss->pdata += frames;
    return frames;
}

/**
  \brief Points a source filter at its data (no restore function).
  \param pss    The filter's state.
  \param pdata  The frames to read.
*/
// 0x8313C0E0
void SFILTER_initSOURCE(SRCSTATE *pss, void *pdata)
{
    pss->pdata = (float *)pdata;
    pss->sfn.restorefn = 0;
    pss->sfn.filterfn = SFILTER_src;
}

/**
  \brief Clears a source filter's links and data (the filter function is set by SFILTER_initSOURCE or the effect
         graph).
  \param pss  The filter's state.
  \return     0.
*/
// 0x8313C100
int SFILTER_createSOURCE(SRCSTATE *pss)
{
    pss->sfn.pfnnext = 0;
    pss->sfn.pfnnext2 = 0;
    pss->sfn.pfnprev1 = 0;
    pss->sfn.pfnprev2 = 0;
    pss->sfn.clean = 0;
    pss->pdata = 0;
    return 0;
}
