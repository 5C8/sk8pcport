// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_setgreedystate: switches a stream's rwcore stream between greedy and non-greedy reading.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstsetgs.cpp; Skate 2 dropped the code);
/// It sits between ssine.cpp's and ssysserv.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Switches a stream's rwcore stream to greedy or non-greedy reading.
  \param strmHandle  The stream.
  \param greedy      Non-zero for greedy.
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x8312DD60
int SNDSTRM_setgreedystate(int strmHandle, int greedy)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    if (!greedy)
        pStream->pRwCoreStream->SetNonGreedyState();
    else
        pStream->pRwCoreStream->SetGreedyState();
    return kSndErrorNone;
}
