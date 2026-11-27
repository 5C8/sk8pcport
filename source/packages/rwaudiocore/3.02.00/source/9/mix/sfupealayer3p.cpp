// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) EA Layer 3 data: feeds the packets of the voice's packet
/// player to a CODA EA Layer 3 decoder and decodes float frames. The two channels of a stereo stream share one
/// decoder: the first channel's unpacker decodes both and leaves the second channel's frames in a buffer, which the
/// second channel's unpacker copies out; a stream of more than two channels gives each channel its own decoder.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list. SFILTER_unpackealayer3p sits in the bulk
/// unit's mixer filter run (after sfupealayer3l.cpp's code), its restore and init functions after
/// sfupealayer3l.cpp's in the run after sserver.cpp's code; the placement is UNPROVEN. Names of the static and of
/// locals are reconstructions.

#include <string.h>
#include "../cmn/sndcmn.h"
#include "../extern/coda/cmn/codai.h"
#include "../extern/coda/cmn/lbmpeg.h"
#include "smixer.h"
#include "sfupealayer3p.h"

/// Feed's byte count for a packet: the packet's frame count limits the decoding instead.
#define EALAYER3P_FEED_ALL_BYTES 0x7FFFFFFF

/// Channels a shared decoder serves at most (left and right).
#define EALAYER3P_SHARED_CHANNELS 2

/// The decode state the last init created: the first channel of a stereo stream creates it, its second channel's
/// unpacker takes it over.
static EALAYER3P_DECODESTATE *spdecstatestereoeal3p;

/**
  \brief Unpacks the next frames of the stream, taking new packets from the packet player as needed. The first
         channel's unpacker (or any channel's, for more than two channels) feeds each packet to the decoder and
         decodes; for stereo it decodes the second channel into the shared buffer, which the second channel's
         unpacker copies from. When the packet player has no more data, the rest is silence (only if some frames
         were unpacked).
  \param pstate      The unpacker's UNPACKEALAYER3PSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused (the node's own requester picks the channel).
  \return            The frames unpacked.
*/
// 0x8317D108
int SFILTER_unpackealayer3p(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKEALAYER3PSTATE *pups = (UNPACKEALAYER3PSTATE *)pstate;
    float *pdst = (float *)pdstp;
    int framesdone = 0;
    EALAYER3P_DECODESTATE *pdecstate = pups->pdecstate;

    // The frames unpacked by the previous call are consumed now.
    if (pups->prevframesunpacked)
    {
        SNDPKTPLAYI_freeframes(pups->packetinstancehandle, pups->samplechan, pups->prevframesunpacked);
        pups->prevframesunpacked = 0;
    }

    while (framesdone < framestoup)
    {
        if (pups->curframe >= pups->totalframes)
        {
            int continuation;
            pups->psample = (unsigned char *)SNDPKTPLAYI_get(pups->packetinstancehandle, pups->samplechan,
                                                             &pups->totalframes, &continuation);
            if (pups->psample)
            {
                if (pups->sfn.requester == 0 || pups->numchannels > EALAYER3P_SHARED_CHANNELS)
                {
                    // A packet that does not continue the previous one starts a new stream.
                    if (!continuation)
                    {
                        pdecstate->decoder->Reset();
                    }
                    pdecstate->decoder->Feed(pups->psample, EALAYER3P_FEED_ALL_BYTES, pups->totalframes);
                }
                pups->curframe = 0;
            }
            else
            {
                if (pups->prevframesunpacked)
                {
                    memset(pdst + framesdone, 0, (framestoup - framesdone) * sizeof(float));
                }
                framesdone = framestoup;
            }
        }

        int frames = pups->totalframes - pups->curframe;
        if (framestoup - framesdone < frames)
        {
            frames = framestoup - framesdone;
        }
        pups->curframe += frames;
        pups->prevframesunpacked += frames;

        if (frames)
        {
            if (pups->sfn.requester != 0 && pups->numchannels <= EALAYER3P_SHARED_CHANNELS)
            {
                // Second channel of a stereo stream: the first channel's unpacker decoded it already.
                memcpy(pdst + framesdone, pdecstate->pRightBuf + pdecstate->requestdecoded[1],
                       frames * sizeof(float));
            }
            else
            {
                if (pups->sfn.requester == 0 && pups->numchannels == EALAYER3P_SHARED_CHANNELS)
                {
                    // Room for the second channel's frames until its unpacker has caught up.
                    if (pups->pdecstate->requestdecoded[0] + frames > pups->pdecstate->rightBufSize)
                    {
                        Snd9::Util::ReallocBuf((void **)&pups->pdecstate->pRightBuf, &pups->pdecstate->rightBufSize,
                                               pups->pdecstate->requestdecoded[0] + frames, sizeof(float));
                    }
                }
                float *pDstBuf[2];
                pDstBuf[0] = pdst + framesdone;
                if (pups->numchannels == EALAYER3P_SHARED_CHANNELS)
                {
                    pDstBuf[1] = pdecstate->pRightBuf + pdecstate->requestdecoded[0];
                }
                pdecstate->decoder->Decode(pDstBuf, frames);
            }
        }

        framesdone += frames;
        pdecstate->requestdecoded[pups->sfn.requester] += frames;
        // Both channels have taken the same frames: the buffer can start over.
        if (pdecstate->requestdecoded[0] == pdecstate->requestdecoded[1])
        {
            pdecstate->requestdecoded[0] = 0;
            pdecstate->requestdecoded[1] = 0;
        }
    }
    return pups->prevframesunpacked;
}

