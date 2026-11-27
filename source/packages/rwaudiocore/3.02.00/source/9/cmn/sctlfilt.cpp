// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDCTRL_filteradd and SNDCTRL_filterremove: add a user filter to a sound's voices, or remove it.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sctlfilt.cpp; Skate 2 dropped the code);
/// Both sit between salloc.cpp's and sctrldry.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sfilter.h"
#include "sndcmn.h"

/**
  \brief Adds a user filter to every voice of a sound and of the other sounds sharing its patch key.
  \param shandle     The sound handle.
  \param pFilterDef  The filter definition.
  \return            The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x83186028
int SNDCTRL_filteradd(int shandle, SNDFILTERDEF *pFilterDef)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        int setchan = -1;
        while (iSNDpatchkey(chan, &setchan))
        {
            SNDPLATFORM_filteradd(setchan, pFilterDef);
        }
    }
    return chan;
}

/**
  \brief Removes a user filter from every voice of a sound and of the other sounds sharing its patch key.
  \param shandle   The sound handle.
  \param filterId  The filter (its priority, SNDFILTERDEF::priority).
  \return          The sound's master voice, kSndErrorParam when the handle is not valid.
*/
// 0x831860F8
int SNDCTRL_filterremove(int shandle, int filterId)
{
    int chan = SNDVOICEI_get(shandle);
    if (chan >= 0)
    {
        int setchan = -1;
        while (iSNDpatchkey(chan, &setchan))
        {
            SNDPLATFORM_filterremove(setchan, filterId);
        }
    }
    return chan;
}
