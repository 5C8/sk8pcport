// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) MPEG layer 3 data: feeds the packets of the voice's packet
/// player to a CODA MPEG decoder and decodes float frames. The two channels of a stereo stream share one decoder:
/// the first channel's unpacker decodes both and leaves the second channel's frames in a buffer, which the second
/// channel's unpacker copies out; a stream of more than two channels gives each channel its own decoder.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code). SFILTER_unpackmpegp
/// sits in the bulk unit's mixer filter run (after sfhpffir8.cpp's code), its restore and init functions in the
/// later mix run (before sinitl3.cpp's); both places fit the ALPHA order (UNPROVEN). Names of the static and of
/// locals are reconstructions.

#include <string.h>
#include "../cmn/sndcmn.h"
#include "../extern/coda/cmn/codai.h"
#include "../extern/coda/cmn/lbmpeg.h"
#include "smixer.h"
#include "sfupmpgp.h"

/// Feed's byte count for a packet: the packet's frame count limits the decoding instead.
#define MPEGP_FEED_ALL_BYTES 0x7FFFFFFF

/// Channels a shared decoder serves at most (left and right).
#define MPEGP_SHARED_CHANNELS 2

/// The decode state the first channel of a stereo stream created, taken over by its second channel's unpacker.
static MPEGPDECODESTATE *spmdcsstereo;

/**
  \brief Unpacks the next frames of the stream, taking new packets from the packet player as needed. The first
         channel's unpacker (or any channel's, for more than two channels) feeds each packet to the decoder and
         decodes; for stereo it decodes the second channel into the shared buffer, which the second channel's
         unpacker copies from. When the packet player has no more data, the rest is silence (only if some frames
         were unpacked).
  \param pstate      The unpacker's UNPACKMPEGPSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused (the node's own requester picks the channel).
  \return            The frames unpacked.
*/
// 0x831691E8
int SFILTER_unpackmpegp(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKMPEGPSTATE *pups = (UNPACKMPEGPSTATE *)pstate;
    float *pdst = (float *)pdstp;
    int framesdone = 0;
    MPEGPDECODESTATE *pmdcs = pups->pmdcs;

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
            pups->psample = SNDPKTPLAYI_get(pups->packetinstancehandle, pups->samplechan, &pups->totalframes,
                                            &continuation);
            if (pups->psample)
            {
                if (pups->sfn.requester == 0 || pups->numchannels > MPEGP_SHARED_CHANNELS)
                {
                    // A packet that does not continue the previous one starts a new stream.
                    if (!continuation)
                    {
                        pmdcs->decoder->Reset();
                    }
                    pmdcs->decoder->Feed(pups->psample, MPEGP_FEED_ALL_BYTES, pups->totalframes);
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
            if (pups->sfn.requester != 0 && pups->numchannels <= MPEGP_SHARED_CHANNELS)
            {
                // Second channel of a stereo stream: the first channel's unpacker decoded it already.
                memcpy(pdst + framesdone, pmdcs->pRightBuf + pmdcs->requestdecoded[1] + framesdone,
                       frames * sizeof(float));
            }
            else
            {
                if (pups->sfn.requester == 0 && pups->numchannels == MPEGP_SHARED_CHANNELS)
                {
                    // Room for the second channel's frames until its unpacker has caught up.
                    if (pmdcs->requestdecoded[0] + framestoup > pmdcs->rightBufSize)
                    {
                        Snd9::Util::ReallocBuf((void **)&pmdcs->pRightBuf, &pmdcs->rightBufSize,
                                               pmdcs->requestdecoded[0] + framestoup, sizeof(float));
                    }
                }
                float *pDstBuf[2];
                pDstBuf[0] = pdst + framesdone;
                pDstBuf[1] = pmdcs->pRightBuf + pmdcs->requestdecoded[0] + framesdone;
                pmdcs->decoder->Decode(pDstBuf, frames);
            }
        }

        framesdone += frames;
        pmdcs->requestdecoded[pups->sfn.requester] += frames;
        // Both channels have taken the same frames: the buffer can start over.
        if (pmdcs->requestdecoded[0] == pmdcs->requestdecoded[1])
        {
            pmdcs->requestdecoded[0] = 0;
            pmdcs->requestdecoded[1] = 0;
        }
    }
    return pups->prevframesunpacked;
}

