// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Definitions of SND9 generic stream patches ("GSTR"): the patch header and the defaults of its tags.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\cmn\sgendef.h), Sndgendef::GENTAGGEDPATCH and GENSTREAMTAGS
/// from its types; the 3.02.00 SNDI_patchtohdrgen uses the same defaults.

#ifndef SGENDEF_H
#define SGENDEF_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sndgendef {

/// Defaults of the tags of a generic stream patch (SNDI_patchtohdrgen): channels, sample rate, frames, sample
/// representation, frame rate and platform version. Enumerators of the Skate 2 PDB.
enum GENSTREAMTAGS
{
    SND_TAG_GEN_NUM_CHAN_DEF = 1,
    SND_TAG_GEN_RATE_DEF = 48000,
    SND_TAG_GEN_NUM_FRAMES_DEF = 0,
    SND_TAG_GEN_SAMPLE_REP_DEF = 10,
    SND_TAG_GEN_FPS_DEF = 83886080,
    SND_TAG_GEN_VER_DEF = 2
};

/// Header of a generic stream patch: its id ("GSTR") and format version; the tags follow it. Layout of the Skate 2
/// PDB (8 bytes).
struct GENTAGGEDPATCH
{
    unsigned char id[4];
    unsigned char MajorVersion;
    unsigned char MinorVersion;
    unsigned char PatchVersion;
    unsigned char pad[1];
};

} // namespace Sndgendef

#endif // SGENDEF_H
