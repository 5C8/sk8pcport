// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR filter design (sfir.cpp): the filter state the FIR filters (sfbpffir8.cpp,
/// sfhpffir8.cpp, low-pass FIR) share and the coefficient calculation.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfir.h); the layout from the Skate 2 PDB, checked against the
/// 3.02.00 code (calcFIRCoeffs, SFILTER_modify*FIR8). Which declarations it held is UNPROVEN.

#ifndef SFIR_H
#define SFIR_H

#if defined _MSC_VER
    #pragma once
#endif

/// Filter kinds calcFIRCoeffs designs (values from its switch; names are reconstructions).
enum
{
    kFirLowPass = 2,  ///< Uses cutHigh.
    kFirHighPass = 3, ///< Uses cutLow (limited to 0.8).
    kFirBandPass = 4  ///< Uses cutLow..cutHigh (cutLow limited to 0.8).
};

/// State of an 8-tap FIR filter: the last input frames, the symmetric coefficients (coef[4] is the centre tap, coef[0]
/// the outermost pair) and the cut-off frequencies as fractions of the Nyquist rate. Skate 2 PDB layout (60 bytes).
struct SNDFIRSTATE
{
    float history[8];
    float coef[5];
    float cutLow;
    float cutHigh;
};

/// Designs the filter's coefficients for a filter kind (kFir*) from its cut-off frequencies (sfir.cpp).
void calcFIRCoeffs(SNDFIRSTATE *pfir, int filtType);

/// Clears the filter's history (sfir.cpp).
void SNDI_fir8init(SNDFIRSTATE *pfir);

#endif // SFIR_H
