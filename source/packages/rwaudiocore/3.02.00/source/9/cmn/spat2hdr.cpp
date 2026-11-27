// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 patches: SNDI_patchtohdr, which reads the sample format, attributes and sample data of a bank patch or a
/// stream header.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists spat2hdr.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include <string.h>
#include "snd/sndo.h"
#include "sndcmn.h"
#include "sgendef.h"

/// Bytes before the tags of a timbre patch ("PT" and two bytes, as SNDbankremove skips them).
enum
{
    kPatchTimbresOffset = 4
};

/// Copies the time-stretch data of a channel out of the patch into memory of its own.
#define SND_COPYTIMESTRETCH(chan)                                                                              \
    {                                                                                                          \
        unsigned int size = info.tagsize;                                                                      \
        pssa->ptsdata[chan] = SNDMEMI_alloc("Time Stretch Data Chan " #chan, size);                            \
        memcpy(pssa->ptsdata[chan], info.tagptr, size);                                                        \
        pssa->tsdatasize[chan] = size;                                                                         \
    }

/**
  \brief Reads a patch's sample format, attributes and sample data. A generic stream patch ("GSTR") is read by
         SNDI_patchtohdrgen; any other is a timbre patch ("PT"), whose tags give the format (default 44100 Hz, one
         channel, sample representation 10), the channels' azimuth offsets (added to the default source azimuths),
         time-stretch data (copied), priority, effect level, user data and the offsets of the channels' samples
         (made pointers into pBank).
  \param pBank       Base of the sample offsets.
  \param pPatch      The patch.
  \param pssf        Receives the sample format.
  \param pssa        Receives the sample attributes.
  \param pssd        Receives the frame count and the channels' samples.
  \param pIsGeneric  Receives 1 for a generic stream patch, 0 for a timbre patch; may be NULL.
*/
// 0x83166E90
void SNDI_patchtohdr(void *pBank, TAGGEDPATCH *pPatch, SNDSAMPLEFORMAT *pssf, SNDSAMPLEATTR *pssa,
                     SNDSAMPLEDESC *pssd, unsigned char *pIsGeneric)
{
    SNDTAGINFO info;

    memset(pssf, 0, sizeof(*pssf));
    memset(pssa, 0, sizeof(*pssa));
    memset(pssd, 0, sizeof(*pssd));

    const unsigned char *pId = reinterpret_cast<const unsigned char *>(pPatch);
    // Not "PT" but "GSTR": a generic stream patch.
    if (!(pId[0] == 'P' && pId[1] == 'T') && pId[0] == 'G' && pId[1] == 'S' && pId[2] == 'T' && pId[3] == 'R')
    {
        SNDI_patchtohdrgen(0, reinterpret_cast<Sndgendef::GENTAGGEDPATCH *>(pPatch), pssf, pssa, pssd);
        if (pIsGeneric)
        {
            *pIsGeneric = 1;
        }
    }
    else
    {
        if (pIsGeneric)
        {
            *pIsGeneric = 0;
        }

        SND_attrsetdef(pssa);
        pssf->samplerate = 44100;
        pssf->channels = 1;
        pssf->samplerep = 10;
        pssd->totalframes = 0;
        info.ptag = reinterpret_cast<unsigned char *>(pPatch) + kPatchTimbresOffset;

        int userdata = 0;
        while (SNDI_gettag(&info))
        {
            if (info.tagtype == kSndTagSampleRep)
                pssf->samplerep = static_cast<unsigned char>(info.tagval);
            else if (info.tagtype == kSndTagAzimuth0)
                pssa->azimuth[0] = static_cast<unsigned short>(info.tagval);
            else if (info.tagtype == kSndTagAzimuth1)
                pssa->azimuth[1] = static_cast<unsigned short>(info.tagval);
            else if (info.tagtype == kSndTagAzimuth2)
                pssa->azimuth[2] = static_cast<unsigned short>(info.tagval);
            else if (info.tagtype == kSndTagAzimuth3)
                pssa->azimuth[3] = static_cast<unsigned short>(info.tagval);
            else if (info.tagtype == kSndTagAzimuth4)
                pssa->azimuth[4] = static_cast<unsigned short>(info.tagval);
            else if (info.tagtype == kSndTagAzimuth5)
                pssa->azimuth[5] = static_cast<unsigned short>(info.tagval);
            else if (info.tagtype == kSndTagTimeStretch0)
                SND_COPYTIMESTRETCH(0)
            else if (info.tagtype == kSndTagTimeStretch1)
                SND_COPYTIMESTRETCH(1)
            else if (info.tagtype == kSndTagTimeStretch2)
                SND_COPYTIMESTRETCH(2)
            else if (info.tagtype == kSndTagTimeStretch3)
                SND_COPYTIMESTRETCH(3)
            else if (info.tagtype == kSndTagTimeStretch4)
                SND_COPYTIMESTRETCH(4)
            else if (info.tagtype == kSndTagTimeStretch5)
                SND_COPYTIMESTRETCH(5)
            else if (info.tagtype == kSndTagPlatformVer)
                pssa->platformver = static_cast<unsigned char>(info.tagval);
            else if (info.tagtype == kSndTagNumChan)
                pssf->channels = static_cast<unsigned char>(info.tagval);
            else if (info.tagtype == kSndTagSampleRate)
                pssf->samplerate = static_cast<unsigned short>(info.tagval);
            else if (info.tagtype == kSndTagTotalFrames)
                pssd->totalframes = info.tagval;
            else if (info.tagtype == kSndTagFxLevel0)
                pssa->fxlevel0 = static_cast<signed char>(info.tagval);
            else if (info.tagtype == kSndTagPriority)
                pssa->priority = static_cast<signed char>(info.tagval);
            // Sample offsets: made pointers into pBank below.
            else if (info.tagtype == kSndTagSampleOffset0)
                pssd->psamples[0] = reinterpret_cast<void *>(info.tagval);
            else if (info.tagtype == kSndTagSampleOffset1)
                pssd->psamples[1] = reinterpret_cast<void *>(info.tagval);
            else if (info.tagtype == kSndTagSampleOffset2)
                pssd->psamples[2] = reinterpret_cast<void *>(info.tagval);
            else if (info.tagtype == kSndTagSampleOffset3)
                pssd->psamples[3] = reinterpret_cast<void *>(info.tagval);
            else if (info.tagtype == kSndTagSampleOffset4)
                pssd->psamples[4] = reinterpret_cast<void *>(info.tagval);
            else if (info.tagtype == kSndTagSampleOffset5)
                pssd->psamples[5] = reinterpret_cast<void *>(info.tagval);
            else if (info.tagtype == kSndTagUserData)
            {
                pssa->puserdata[userdata] = info.tagptr;
                pssa->userdatasize[userdata] = info.tagsize;
                ++userdata;
            }
        }

        for (int chan = pssf->channels - 1; chan >= 0; --chan)
        {
            pssa->azimuth[chan] = static_cast<unsigned short>(pssa->azimuth[chan] +
                                                              sndgs.srcchancfg3d[pssf->channels - 1][chan]);
            pssd->psamples[chan] = static_cast<char *>(pBank) + reinterpret_cast<int>(pssd->psamples[chan]);
        }
    }
}
