// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR filter design: windowed-sinc coefficients for the low-pass, high-pass and band-pass
/// FIR filters (sflpffir8.cpp, sfhpffir8.cpp, sfbpffir8.cpp).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// calcFIRCoeffs is in the Skate 2 sfir.cpp (line 13); SNDI_fir8init follows it before sfir8.cpp's code (placement
/// UNPROVEN). Names of locals are reconstructions.

#include "../cmn/sndcmn.h"
#include "sfir.h"

/// Highest cut-off (fraction of the Nyquist rate) the high-pass and band-pass designs accept.
#define FIR_MAX_CUTLOW 0.8f

/// Hamming window: FIR_HAMMING_A - cos(...) * FIR_HAMMING_B.
#define FIR_HAMMING_A 0.54f
#define FIR_HAMMING_B 0.46f

/// Taps on each side of the centre tap.
enum
{
    kFirSideTaps = 4
};

/**
  \brief Designs the filter's coefficients: the ideal (sinc) response of the filter kind from its cut-off
         frequencies, shaped by a Hamming window, then normalized to unity gain at the pass band (DC for the
         low-pass and band-pass, Nyquist for the high-pass, whose coefficients alternate in sign).
  \param pfir      The filter.
  \param filtType  kFirLowPass (cutHigh), kFirHighPass (cutLow) or kFirBandPass (cutLow..cutHigh).
*/
// 0x8313AD10
void calcFIRCoeffs(SNDFIRSTATE *pfir, int filtType)
{
    if ((filtType == kFirHighPass || filtType == kFirBandPass) && pfir->cutLow > FIR_MAX_CUTLOW)
    {
        pfir->cutLow = FIR_MAX_CUTLOW;
    }

    // Ideal response: coef[4] is the centre tap, coef[4 - n] the pair n taps away.
    switch (filtType)
    {
    case kFirLowPass:
        pfir->coef[kFirSideTaps] = pfir->cutHigh;
        for (int n = 1; n <= kFirSideTaps; n++)
        {
            float w = (float)n * PI;
            pfir->coef[kFirSideTaps - n] = SNDI_sin(pfir->cutHigh * w) / w;
        }
        break;

    case kFirHighPass:
        // The low-pass response at cutLow; inverted below.
        pfir->coef[kFirSideTaps] = pfir->cutLow;
        for (int n = 1; n <= kFirSideTaps; n++)
        {
            float w = (float)n * PI;
            pfir->coef[kFirSideTaps - n] = SNDI_sin(pfir->cutLow * w) / w;
        }
        break;

    case kFirBandPass:
        // A low-pass of half the band width shifted to the band's centre.
        pfir->coef[kFirSideTaps] = pfir->cutHigh - pfir->cutLow;
        for (int n = 1; n <= kFirSideTaps; n++)
        {
            float w = (float)n * PI;
            pfir->coef[kFirSideTaps - n] = SNDI_sin((pfir->cutHigh - pfir->cutLow) * w * 0.5f) / w *
                                           SNDI_cos((pfir->cutHigh + pfir->cutLow) * w * 0.5f) * 2.0f;
        }
        break;
    }

    // Window the taps and sum them (both sides count twice, the centre once).
    float sum = 0.0f;
    for (int i = 0; i <= kFirSideTaps; i++)
    {
        if (filtType == kFirLowPass || filtType == kFirBandPass)
        {
            pfir->coef[i] = (FIR_HAMMING_A - SNDI_cos((float)i * (PI / 4.0f)) * FIR_HAMMING_B) * pfir->coef[i];
            sum += pfir->coef[i];
        }
        else if (filtType == kFirHighPass)
        {
            // Spectral inversion: negate the low-pass and sum at Nyquist (alternating signs).
            pfir->coef[i] = -((FIR_HAMMING_A - SNDI_cos((float)i * (PI / 4.0f)) * FIR_HAMMING_B) * pfir->coef[i]);
            if (i % 2 == 0)
            {
                sum += pfir->coef[i];
            }
            else
            {
                sum -= pfir->coef[i];
            }
        }
    }
    if (filtType == kFirHighPass)
    {
        sum += 1.0f;
        pfir->coef[kFirSideTaps] += 1.0f;
    }

    float gain = sum * 2.0f - pfir->coef[kFirSideTaps];
    if (gain < 0.0f)
    {
        gain *= -1.0f;
    }
    float scale = 1.0f / gain;
    for (int i = 0; i <= kFirSideTaps; i++)
    {
        pfir->coef[i] = scale * pfir->coef[i];
    }
}

/**
  \brief Clears the filter's history.
  \param pfir  The filter.
*/
// 0x8313B080
void SNDI_fir8init(SNDFIRSTATE *pfir)
{
    pfir->history[0] = 0.0f;
    pfir->history[1] = 0.0f;
    pfir->history[2] = 0.0f;
    pfir->history[3] = 0.0f;
    pfir->history[4] = 0.0f;
    pfir->history[5] = 0.0f;
    pfir->history[6] = 0.0f;
    pfir->history[7] = 0.0f;
}
