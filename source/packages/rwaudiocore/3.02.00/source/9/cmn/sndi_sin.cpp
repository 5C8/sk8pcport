// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 math helper SNDI_sin: Taylor series sine.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// SNDI_sin is in the Skate 2 sndi_sin.cpp (line 7). Names of locals are reconstructions.

#include "sndcmn.h"

/// Two pi: SNDI_cos and SNDI_sin reduce their angle below it.
#define SND_TWO_PI 6.2831855f

/**
  \brief Sine of an angle in radians: the Taylor series up to x^13, after reducing angles above 2 pi.
  \param input  Angle in radians (0 or more).
  \return       sin(input).
*/
// 0x8312C958
float SNDI_sin(float input)
{
    while (input > SND_TWO_PI)
    {
        input -= SND_TWO_PI;
    }

    const float x2 = input * input;
    const float x3 = x2 * input;
    const float x5 = x3 * x2;
    const float x7 = x5 * x2;
    const float x9 = x7 * x2;
    const float x11 = x9 * x2;
    const float x13 = x11 * x2;

    // x - x^3/3! + x^5/5! - x^7/7! + x^9/9! - x^11/11! + x^13/13!
    return input - x3 * 0.16666667f + x5 * 0.00833333f - x7 * 0.0001984127f + x9 * 2.7557319e-06f - x11 * 2.5052108e-08f +
           x13 * 1.6059e-10f;
}
