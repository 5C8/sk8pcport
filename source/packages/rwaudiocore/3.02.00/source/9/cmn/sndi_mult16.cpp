// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 math helper: SNDI_findmult16, a length that is 16 times a prime (for delay lines).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sndi_mult16.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include "sndcmn.h"

/**
  \brief 16 times the first prime from time * (rate / 16) / 1000 on: a delay length in samples that is a multiple
         of 16 and 16 times a prime.
  \param time  The length in milliseconds.
  \param rate  The sample rate.
  \return      The length in samples.
*/
// 0x8312C898
int SNDI_findmult16(int time, int rate)
{
    return 16 * SNDI_findprime(time, rate / 16);
}
