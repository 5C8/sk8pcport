// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 math helper: SNDI_rootof1plusx (Taylor series square root of 1 + x).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 rwaudiocore module file list (Skate 2 dropped the code); the function sits
/// between sndi_mult16.cpp's and sndi_sin.cpp's code, which fits the ALPHA order (UNPROVEN). Names of locals are
/// reconstructions.

#include "sndcmn.h"

/**
  \brief Square root of 1 + x: the Taylor series up to x^7, each term from the last (term(n + 1) = term(n) x
         (1/2 - n) / (n + 1)), summed from the smallest. Accurate for small |x| (SFILTER_modifyRESON passes
         -cos^2).
  \param x  The value added to 1 (|x| < 1).
  \return   sqrt(1 + x).
*/
// 0x8312C8C8
float SNDI_rootof1plusx(float x)
{
    const float term1 = x * 0.5f;
    const float term2 = term1 * x * -0.25f;
    const float term3 = term2 * x * -0.5f;
    const float term4 = term3 * x * -0.625f;
    const float term5 = term4 * x * -0.7f;
    const float term6 = term5 * x * -0.75f;
    const float term7 = term6 * x * -0.7857f;
    return term7 + term6 + term5 + term4 + term3 + term2 + term1 + 1.0f;
}
