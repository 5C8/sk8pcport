// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Links the SND9 mixer's EA XA ADPCM unpack filters into the mixer (sndmix.filterunpackinit row 1).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); MIXI_initunpackxa
/// sits between sserver.cpp's and cmn\cpuloadbalancer.cpp's code, a later emission run that fits the ALPHA order
/// (UNPROVEN). The binary has no caller (MIX_create fills the row itself).

#include "smixer.h"
#include "supxaf.h"
#include "supxalf.h"
#include "supxapf.h"

/**
  \brief Installs the EA XA unpackers (one shot, looped, streamed) and their state sizes.
*/
// 0x8318A190
extern "C" void MIXI_initunpackxa()
{
    sndmix.filterunpackinit[1][0] = SFILTER_unpackxafinit;
    sndmix.filterunpacksize[1][0] = sizeof(UNPACKXAFSTATE);
    // The looped unpacker's size is stored before its init (the binary's order).
    sndmix.filterunpacksize[1][1] = sizeof(UNPACKXALFSTATE);
    sndmix.filterunpackinit[1][1] = SFILTER_unpackxalfinit;
    sndmix.filterunpackinit[1][2] = SFILTER_unpackxapfinit;
    sndmix.filterunpacksize[1][2] = sizeof(UNPACKXAPFSTATE);
}
