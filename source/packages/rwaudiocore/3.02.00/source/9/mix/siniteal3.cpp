// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 EA Layer 3 link: SNDSYS_linkealayer3, which adds the EA Layer 3 unpackers to the mixer's unpack filters.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 rwaudiocore module file list, its place fits the bulk unit's ALPHA emission
/// order (UNPROVEN).

#include "snd/sndo.h"
#include "../cmn/sndcmn.h"
#include "smixer.h"
#include "sfupealayer3.h"
#include "sfupealayer3l.h"
#include "sfupealayer3p.h"

/// Where EA Layer 3 data sits in sndmix's unpack filter tables (see MIX_playinit).
enum
{
    kUnpackRowEaLayer3 = 5    ///< Row of sample representation 23 (EA Layer 3).
};

/**
  \brief Lets the mixer play EA Layer 3 data: links the one-shot, looped and packet EA Layer 3 unpackers.
*/
// 0x83191EE8
void SNDSYS_linkealayer3()
{
    sndmix.filterunpackinit[kUnpackRowEaLayer3][kUnpackColumnOneShot] = SFILTER_unpackealayer3init;
    sndmix.filterunpackinit[kUnpackRowEaLayer3][kUnpackColumnLooped] = SFILTER_unpackealayer3linit;
    sndmix.filterunpackinit[kUnpackRowEaLayer3][kUnpackColumnPacket] = SFILTER_unpackealayer3pinit;
    sndmix.filterunpacksize[kUnpackRowEaLayer3][kUnpackColumnOneShot] = sizeof(UNPACKEALAYER3STATE);
    sndmix.filterunpacksize[kUnpackRowEaLayer3][kUnpackColumnLooped] = sizeof(UNPACKEALAYER3LSTATE);
    sndmix.filterunpacksize[kUnpackRowEaLayer3][kUnpackColumnPacket] = sizeof(UNPACKEALAYER3PSTATE);
}
