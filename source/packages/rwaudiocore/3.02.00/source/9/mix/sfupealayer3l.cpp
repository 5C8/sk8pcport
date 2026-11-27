// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for looped EA Layer 3 data: decodes the sample up to its loop start, then the
/// loop over and over, with a CODA EA Layer 3 decoder into float frames. The two channels of a stereo sample share
/// one decoder: the first channel's unpacker decodes both and leaves the second channel's frames in a buffer, which
/// the second channel's unpacker copies out.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list. The bulk unit emitted this file's code in
/// three runs: SFILTER_unpackgetframeealayer3l (after sfupealayer3.cpp's), the unpack function (mixer filter run,
/// after sfupealayer3.cpp's) and its restore and init functions (after sserver.cpp's code, before
/// cpuloadbalancer.cpp's); the placement is UNPROVEN. Names of the static and of locals are reconstructions.

#include <string.h>
#include "../cmn/sndcmn.h"
#include "../extern/coda/cmn/codai.h"
#include "../extern/coda/cmn/lbmpeg.h"
#include "smixer.h"
#include "sfupealayer3l.h"

/// Feed's byte count for a sample: the frame count limits the decoding instead.
#define EALAYER3L_FEED_ALL_BYTES 0x7FFFFFFF

/// Channels a shared decoder serves (left and right).
#define EALAYER3L_SHARED_CHANNELS 2

/// The decode state the last init created: the first channel of a stereo sample creates it, its second channel's
/// unpacker takes it over.
static EALAYER3L_DECODESTATE *spdecstatestereoeal3l;

/**
  \brief Returns the frame the unpacker has reached (UNPACKINITPARAMS::unpackgetframe).
  \param pstate  The unpacker's UNPACKEALAYER3LSTATE.
*/
// 0x8313C138
int SFILTER_unpackgetframeealayer3l(void *pstate)
{
    return ((UNPACKEALAYER3LSTATE *)pstate)->curframe;
}

/**
  \brief Unpacks the next frames of the sample. When the decoder runs out (the loop start, then each loop end), the
         decoder restarts on the loop's data. The first channel of a stereo sample decodes both channels (the second
         one into the shared buffer), its second channel copies from there.
  \param pstate      The unpacker's UNPACKEALAYER3LSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused (the node's own requester picks the channel).
  \return            The frames unpacked.
*/
// 0x8317CF30
int SFILTER_unpackealayer3l(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKEALAYER3LSTATE *pups = (UNPACKEALAYER3LSTATE *)pstate;
    float *pdst = (float *)pdstp;
    int framesdone = 0;

    while (framestoup > 0)
    {
        int frames;
        if (pups->sfn.requester != 0 && pups->numchannels <= EALAYER3L_SHARED_CHANNELS)
        {
            // Second channel of a stereo sample: the first channel's unpacker decoded it already.
            memcpy(pdst, pups->pdecstate->pRightBuf + pups->pdecstate->requestdecoded[1], framestoup * sizeof(float));
            frames = framestoup;
            framesdone = framestoup;
            framestoup = 0;
        }
        else
        {
            if (pups->sfn.requester == 0 && pups->numchannels == EALAYER3L_SHARED_CHANNELS)
            {
                // Room for the second channel's frames until its unpacker has caught up.
                if (pups->pdecstate->requestdecoded[0] + framestoup > pups->pdecstate->rightBufSize)
                {
                    Snd9::Util::ReallocBuf((void **)&pups->pdecstate->pRightBuf, &pups->pdecstate->rightBufSize,
                                           pups->pdecstate->requestdecoded[0] + framestoup, sizeof(float));
                }
            }
            float *pDstBuf[2];
            pDstBuf[0] = pdst;
            if (pups->numchannels == EALAYER3L_SHARED_CHANNELS)
            {
                pDstBuf[1] = pups->pdecstate->pRightBuf + pups->pdecstate->requestdecoded[0];
            }
            frames = pups->pdecstate->decoder->Decode(pDstBuf, framestoup);
            framesdone += frames;
            pups->curframe += frames;
        }

        pdst += frames;
        if (pups->numchannels <= EALAYER3L_SHARED_CHANNELS)
        {
            pups->pdecstate->requestdecoded[pups->sfn.requester] += frames;
            // Both channels have taken the same frames: the buffer can start over.
            if (pups->pdecstate->requestdecoded[0] == pups->pdecstate->requestdecoded[1])
            {
                pups->pdecstate->requestdecoded[0] = 0;
                pups->pdecstate->requestdecoded[1] = 0;
            }
        }

        // The decoder ran out: restart it on the loop.
        if (frames < framestoup)
        {
            pups->curframe = pups->loopstart;
            pups->pdecstate->decoder->Reset();
            pups->pdecstate->decoder->Feed(pups->ploop, EALAYER3L_FEED_ALL_BYTES, pups->loopend - pups->loopstart + 1);
        }
        framestoup -= frames;
    }
    return framesdone;
}

