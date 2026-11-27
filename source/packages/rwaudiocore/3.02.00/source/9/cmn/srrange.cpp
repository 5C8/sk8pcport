// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 random numbers: randrange, a random value in a symmetric range.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists srrange.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include "sndcmn.h"

/// Largest range randrange takes (it scales a 15-bit random number by range / 0x4000 ... range).
enum
{
    kRandRangeMax = 0x10000
};

/**
  \brief A random number between -range and range (about), from the sound system's random generator.
  \param range  The range, clamped to 0..0x10000.
  \return       The number.
*/
// 0x8312D3F0
int randrange(int range)
{
    if (range > kRandRangeMax)
    {
        range = kRandRangeMax;
    }
    else if (range < 0)
    {
        range = 0;
    }
    // (0..0x7FFF) - 0x4000 is -0x4000..0x3FFF: scaled by range and divided by 0x4000.
    return (static_cast<int>((iSNDrandom() & 0x7FFF) - 0x4000) * range) >> 14;
}
