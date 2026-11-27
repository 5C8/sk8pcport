// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_status: the queued requests and buffered time of a stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sststat.cpp; Skate 2 dropped the code);
/// It sits between ssine.cpp's and ssysserv.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"
#include "rw/core/filesys/stream.h"

/// Bytes a buffered-time estimate counts at most (Stream::Gettable).
#define SND_STREAM_MAX_GETTABLE 4000000

/**
  \brief The status of a stream: its queued requests, the current one and the buffered time (the packet player's
         queued frames, or before it has any, the rwcore stream's buffered bytes at the request's data rate).
  \param strmHandle  The stream.
  \param pStatus     Receives the status (cleared first).
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x8312DE60
int SNDSTRM_status(int strmHandle, SNDSTREAMSTATUS *pStatus)
{
    pStatus->outstandingrequests = 0;
    pStatus->timebuffered = 0;
    pStatus->currentrequest = 0;
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    pStatus->outstandingrequests = pStream->allocatedrequests.items;
    if (pStatus->outstandingrequests)
    {
        pStatus->currentrequest = ((SNDSTREAMREQUEST *)pStream->allocatedrequests.phead)->sndrequesthandle;
        if (pStream->cursf.samplerate)
        {
            SNDPACKETCHAN *pPacketChan = sndpps.ppc[pStream->packetinstancehandle];
            pStatus->timebuffered = 1000 * (pPacketChan->outstandingplatformframes + pPacketChan->outstandingframes) /
                                    pStream->cursf.samplerate;
            if (!pStatus->timebuffered)
            {
                SNDSTREAMREQUEST *pRequest = SNDSTRMI_getrequestptr(pStatus->currentrequest);
                if (pRequest->avgdatarate)
                {
                    unsigned int gettable = pStream->pRwCoreStream->Gettable();
                    if (gettable > SND_STREAM_MAX_GETTABLE)
                        gettable = SND_STREAM_MAX_GETTABLE;
                    pStatus->timebuffered = 1000 * gettable / pRequest->avgdatarate;
                }
            }
        }
    }
    return kSndErrorNone;
}