/**
  \brief Releases the unpacker's decode state: the last unpacker using it deletes the decoder and frees the second
         channel's buffer and the state.
  \param pstate  The unpacker's UNPACKEALAYER3LSTATE.
*/
// 0x83189A58
void SFILTER_unpackealayer3lrestore(void *pstate)
{
    UNPACKEALAYER3LSTATE *pups = (UNPACKEALAYER3LSTATE *)pstate;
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
  \brief Sets up a looped EA Layer 3 unpacker (sndmix.filterunpackinit) on the voice's sample: the decoder first
         gets the sample up to the loop start. The first channel of a stereo sample creates the decode state, the
         second channel shares it; a mono sample gets its own.
  \param pstate  The unpacker's UNPACKEALAYER3LSTATE (its node's requester already set: the channel).
  \param pupip   The sample, its loop and channel count; returns the get-frame function.
*/
// 0x83189B48
void SFILTER_unpackealayer3linit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKEALAYER3LSTATE *pups = (UNPACKEALAYER3LSTATE *)pstate;

    if (pupip->numchan == EALAYER3L_SHARED_CHANNELS)
    {
        if (pups->sfn.requester == 0)
        {
            pups->pdecstate = spdecstatestereoeal3l = static_cast<EALAYER3L_DECODESTATE *>(
                rw::audio::core::System::GetInstance()->Alloc(sizeof(EALAYER3L_DECODESTATE),
                                                              "StereoLoopedEALayer3Decode"));
            spdecstatestereoeal3l->decoder = new Snd::CEALayer3DecF;
            spdecstatestereoeal3l->decoder->Reset();
            pups->ploop = (unsigned char *)pupip->ploopstart;
            pups->loopstart = pupip->sustainstart;
            pups->loopend = pupip->sustainend;
            spdecstatestereoeal3l->decoder->Feed(pupip->psample, EALAYER3L_FEED_ALL_BYTES, pups->loopstart);
            spdecstatestereoeal3l->requestdecoded[0] = 0;
            spdecstatestereoeal3l->requestdecoded[1] = 0;
            spdecstatestereoeal3l->refCount = 1;
            spdecstatestereoeal3l->pRightBuf = 0;
            spdecstatestereoeal3l->rightBufSize = 0;
        }
        else
        {
            // The second channel of a stereo sample shares the first one's decoder.
            pups->pdecstate = spdecstatestereoeal3l;
            pups->pdecstate->refCount = 2;
        }
    }
    else
    {
        pups->pdecstate = spdecstatestereoeal3l = static_cast<EALAYER3L_DECODESTATE *>(
            rw::audio::core::System::GetInstance()->Alloc(sizeof(EALAYER3L_DECODESTATE), "LoopEALayer3Decode"));
        spdecstatestereoeal3l->decoder = new Snd::CEALayer3DecF;
        spdecstatestereoeal3l->decoder->Reset();
        pups->ploop = (unsigned char *)pupip->ploopstart;
        pups->loopstart = pupip->sustainstart;
        pups->loopend = pupip->sustainend;
        spdecstatestereoeal3l->decoder->Feed(pupip->psample, EALAYER3L_FEED_ALL_BYTES, pups->loopstart);
        spdecstatestereoeal3l->requestdecoded[0] = 0;
        pups->pdecstate->refCount = 1;
        pups->pdecstate->pRightBuf = 0;
        pups->pdecstate->rightBufSize = 0;
    }

    pups->sfn.filterfn = SFILTER_unpackealayer3l;
    pups->sfn.restorefn = SFILTER_unpackealayer3lrestore;
    pupip->unpackgetframe = SFILTER_unpackgetframeealayer3l;
    pups->curframe = 0;
    pups->numchannels = pupip->numchan;
}
