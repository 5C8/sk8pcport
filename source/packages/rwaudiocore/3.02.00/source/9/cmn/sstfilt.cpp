// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_filteradd and SNDSTRM_filterremove: a stream's user filter.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstfilt.cpp; Skate 2 dropped the code);
/// It sits between sserver.cpp's and cpuloadbalancer.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/// User filters a stream keeps (SNDSTREAMCHANNEL::filter).
#define STREAM_FILTERS (sizeof(((SNDSTREAMCHANNEL *)0)->filter) / sizeof(SNDFILTERDEF))

/**
  \brief Adds a user filter to a stream: keeps a copy of the definition in the stream's first free slot (so that
         SNDSTRMI_startstream adds it to later sounds) and adds it to the stream's sound if it has one.
  \param strmHandle  The stream.
  \param pFilterDef  The filter definition.
  \return            0 (also when every slot is used), or kSndErrorParam for a stream that does not exist.
*/
// 0x83188CA8
int SNDSTRM_filteradd(int strmHandle, SNDFILTERDEF *pFilterDef)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    unsigned int slot;
    for (slot = 0; pStream->filter[slot].priority; )
    {
        if (++slot >= STREAM_FILTERS)
            return kSndErrorNone;
    }
    pStream->filter[slot] = *pFilterDef;
    if (pStream->shandle >= 0)
        SNDCTRL_filteradd(pStream->shandle, &pStream->filter[slot]);
    return kSndErrorNone;
}

/**
  \brief Removes a user filter from a stream (and from its sound if it has one).
  \param strmHandle  The stream.
  \param filterId    The filter (its priority).
  \return            0 (also when the stream has no such filter), or kSndErrorParam for a stream that does not exist.
*/
// 0x83188D98
int SNDSTRM_filterremove(int strmHandle, int filterId)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    unsigned int slot;
    for (slot = 0; !pStream->filter[slot].filter || filterId != pStream->filter[slot].priority; )
    {
        if (++slot >= STREAM_FILTERS)
            return kSndErrorNone;
    }
    pStream->filter[slot].filter = 0;
    pStream->filter[slot].priority = 0;
    pStream->filter[slot].id = 0;
    // A handle of 0 counts as no sound here (SNDSTRM_filteradd tests for >= 0), as in the binary.
    if (pStream->shandle)
        SNDCTRL_filterremove(pStream->shandle, filterId);
    return kSndErrorNone;
}
