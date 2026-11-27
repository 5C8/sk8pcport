// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's unpack filter for streamed (packet) 16-bit PCM: takes packets from the voice's packet player,
/// converts them to float and hands the unpacked frames back to the packet player on the next call.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\mix\suppf.cpp).

#include <string.h>
#include "../cmn/sndcmn.h"
#include "smixer.h"
#include "suppf.h"

/**
  \brief Unpacks the next frames of the stream to float, taking new packets from the packet player as needed; when
         it has no more data, the rest is silence (only if some frames were unpacked).
  \param pstate      The unpacker's UNPACKPFSTATE.
  \param framestoup  Frames to unpack.
  \param psrcp       Unused (an unpacker is the head of its filter chain).
  \param pdstp       Float destination.
  \param requester   Unused.
  \return            The frames unpacked.
*/
// 0x8313D428
int SFILTER_unpackpf(void *pstate, int framestoup, void *psrcp, void *pdstp, int requester)
{
    UNPACKPFSTATE *pups = (UNPACKPFSTATE *)pstate;
    float *pdst = (float *)pdstp;

    // The frames unpacked by the previous call are consumed now.
    if (pups->prevframesunpacked)
    {
        SNDPKTPLAYI_freeframes(pups->packetinstancehandle, pups->samplechan, pups->prevframesunpacked);
        pups->prevframesunpacked = 0;
    }

    while (framestoup > 0)
    {
        if (pups->curframe >= pups->totalframes)
        {
            int totalframes;
            int continuation;
            pups->psample = (signed char *)SNDPKTPLAYI_get(pups->packetinstancehandle, pups->samplechan, &totalframes,
                                                           &continuation);
            if (!pups->psample)
            {
                if (pups->prevframesunpacked)
                {
                    memset(pdst, 0, framestoup * sizeof(float));
                }
                break;
            }
            pups->curframe = 0;
            pups->totalframes = totalframes;
        }

        int frames = pups->totalframes - pups->curframe;
        if (framestoup < frames)
        {
            frames = framestoup;
        }
        sndmix.decode16(frames, (short *)pups->psample + pups->curframe, pdst);
        framestoup -= frames;
        pups->curframe += frames;
        pups->prevframesunpacked += frames;
        pdst += frames;
    }
    return pups->prevframesunpacked;
}

/**
  \brief Sets up a packet 16-bit PCM unpacker (sndmix.filterunpackinit) on the packet player of the voice's sound.
         It sets neither a restore nor a get-frame function.
  \param pstate  The unpacker's UNPACKPFSTATE.
  \param pupip   The voice.
*/
// 0x8313D548
void SFILTER_unpackpfinit(void *pstate, UNPACKINITPARAMS *pupip)
{
    UNPACKPFSTATE *pups = (UNPACKPFSTATE *)pstate;
    pups->sfn.filterfn = SFILTER_unpackpf;
    pups->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(pupip->voice));
    pups->samplechan = (unsigned char)SNDDRV_getsamplechan(pupip->voice);
    pups->psample = 0;
    pups->totalframes = -1;
    pups->curframe = 0;
    pups->prevframesunpacked = 0;
}
