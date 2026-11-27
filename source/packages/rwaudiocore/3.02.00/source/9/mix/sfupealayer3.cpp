// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for one-shot EA Layer 3 data: decodes the sample with a CODA EA Layer 3 decoder
/// into float frames. The two channels of a stereo sample share one decoder: the first channel's unpacker decodes
/// both and leaves the second channel's frames in a buffer, which the second channel's unpacker copies out.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list. The bulk unit emitted this file's code in
/// three runs, all in its ALPHA order: SFILTER_unpackgetframeealayer3 (after sfrsf.cpp's code), the unpack function
/// (mixer filter run, after eaxadecf.cpp's) and its restore and init functions (the later mix run, before
/// sfupmpgp.cpp's); the placement is UNPROVEN. Names of the static and of locals are reconstructions.

#include <string.h>
#include "../cmn/sndcmn.h"
#include "../extern/coda/cmn/codai.h"
#include "../extern/coda/cmn/lbmpeg.h"
#include "smixer.h"
#include "sfupealayer3.h"

/// Feed's byte count for a sample: the sample's frame count limits the decoding instead.
#define EALAYER3_FEED_ALL_BYTES 0x7FFFFFFF

/// Channels a shared decoder serves (left and right).
#define EALAYER3_SHARED_CHANNELS 2

/// The decode state the last init created: the first channel of a stereo sample creates it, its second channel's
/// unpacker takes it over.
static EALAYER3_DECODESTATE *spdecstatestereoeal3;

/**
  \brief Returns the frame the sample's decoding has reached (UNPACKINITPARAMS::unpackgetframe).
  \param pstate  The unpacker's UNPACKEALAYER3STATE.
*/
// 0x8313C128
int SFILTER_unpackgetframeealayer3(void *pstate)
{
    return ((UNPACKEALAYER3STATE *)pstate)->pdecstate->curframe;
}

/**
  \brief Unpacks the next frames of the sample; past its end the rest is silence. The first channel of a stereo
         sample decodes both channels (the second one into the shared buffer), its second channel copies from
         there and advances the shared frame position.
  \param pstate      The unpacker's UNPACKEALAYER3STATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused (the node's own requester picks the channel).
  \return            1, or -1 once the whole sample has been unpacked.
*/
// 0x8317CD80
int SFILTER_unpackealayer3(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKEALAYER3STATE *pups = (UNPACKEALAYER3STATE *)pstate;
    float *pdst = (float *)pdstp;
    int silentframes;

    if (pups->pdecstate->curframe >= pups->pdecstate->totalframes)
    {
        return -1;
    }

    // Only the frames left in the sample are decoded; the rest of the request is silence.
    if (framestoup > pups->pdecstate->totalframes - pups->pdecstate->curframe)
    {
        silentframes = pups->pdecstate->curframe - pups->pdecstate->totalframes + framestoup;
        framestoup = pups->pdecstate->totalframes - pups->pdecstate->curframe;
    }
    else
    {
        silentframes = 0;
    }

    float *pDstBuf[2];
    if (pups->pdecstate->numchannels == EALAYER3_SHARED_CHANNELS)
    {
        if (pups->sfn.requester == 0)
        {
            // Room for the second channel's frames until its unpacker has caught up.
            int bufframes = pups->pdecstate->requestdecoded[0] + framestoup;
            if (bufframes > pups->pdecstate->rightBufSize)
            {
                Snd9::Util::ReallocBuf((void **)&pups->pdecstate->pRightBuf, &pups->pdecstate->rightBufSize, bufframes,
                                       sizeof(float));
            }
            pDstBuf[0] = pdst;
            pDstBuf[1] = pups->pdecstate->pRightBuf + pups->pdecstate->requestdecoded[0];
            pups->pdecstate->decoder->Decode(pDstBuf, framestoup);
        }
        else
        {
            // Second channel: the first channel's unpacker decoded it already.
            memcpy(pdst, pups->pdecstate->pRightBuf + pups->pdecstate->requestdecoded[1], framestoup * sizeof(float));
            pups->pdecstate->curframe += framestoup;
        }
    }
    else
    {
        pDstBuf[0] = pdst;
        pDstBuf[1] = 0;
        pups->pdecstate->decoder->Decode(pDstBuf, framestoup);
        pups->pdecstate->curframe += framestoup;
    }

    if (silentframes != 0)
    {
        memset(pdst + framestoup, 0, silentframes * sizeof(float));
    }

    if (pups->pdecstate->numchannels <= EALAYER3_SHARED_CHANNELS)
    {
        pups->pdecstate->requestdecoded[pups->sfn.requester] += framestoup;
        // Both channels have taken the same frames: the buffer can start over.
        if (pups->pdecstate->requestdecoded[0] == pups->pdecstate->requestdecoded[1])
        {
            pups->pdecstate->requestdecoded[0] = 0;
            pups->pdecstate->requestdecoded[1] = 0;
        }
    }
    return 1;
}

