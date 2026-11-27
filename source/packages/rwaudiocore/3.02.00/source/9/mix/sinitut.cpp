// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Links the SND9 mixer's MicroTalk unpack filters into the mixer (sndmix.filterunpackinit rows 2 and 3).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); MIXI_initunpackmt
/// starts a later emission run after sndplayer1.cpp's code, which fits the ALPHA order (UNPROVEN). The binary has no
/// caller (MIX_create fills the rows itself).

#include "smixer.h"
#include "supmtf.h"
#include "supmtlf.h"
#include "supmtpf.h"

/**
  \brief Installs the MicroTalk unpackers (one shot, looped, streamed) and their state sizes, for both MicroTalk
         sample representations.
*/
// 0x831947A8
extern "C" void MIXI_initunpackmt()
{
    sndmix.filterunpackinit[2][0] = SFILTER_unpackmtfinit;
    sndmix.filterunpacksize[2][0] = sizeof(UNPACKMTFSTATE);
    sndmix.filterunpackinit[2][2] = SFILTER_unpackmtpfinit;
    sndmix.filterunpacksize[2][2] = sizeof(UNPACKMTPFSTATE);
    sndmix.filterunpackinit[2][1] = SFILTER_unpackmtlfinit;
    sndmix.filterunpacksize[2][1] = sizeof(UNPACKMTLFSTATE);
    sndmix.filterunpackinit[3][0] = SFILTER_unpackmtfinit;
    sndmix.filterunpacksize[3][0] = sizeof(UNPACKMTFSTATE);
    sndmix.filterunpackinit[3][2] = SFILTER_unpackmtpfinit;
    sndmix.filterunpacksize[3][2] = sizeof(UNPACKMTPFSTATE);
    sndmix.filterunpackinit[3][1] = SFILTER_unpackmtlfinit;
    sndmix.filterunpacksize[3][1] = sizeof(UNPACKMTLFSTATE);
}
