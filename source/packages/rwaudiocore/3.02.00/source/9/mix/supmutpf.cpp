// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) MicroTalk: takes packets from the voice's packet player,
/// decodes them with a CODA MicroTalk decoder and hands the unpacked frames back to the packet player on the next
/// call.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\supmutpf.cpp).

#include <string.h>
#include "../cmn/sndcmn.h"
#include "../extern/coda/cmn/codai.h"
#include "supmtpf.h"

/**
  \brief Frees the unpacker's decoder (SFILTERNODE::restorefn).
  \param pstate  The unpacker's UNPACKMTPFSTATE.
*/
// 0x8313D408
void SFILTER_unpackmtpfrestore(void *pstate)
{
    delete ((UNPACKMTPFSTATE *)pstate)->pDecoder;
}

/**
  \brief Decodes the next frames of the stream, feeding the decoder new packets from the packet player as needed;
         when the player has no more data, the rest is silence (only if some frames were unpacked).
  \param pstate      The unpacker's UNPACKMTPFSTATE.
  \param framestoup  Frames to unpack.
  \param psrcpassed  Unused (an unpacker is the head of its filter chain).
  \param pdstpassed  Float destination.
  \param requester   Unused.
  \return            The frames unpacked by this call.
*/
// 0x83192290
int SFILTER_unpackmtpf(void *pstate, int framestoup, void *psrcpassed, void *pdstpassed, int requester)
{
    UNPACKMTPFSTATE *pups = (UNPACKMTPFSTATE *)pstate;
    float *pout = (float *)pdstpassed;
    float *pdst = pout;
    int framesunpacked = 0;

    // The frames unpacked by the previous call are consumed now.
    if (pups->prevframesunpacked)
    {
        SNDPKTPLAYI_freeframes(pups->packetinstancehandle, pups->samplechan, pups->prevframesunpacked);
        pups->prevframesunpacked = 0;
    }

    while (framestoup > 0)
    {
        int frames = pups->pDecoder->Decode(&pdst, framestoup);
        pups->prevframesunpacked += frames;
        pups->curframe += frames;
        pout += frames;
        framesunpacked += frames;
        pdst = pout;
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
                    memset(pout, 0, framestoup * sizeof(float));
                }
                pups->totalframes = 0;
                return framesunpacked;
            }
            pups->curframe = 0;

            // A packet that does not continue the previous one restarts the MicroTalk state.
            Snd::MTFSTATE mts;
            mts = pups->pDecoder->GetState();
            if (!continuation)
            {
                mts.bufframes = 0;
                mts.doWholeInit = 1;
            }
            else
            {
                mts.doWholeInit = 0;
            }
            pups->pDecoder->SetState(&mts, 0);
            pups->pDecoder->SetCodecVersion(1);

            // The packet's first byte is not MicroTalk data.
            pups->pDecoder->Feed(pups->psample + 1, pups->totalframes * 4, pups->totalframes);
        }
        else
        {
            framestoup -= frames;
        }
    }
    return framesunpacked;
}

/**
  \brief Sets up a packet MicroTalk unpacker (sndmix.filterunpackinit) on the packet player of the voice's sound
         and creates its decoder. It sets no get-frame function.
  \param pstate  The unpacker's UNPACKMTPFSTATE.
  \param pupip   The voice, the frames of the first packet and the platform version.
*/
// 0x83192448
void SFILTER_unpackmtpfinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKMTPFSTATE *pups = (UNPACKMTPFSTATE *)pstate;
    pups->sfn.filterfn = SFILTER_unpackmtpf;
    pups->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(pupip->voice));
    pups->samplechan = (unsigned char)SNDDRV_getsamplechan(pupip->voice);
    pups->psample = 0;
    pups->curframe = 0;
    pups->platformver = pupip->platformver;
    pups->totalframes = pupip->totalframes;
    pups->sfn.restorefn = SFILTER_unpackmtpfrestore;
    pups->pDecoder = new Snd::CMTBLKDecf;
    pups->prevframesunpacked = 0;
}
