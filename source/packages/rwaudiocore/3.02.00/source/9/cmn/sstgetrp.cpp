// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRMI_getrequestptr: finds a stream request by its handle.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstgetrp.cpp; Skate 2 dropped the code);
/// It sits between ssine.cpp's and ssysserv.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Finds a request among its stream's allocated requests.
  \param requestHandle  The request (its low byte is the stream).
  \return               The request, NULL when the stream does not exist or has no such request.
*/
// 0x8312D9F8
SNDSTREAMREQUEST *SNDSTRMI_getrequestptr(int requestHandle)
{
    if (requestHandle < 0)
        return 0;

    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(requestHandle & 0xFF);
    if (!pStream)
        return 0;

    SNDSTREAMREQUEST *pRequest = (SNDSTREAMREQUEST *)pStream->allocatedrequests.phead;
    while (pRequest)
    {
        if (pRequest->sndrequesthandle == requestHandle)
            break;
        pRequest = (SNDSTREAMREQUEST *)pRequest->node.pnext;
    }
    return pRequest;
}
