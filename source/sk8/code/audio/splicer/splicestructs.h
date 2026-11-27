// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Data records of the sound splicer: a splice and the sample references it is built from, as
/// they are loaded from the splice data files.
///
/// Not written by the generator: the PDB module file lists name this header (in every game module,
/// together with types.h). SPLICE_Data and SPLICE_SampleRef moved here from the former global PDB type header.

#ifndef AUDIO_SPLICER_SPLICESTRUCTS_H
#define AUDIO_SPLICER_SPLICESTRUCTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "types.h"

struct SPLICE_SampleRef;

/// One splice (20 bytes): its name hash, index and category (a SPLICE_TYPE), base volume and pitch
/// with their random ranges, and the list of sample references it plays.
struct SPLICE_Data
{
    unsigned int NameHash;
    unsigned short SpliceIndex;
    signed char eSpliceType;
    unsigned char Num_SampleRefs;
    unsigned short Volume;
    unsigned short Pitch;
    short RND_Pitch;
    unsigned short RND_Vol;
    SPLICE_SampleRef *pSampleRefList;

    SPLICE_Data();
};

/// One sample of a splice (24 bytes): the sample to play, its volume, pitch, start offset, azimuth,
/// duration and fades, the random ranges, voice priority and roll-off type.
struct SPLICE_SampleRef
{
    unsigned short SampleIndex;
    signed char eSpliceType;
    unsigned short Volume;
    unsigned short Pitch;
    unsigned short Offset;
    signed char Az;
    unsigned short Duration;
    unsigned short FadeIn;
    unsigned short FadeOut;
    unsigned short RND_Vol;
    short RND_Pitch;
    unsigned char Priority;
    unsigned char eRollOffType;

    SPLICE_SampleRef();
};

#endif // AUDIO_SPLICER_SPLICESTRUCTS_H
