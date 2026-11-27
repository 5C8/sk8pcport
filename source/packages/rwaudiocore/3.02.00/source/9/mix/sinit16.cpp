// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Links the SND9 mixer's PCM 16-bit unpack filters into the mixer (sndmix.filterunpackinit row 0).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code), like sinitxa.cpp and
/// sinitut.cpp for MIXI_initunpackxa/MIXI_initunpackmt; MIXI_initunpack16 sits between sfxrevc.cpp's and
/// smixer.cpp's code, which fits the ALPHA order (UNPROVEN). The binary has no caller (MIX_create fills the row
/// itself).

#include "smixer.h"
#include "supf.h"
#include "suplf.h"
#include "suppf.h"

/**
  \brief Installs the PCM 16-bit unpackers (one shot, looped, streamed) and their state sizes.
*/
// 0x8316A840
extern "C" void MIXI_initunpack16()
{
    sndmix.filterunpackinit[0][0] = SFILTER_unpackfinit;
    sndmix.filterunpacksize[0][0] = sizeof(UNPACKFSTATE);
    sndmix.filterunpackinit[0][1] = SFILTER_unpacklfinit;
    sndmix.filterunpacksize[0][1] = sizeof(UNPACKLFSTATE);
    sndmix.filterunpackinit[0][2] = SFILTER_unpackpfinit;
    sndmix.filterunpacksize[0][2] = sizeof(UNPACKPFSTATE);
}
