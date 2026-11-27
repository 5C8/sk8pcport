// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 play options: SNDplaysetdef, which fills an SNDPLAYOPTS with its defaults.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name is the Skate 2 rwaudiocore file list's (UNPROVEN for 3.02.00: Skate 2 dropped the function), its
/// place fits the bulk unit's ALPHA emission order. The parameter name is a reconstruction.

#include "snd/sndo.h"
#include "sndcmn.h"

/// Defaults of a sound's play options.
enum
{
    kSndPlayDefaultLevel = 127,             ///< vol, velocity and drylevel: full.
    kSndPlayDefaultKey = 60,                ///< keynum: middle C, the patch's root key.
    kSndPlayDefaultMult = 0x1000,           ///< pitchmult and timemult: 4.12 fixed point unity.
    kSndPlayDefaultLowPassCutoff = 0xFFFF   ///< lowpasscutoff: filter open.
};

/**
  \brief Fills play options with their defaults: full volume, velocity and dry level, the root key, unity pitch
         and time multipliers, both filters open, no effect level, azimuth 0.
  \param pOpts  The play options.
  \return       0.
*/
// 0x8312D178
int SNDplaysetdef(SNDPLAYOPTS *pOpts)
{
    // Store order of the binary (the compiler keeps the source order here).
    pOpts->highpasscutoff = 0;
    pOpts->velocity = kSndPlayDefaultLevel;
    pOpts->pitchmult = kSndPlayDefaultMult;
    pOpts->keynum = kSndPlayDefaultKey;
    pOpts->timemult = kSndPlayDefaultMult;
    pOpts->lowpasscutoff = kSndPlayDefaultLowPassCutoff;
    pOpts->vol = kSndPlayDefaultLevel;
    pOpts->drylevel = kSndPlayDefaultLevel;
    pOpts->fxlevel0 = 0;
    pOpts->azimuth = 0;
    return kSndErrorNone;
}
