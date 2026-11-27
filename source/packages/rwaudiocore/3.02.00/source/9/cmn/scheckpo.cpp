// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDI_checkplayopts: keeps a sound's time multiplier in range.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists scheckpo.cpp; Skate 2 dropped the code);
/// It sits between sattrdef.cpp's and sclcptch.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Clamps the time multiplier of play options to kMinTimeMult..kMaxTimeMult.
  \param pOpts  The play options.
*/
// 0x8312A838
void SNDI_checkplayopts(SNDPLAYOPTS *pOpts)
{
    if (pOpts->timemult > kMaxTimeMult)
        pOpts->timemult = kMaxTimeMult;
    else if (pOpts->timemult < kMinTimeMult)
        pOpts->timemult = kMinTimeMult;
}
