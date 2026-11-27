// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ProLogic2Encoder, the Dolby Pro Logic II matrix encoder.

#ifndef RW_AUDIO_CORE_PRIVATE_PROLOGIC2ENCODER_H
#define RW_AUDIO_CORE_PRIVATE_PROLOGIC2ENCODER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iir2.h"

namespace rw {
namespace audio {
namespace core {

/// Down-mixes 5.1 to a Pro Logic II encoded stereo pair: the front and surround channels go through all-pass IIR
/// pairs (fixed phase shift coefficients) before they are matrixed. PDB type only: neither its functions nor its
/// static coefficients are in the binary.
class ProLogic2Encoder
{
    static Iir2::FilterCoefficients sFrontPhaseShiftCoefficients0;
    static Iir2::FilterCoefficients sFrontPhaseShiftCoefficients1;
    static Iir2::FilterCoefficients sSurroundPhaseShiftCoefficients0;
    static Iir2::FilterCoefficients sSurroundPhaseShiftCoefficients1;
    Iir2 mIir2PhaseShiftL0;
    Iir2 mIir2PhaseShiftL1;
    Iir2 mIir2PhaseShiftR0;
    Iir2 mIir2PhaseShiftR1;
    Iir2 mIir2PhaseShiftLS0;
    Iir2 mIir2PhaseShiftLS1;
    Iir2 mIir2PhaseShiftRS0;
    Iir2 mIir2PhaseShiftRS1;

public:
    void Encode(float **pDstPointers, float **pSrcPointers);

    ProLogic2Encoder();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_PROLOGIC2ENCODER_H
