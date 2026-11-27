// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_requeststatus: the state and times of a stream request.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstrstat.cpp; Skate 2 dropped the code);
/// It sits between ssine.cpp's and ssysserv.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/// SNDREQUESTSTATUS::state (names are reconstructions).
enum
{
    kRequestStateQueued = 0,    ///< No data parsed yet.
    kRequestStateBuffered = 1,  ///< Parsed, waiting behind the playing request.
    kRequestStatePlaying = 2,
    kRequestStateDone = 3       ///< No longer queued.
};

/**
  \brief The state of a stream request and, once its data is parsed, its play position, time to its end and
         buffered time (at the sample rate it plays with).
  \param requestHandle  The request.
  \param pStatus        Receives the status (cleared first).
  \return               0, or kSndErrorParam for a request whose stream does not exist.
*/
// 0x8312DAD0
int SNDSTRM_requeststatus(int requestHandle, SNDREQUESTSTATUS *pStatus)
{
    pStatus->state = kRequestStateQueued;
    pStatus->currenttime = 0;
    pStatus->timetoend = 0;
    pStatus->timebuffered = 0;
    if (requestHandle < 0)
        return kSndErrorParam;

    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(requestHandle & 0xFF);
    if (!pStream)
        return kSndErrorParam;

    SNDSTREAMREQUEST *pRequest = SNDSTRMI_getrequestptr(requestHandle);
    if (!pRequest)
    {
        pStatus->state = kRequestStateDone;
        return kSndErrorNone;
    }
    if (!pRequest->continuation)
    {
        pStatus->state = kRequestStateQueued;
        return kSndErrorNone;
    }

    unsigned int samplerate;
    if ((SNDSTREAMREQUEST *)pStream->allocatedrequests.phead == pRequest)
    {
        pStatus->state = kRequestStatePlaying;
        samplerate = pStream->cursf.samplerate;
    }
    else
    {
        pStatus->state = kRequestStateBuffered;
        samplerate = pStream->newsf.samplerate;
    }
    float msPerFrame = 1000.0f / samplerate;
    pStatus->currenttime = RoundToInt(pRequest->currentframe * msPerFrame);
    pStatus->timetoend = RoundToInt((pRequest->totalframes - pRequest->currentframe) * msPerFrame);
    pStatus->timebuffered = RoundToInt(pRequest->outstandingframes * msPerFrame);
    return kSndErrorNone;
}
