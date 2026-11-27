// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The FFT of rwaudiocore: allocation of an FFT instance (its tables) and the forward/inverse real and complex
/// transforms (fft.cpp, fftprocess.cpp). FastFirEngine (the ReverbIR1 convolution) is its user.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from the
/// Skate 1/2 PDB module file lists, the declarations from the functions' mangled names and the 2.11.00 / EAAudioCore
/// references (fft.h). DataDescriptor and FFTInstanceHeader, which the references declare here, stay in
/// plugins/packetplayer.h for now: the binary emits DataDescriptor's inline constructor (0x831287B8) in that
/// header's run of inlines.

#ifndef RW_AUDIO_CORE_PRIVATE_FFT_H
#define RW_AUDIO_CORE_PRIVATE_FFT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Allocates an FFT instance of order nOrder (2^nOrder points) into pDesc.
int FFT_Alloc(int nOrder, bool isComplex, DataDescriptor *pDesc);

/// Frees an FFT instance allocated by FFT_Alloc and clears pDesc.
int FFT_Free(DataDescriptor *pDesc);

/// Fills the tables of an FFT instance.
int FFT_Init(void *pInstance);

/// FFT of real samples, in place.
void FFT_ForwardReal(void *pInstance, float *pData);

/// Inverse FFT to real samples, in place.
void FFT_InverseReal(void *pInstance, float *pData);

/// FFT of complex samples (interleaved real, imaginary), in place.
void FFT_ForwardComplex(void *pInstance, float *pData);

/// Inverse FFT of complex samples (interleaved real, imaginary), in place.
void FFT_InverseComplex(void *pInstance, float *pData);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_FFT_H