/**
  \brief Releases the unpacker's decode state: the last unpacker using it deletes the decoder and frees the second
         channel's buffer and the state.
  \param pstate  The unpacker's UNPACKEALAYER3STATE.
*/
// 0x83191820
void SFILTER_unpackealayer3restore(void *pstate)
{
    UNPACKEALAYER3STATE *pups = (UNPACKEALAYER3STATE *)pstate;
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
  \brief Sets up a one-shot EA Layer 3 unpacker (sndmix.filterunpackinit) on the voice's sample. The first channel
         of a stereo sample creates the decode state and hands the decoder the sample, the second channel shares it;
         a mono sample gets its own.
  \param pstate  The unpacker's UNPACKEALAYER3STATE (its node's requester already set: the channel).
  \param pupip   The sample, its frame count and channel count; returns the get-frame function.
*/
// 0x83191910
void SFILTER_unpackealayer3init(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKEALAYER3STATE *pups = (UNPACKEALAYER3STATE *)pstate;

    if (pupip->numchan == EALAYER3_SHARED_CHANNELS)
    {
        if (pups->sfn.requester == 0)
        {
            pups->pdecstate = spdecstatestereoeal3 = static_cast<EALAYER3_DECODESTATE *>(
                rw::audio::core::System::GetInstance()->Alloc(sizeof(EALAYER3_DECODESTATE), "StereoEaLayer3Decode"));
            spdecstatestereoeal3->decoder = new Snd::CEALayer3DecF;
            spdecstatestereoeal3->decoder->Reset();
            spdecstatestereoeal3->decoder->Feed(pupip->psample, EALAYER3_FEED_ALL_BYTES, pupip->totalframes);
            pups->pdecstate->requestdecoded[0] = 0;
            pups->pdecstate->requestdecoded[1] = 0;
            pups->pdecstate->refCount = 1;
            pups->pdecstate->pRightBuf = 0;
            pups->pdecstate->rightBufSize = 0;
        }
        else
        {
            // The second channel of a stereo sample shares the first one's decoder.
            pups->pdecstate = spdecstatestereoeal3;
            pups->pdecstate->refCount = 2;
        }
    }
    else
    {
        pups->pdecstate = spdecstatestereoeal3 = static_cast<EALAYER3_DECODESTATE *>(
            rw::audio::core::System::GetInstance()->Alloc(sizeof(EALAYER3_DECODESTATE), "MonoEaLayer3Decode"));
        spdecstatestereoeal3->decoder = new Snd::CEALayer3DecF;
        spdecstatestereoeal3->decoder->Reset();
        spdecstatestereoeal3->decoder->Feed(pupip->psample, EALAYER3_FEED_ALL_BYTES, pupip->totalframes);
        spdecstatestereoeal3->requestdecoded[0] = 0;
        pups->pdecstate->refCount = 1;
        pups->pdecstate->pRightBuf = 0;
        pups->pdecstate->rightBufSize = 0;
    }

    pups->sfn.filterfn = SFILTER_unpackealayer3;
    pups->sfn.restorefn = SFILTER_unpackealayer3restore;
    pupip->unpackgetframe = SFILTER_unpackgetframeealayer3;
    pups->pdecstate->totalframes = pupip->totalframes;
    pups->pdecstate->curframe = 0;
    pups->pdecstate->numchannels = (unsigned char)pupip->numchan;
}
