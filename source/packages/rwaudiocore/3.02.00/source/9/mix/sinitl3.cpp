// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 MPEG layer 3 link: SNDSYS_linklayer3, which adds the packet MPEG unpacker to the mixer's unpack filters.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the function), its place fits
/// the bulk unit's ALPHA emission order (UNPROVEN).

#include "snd/sndo.h"
#include "../cmn/sndcmn.h"
#include "smixer.h"
#include "sfupmpgp.h"

/// Where MPEG data sits in sndmix's unpack filter tables (see MIX_playinit).
enum
{
    kUnpackRowMpeg = 4        ///< Row of sample representation 16 (MPEG).
};

/**
  \brief Lets the mixer play streamed MPEG layer 3 data: links the packet MPEG unpacker (there is no one-shot or
         looped one). The generic players' EnableMP3 calls it.
*/
// 0x83191F30
void SNDSYS_linklayer3()
{
    sndmix.filterunpacksize[kUnpackRowMpeg][kUnpackColumnPacket] = sizeof(UNPACKMPEGPSTATE);
    sndmix.filterunpackinit[kUnpackRowMpeg][kUnpackColumnPacket] = SFILTER_unpackmpegpinit;
}