/**
  \brief Releases the unpacker's decode state: the last unpacker using it deletes the decoder and frees the second
         channel's buffer and the state.
  \param pstate  The unpacker's UNPACKEALAYER3PSTATE.
*/
// 0x83189E10
void SFILTER_unpackealayer3prestore(void *pstate)
{
    UNPACKEALAYER3PSTATE *pups = (UNPACKEALAYER3PSTATE *)pstate;
    if (pups->pdecstate)
    {
        pups->pdecstate->refCount--;
        if (pups->pdecstate->refCount == 0)
        {
            delete pups->pdecstate->decoder;
            if (pups->pdecstate->pRightBuf)
            {
                rw::audio::core::System::GetInstance()->Free(pups->pdecstate->pRightBuf);
                pups->pdecstate->pRightBuf = 0;
            }
            rw::audio::core::System::GetInstance()->Free(pups->pdecstate);
            pups->pdecstate = 0;
        }
    }
}

/**
  \brief Sets up a packet EA Layer 3 unpacker (sndmix.filterunpackinit) on the packet player of the voice's sound.
         The first channel of a stereo stream creates the decode state, the second channel shares it; any other
         stream gives every channel its own.
  \param pstate  The unpacker's UNPACKEALAYER3PSTATE (its node's requester already set: the channel).
  \param pupip   The voice and the stream's channel count.
*/
// 0x83189F00
void SFILTER_unpackealayer3pinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKEALAYER3PSTATE *pups = (UNPACKEALAYER3PSTATE *)pstate;

    if (pupip->numchan == EALAYER3P_SHARED_CHANNELS)
    {
        if (pups->sfn.requester == 0)
        {
            pups->pdecstate = spdecstatestereoeal3p = static_cast<EALAYER3P_DECODESTATE *>(
                rw::audio::core::System::GetInstance()->Alloc(sizeof(EALAYER3P_DECODESTATE), "ealayer3pdecode"));
            spdecstatestereoeal3p->decoder = new Snd::CEALayer3DecF;
            spdecstatestereoeal3p->requestdecoded[0] = 0;
            spdecstatestereoeal3p->requestdecoded[1] = 0;
            pups->pdecstate->refCount = 1;
            pups->pdecstate->pRightBuf = 0;
            pups->pdecstate->rightBufSize = 0;
        }
        else
        {
            // The second channel of a stereo stream shares the first one's decoder.
            pups->pdecstate = spdecstatestereoeal3p;
            pups->pdecstate->refCount = 2;
        }
    }
    else
    {
        pups->pdecstate = spdecstatestereoeal3p = static_cast<EALAYER3P_DECODESTATE *>(
            rw::audio::core::System::GetInstance()->Alloc(sizeof(EALAYER3P_DECODESTATE), "ealayer3pdecode"));
        spdecstatestereoeal3p->decoder = new Snd::CEALayer3DecF;
        spdecstatestereoeal3p->requestdecoded[0] = 0;
        spdecstatestereoeal3p->requestdecoded[1] = 0;
        pups->pdecstate->refCount = 1;
        pups->pdecstate->pRightBuf = 0;
        pups->pdecstate->rightBufSize = 0;
    }

    pups->sfn.filterfn = SFILTER_unpackealayer3p;
    pups->sfn.restorefn = SFILTER_unpackealayer3prestore;
    pups->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(pupip->voice));
    pups->pdecstate->rightBufSize = 0;
    pups->totalframes = 0;
    pups->curframe = 0;
    pups->numchannels = (unsigned char)pupip->numchan;
    pups->samplechan = (unsigned char)SNDDRV_getsamplechan(pupip->voice);
    pups->psample = 0;
    pups->prevframesunpacked = 0;
}