/**
  \brief Releases the unpacker's decode state: the last unpacker using it deletes the decoder and frees the second
         channel's buffer and the state.
  \param pstate  The unpacker's UNPACKMPEGPSTATE.
*/
// 0x83191BB8
void SFILTER_unpackmpegprestore(void *pstate)
{
    UNPACKMPEGPSTATE *pups = (UNPACKMPEGPSTATE *)pstate;
    if (pups->pmdcs)
    {
        pups->pmdcs->refCount--;
        if (pups->pmdcs->refCount == 0)
        {
            delete pups->pmdcs->decoder;
            if (pups->pmdcs->pRightBuf)
            {
                rw::audio::core::System::GetInstance()->Free(pups->pmdcs->pRightBuf);
            }
            rw::audio::core::System::GetInstance()->Free(pups->pmdcs);
            pups->pmdcs = 0;
        }
    }
}

/**
  \brief Sets up a packet MPEG unpacker (sndmix.filterunpackinit) on the packet player of the voice's sound. The
         first channel of a mono or stereo stream creates the decode state, the second channel of a stereo stream
         shares it; a stream of more than two channels gives every channel its own.
  \param pstate  The unpacker's UNPACKMPEGPSTATE (its node's requester already set: the channel).
  \param pupip   The voice and the stream's channel count.
*/
// 0x83191C90
void SFILTER_unpackmpegpinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKMPEGPSTATE *pups = (UNPACKMPEGPSTATE *)pstate;

    if (pupip->numchan <= MPEGP_SHARED_CHANNELS)
    {
        if (pups->sfn.requester == 0)
        {
            pups->pmdcs = spmdcsstereo = static_cast<MPEGPDECODESTATE *>(
                rw::audio::core::System::GetInstance()->Alloc(sizeof(MPEGPDECODESTATE), "mpegdecode"));
            spmdcsstereo->decoder = new Snd::CMpegL3DecF;
            spmdcsstereo->requestdecoded[0] = 0;
            spmdcsstereo->requestdecoded[1] = 0;
            pups->pmdcs->refCount = 1;
            pups->pmdcs->pRightBuf = 0;
            pups->pmdcs->rightBufSize = 0;
        }
        else
        {
            // The second channel of a stereo stream shares the first one's decoder.
            pups->pmdcs = spmdcsstereo;
            pups->pmdcs->refCount = 2;
        }
    }
    else
    {
        // More than two channels: every channel decodes on its own.
        pups->pmdcs = static_cast<MPEGPDECODESTATE *>(
            rw::audio::core::System::GetInstance()->Alloc(sizeof(MPEGPDECODESTATE), "mpegdecode"));
        pups->pmdcs->decoder = new Snd::CMpegL3DecF;
        pups->pmdcs->requestdecoded[0] = 0;
        pups->pmdcs->requestdecoded[1] = 0;
        pups->pmdcs->refCount = 1;
    }

    pups->sfn.filterfn = SFILTER_unpackmpegp;
    pups->sfn.restorefn = SFILTER_unpackmpegprestore;
    pups->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(pupip->voice));
    pups->samplechan = (unsigned char)SNDDRV_getsamplechan(pupip->voice);
    pups->psample = 0;
    pups->totalframes = 0;
    pups->curframe = 0;
    pups->prevframesunpacked = 0;
    pups->numchannels = (unsigned char)pupip->numchan;
    pups->pmdcs->rightBufSize = 0;
}
