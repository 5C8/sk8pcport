// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 math helper: SNDI_cos (Taylor series cosine).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// SNDI_cos is in the Skate 2 sndi_cos.cpp (line 7). SNDI_cheapsqrt, which follows it in the bulk unit, moved to
/// sndi_findprime.cpp, the file of its only caller (strip82, UNPROVEN). Names of locals are reconstructions.

#include "sndcmn.h"

/// Two pi: SNDI_cos and SNDI_sin reduce their angle below it.
#define SND_TWO_PI 6.2831855f

/**
  \brief Cosine of an angle in radians: the Taylor series up to x^12, after reducing angles above 2 pi.
  \param input  Angle in radians (0 or more).
  \return       cos(input).
*/
// 0x8312C740
float SNDI_cos(float input)
{
    while (input > SND_TWO_PI)
    {
        input -= SND_TWO_PI;
    }

    const float x2 = input * input;
    const float x4 = x2 * x2;
    const float x6 = x4 * x2;
    const float x8 = x4 * x4;
    const float x10 = x8 * x2;
    const float x12 = x6 * x6;

    // 1 - x^2/2! + x^4/4! - x^6/6! + x^8/8! - x^10/10! + x^12/12!
    return 1.0f - x2 * 0.5f + x4 * 0.041666668f - x6 * 0.0013888889f + x8 * 2.4801588e-05f - x10 * 2.755732e-07f +
           x12 * 2.0876758e-09f;
}
