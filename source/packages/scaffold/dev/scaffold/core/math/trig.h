// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Math trig helpers for animation: fast sine/cosine of angle pairs and arrays, and the
/// quarter-pi range reduction they use.

#ifndef SCAFFOLD_CORE_MATH_TRIG_H
#define SCAFFOLD_CORE_MATH_TRIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "scaffold/profiling/impl/profileimpl.h"

namespace Math {

void MyVerifySinCos(float A, float B, float SinA, float CosA, float SinB, float CosB, const float EPS);

void TrigClampQUARTERPI(const float A, float *newA, float *signcosA, float *invertA);

void TrigClampQUARTERPI_N(const float *A, int Num, float *newA, float *signcosA, float *invertA);

rw::math::vpu::Vector4 AnimSinCos2Fast(float A, float B);

rw::math::vpu::Vector4 AnimSinCos2Fastest(float A, float B);

void AnimSinCosNFastest(unsigned int NumQuats, const float *A, const float *B, float *SinA, float *CosA, float *SinB, float *CosB);

void AnimSinCosNFast(unsigned int NumQuats, const float *A, const float *B, float *SinA, float *CosA, float *SinB, float *CosB);

void AnimSinCos4Fast(const float *A, const float *B, float *SinA, float *CosA, float *SinB, float *CosB);

void AnimSinCos4Fastest(const float *A, const float *B, float *SinA, float *CosA, float *SinB, float *CosB);

/**
  \brief Sines and cosines of two angles (rw::math::vpu::SinCosFast2), profiled.
  \param A  First angle, in radians.
  \param B  Second angle, in radians.
  \return   (sin A, cos A, sin B, cos B).
*/
// 0x83744618
#line 26
inline rw::math::vpu::Vector4 AnimSinCos2(float A, float B)
{
    PROFILE_FUNCTION();
    // Assigned rather than initialized: the binary builds the result in a temporary and copies it.
    rw::math::vpu::Vector4 sinCos;
    sinCos =rw::math::vpu::SinCosFast2(rw::math::vpu::VecFloat(A), rw::math::vpu::VecFloat(B));
    return sinCos;
}

} // namespace Math

#endif // SCAFFOLD_CORE_MATH_TRIG_H
