// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NFSMixShape: the Nicotine mixer's value conversions (cents, Q15 levels, hundredths of dB) and mix curves.
/// The library shipped without debug info; the declarations are rebuilt from the binary's mangled names
/// (parameter names from the Skate 2 PDB, Nicotine 1.02.00).

#ifndef NICOTINE_NFSMIXSHAPE_HPP
#define NICOTINE_NFSMIXSHAPE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "nicotine/NFSMixerDefines.hpp"  // eMIXTABLEID

/// Free functions of the mixer's shape tables (NFSMixShape.cpp).
namespace NFSMixShape
{
    float GetPitchMultFromCents(int cents);
    int GetQ15FromHundredthsdB(int hundredthsdB);
    int GetdBFromQ15(int q15);
    float GetFloatFromHundredthsdB(int hundredthsdB);
    int GetQ15FromQ7(int q7);
    int GetCurveOutput(eMIXTABLEID etable, int nQ15Ratio, bool bdBOut);
    int GetAzimShapeOutput(eMIXTABLEID etable1, eMIXTABLEID etable2, int *pdistances, int nmixratio);
    int GetCentsFromPitchMult(float ratio);
    int GetIntPitchMultFromCents(int cents);
    float GetFloatCurveOutput(eMIXTABLEID etable, float tval);
}

#endif // NICOTINE_NFSMIXSHAPE_HPP
