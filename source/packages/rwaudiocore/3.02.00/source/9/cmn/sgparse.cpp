// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 generic stream patches: SNDI_patchtohdrgen, which reads the sample format and attributes of a "GSTR" patch.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sgparse.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order; Skate It (rwmovie's copy of
/// SND9) has SNDI_patchtohdrgen in sgparse.cpp too. Names of parameters and locals are reconstructions.

#include <string.h>
#include "snd/sndo.h"
#include "sndcmn.h"
#include "sgendef.h"

/**
  \brief Reads the sample format, attributes and frame count of a generic stream patch from its tags (defaults:
         Sndgendef::GENSTREAMTAGS) and gives its channels the default source azimuths.
  \param pBank   The bank of the patch (unused).
  \param pPatch  The patch; its tags follow the header.
  \param pssf    Receives the sample format.
  \param pssa    Receives the sample attributes (and the patch's user data blocks).
  \param pssd    Receives the frame count (sample pointers 0).
*/
// 0x8312BA08
void SNDI_patchtohdrgen(void *pBank, Sndgendef::GENTAGGEDPATCH *pPatch, SNDSAMPLEFORMAT *pssf, SNDSAMPLEATTR *pssa,
                        SNDSAMPLEDESC *pssd)
{
    SNDTAGINFO info;
    int tagval[kSndNumBasicTags];
    void *tagptr[kSndNumBasicTags];
    int exttagval[kSndNumExtendedTags];
    void *exttagptr[kSndNumExtendedTags];
    int userdata = 0;

    memset(pssf, 0, sizeof(*pssf));
    memset(pssa, 0, sizeof(*pssa));
    memset(pssd, 0, sizeof(*pssd));
    SND_attrsetdef(pssa);

    exttagval[kSndTagTotalFrames - kSndTagFirstExtended] = Sndgendef::SND_TAG_GEN_NUM_FRAMES_DEF;
    info.ptag = reinterpret_cast<unsigned char *>(pPatch + 1);
    exttagval[kSndTagNumChan - kSndTagFirstExtended] = Sndgendef::SND_TAG_GEN_NUM_CHAN_DEF;
    exttagval[kSndTagSampleRate - kSndTagFirstExtended] = Sndgendef::SND_TAG_GEN_RATE_DEF;
    exttagval[kSndTagSampleRep - kSndTagFirstExtended] = Sndgendef::SND_TAG_GEN_SAMPLE_REP_DEF;

    while (SNDI_gettag(&info))
    {
        int tag = info.tagtype;
        if (tag < kSndNumBasicTags)
        {
            tagval[tag] = info.tagval;
            tagptr[tag] = info.tagptr;
            if (tag == kSndTagUserData)
            {
                pssa->puserdata[userdata] = info.tagptr;
                pssa->userdatasize[userdata] = info.tagsize;
                ++userdata;
            }
        }
        else if (static_cast<unsigned int>(tag - kSndTagFirstExtended) <= kSndNumExtendedTags - 1)
        {
            unsigned int ext = tag - kSndTagFirstExtended;
            exttagval[ext] = info.tagval;
            exttagptr[ext] = info.tagptr;
        }
        else if (tag == kSndTagEndOfTimbre)
        {
            break;
        }
    }

    pssf->channels = static_cast<unsigned char>(exttagval[kSndTagNumChan - kSndTagFirstExtended]);
    pssf->samplerep = static_cast<unsigned char>(exttagval[kSndTagSampleRep - kSndTagFirstExtended]);
    pssf->samplerate = static_cast<unsigned short>(exttagval[kSndTagSampleRate - kSndTagFirstExtended]);
    pssd->totalframes = exttagval[kSndTagTotalFrames - kSndTagFirstExtended];
    pssa->platformver = Sndgendef::SND_TAG_GEN_VER_DEF;

    for (int chan = 0; chan < pssf->channels; ++chan)
    {
        pssa->azimuth[chan] = sndgs.srcchancfg3d[pssf->channels - 1][chan];
    }
}
