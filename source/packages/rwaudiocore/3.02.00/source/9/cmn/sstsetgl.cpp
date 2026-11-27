// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_setgreedylevel: sets the greedy level of a stream's rwcore stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstsetgl.cpp; Skate 2 dropped the code);
/// It sits between ssine.cpp's and ssysserv.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Sets the greedy level of a stream's rwcore stream (Stream::SetGreedyLevel).
  \param strmHandle   The stream.
  \param greedyLevel  The level (bytes).
  \return             0, or kSndErrorParam for a stream that does not exist.
*/
// 0x8312DCF0
int SNDSTRM_setgreedylevel(int strmHandle, int greedyLevel)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    pStream->pRwCoreStream->SetGreedyLevel(greedyLevel);
    return kSndErrorNone;
}
