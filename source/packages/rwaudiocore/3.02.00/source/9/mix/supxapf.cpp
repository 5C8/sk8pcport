// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) EA-XA: takes packets from the voice's packet player, decodes
/// them with a CODA EA-XA decoder and hands the unpacked frames back to the packet player on the next call.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\supxapf.cpp);
/// SFILTER_unpackxapfrestore is emitted at the head of this file's run (UNPROVEN; Skate 2 places it at
/// supxaf.cpp:74, an identical-code fold).

#include <string.h>
#include "../cmn/sndcmn.h"
#include "../extern/coda/cmn/codai.h"
#include "supxapf.h"

/**
  \brief Frees the unpacker's decoder (SFILTERNODE::restorefn).
  \param pstate  The unpacker's UNPACKXAPFSTATE.
*/
// 0x8313D660
void SFILTER_unpackxapfrestore(void *pstate)
{
    delete ((UNPACKXAPFSTATE *)pstate)->pDecoder;
}

/**
  \brief Decodes the next frames of the stream, feeding the decoder new packets from the packet player as needed;
         when the player has no more data, the rest is silence (only if some frames were unpacked).
  \param pstate      The unpacker's UNPACKXAPFSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused.
  \return            The frames unpacked by this call.
*/
// 0x8317DD98
int SFILTER_unpackxapf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKXAPFSTATE *pups = (UNPACKXAPFSTATE *)pstate;
    float *pdst = (float *)pdstp;
    float *ptmpdst = pdst;
    int framesunpacked = 0;

    // The frames unpacked by the previous call are consumed now.
    if (pups->prevframesunpacked)
    {
        SNDPKTPLAYI_freeframes(pups->packetinstancehandle, pups->samplechan, pups->prevframesunpacked);
        pups->prevframesunpacked = 0;
    }

    while (framestoup > 0)
    {
        int frames = pups->pDecoder->Decode(&ptmpdst, framestoup);
        pups->prevframesunpacked += frames;
        pups->curframe += frames;
        pdst += frames;
        framesunpacked += frames;
        ptmpdst = pdst;
        if (frames < framestoup)
        {
            framestoup -= frames;

            // The packet is used up: feed the decoder the next one.
            int continuation;
            pups->psample = (unsigned char *)SNDPKTPLAYI_get(pups->packetinstancehandle, pups->samplechan,
                                                             &pups->totalframes, &continuation);
            if (!pups->psample)
            {
                if (framestoup > 0 && pups->prevframesunpacked)
                {
                    memset(pdst, 0, framestoup * sizeof(float));
                }
                break;
            }
            pups->curframe = 0;
            pups->pDecoder->Feed(pups->psample, pups->totalframes * 4, pups->totalframes);
        }
        else
        {
            framestoup -= frames;
        }
    }
    return framesunpacked;
}

/**
  \brief Sets up a packet EA-XA unpacker (sndmix.filterunpackinit) on the packet player of the voice's sound and
         creates its decoder. It sets no get-frame function.
  \param pstate  The unpacker's UNPACKXAPFSTATE.
  \param pupip   The voice, the frames of the first packet and the platform version.
*/
// 0x8317DEB8
void SFILTER_unpackxapfinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKXAPFSTATE *pups = (UNPACKXAPFSTATE *)pstate;
    pups->sfn.filterfn = SFILTER_unpackxapf;
    pups->sfn.restorefn = SFILTER_unpackxapfrestore;
    pups->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(pupip->voice));
    pups->samplechan = (unsigned char)SNDDRV_getsamplechan(pupip->voice);
    pups->platformver = pupip->platformver;
    pups->psample = 0;
    pups->totalframes = pupip->totalframes;
    pups->curframe = 0;
    pups->prevframesunpacked = 0;
    pups->pDecoder = new Snd::CEAXABLKDecf;
}
