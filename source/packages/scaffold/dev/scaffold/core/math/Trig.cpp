// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fast sines and cosines for animation: the angles are folded into -pi/4..pi/4 (TrigClampQUARTERPI)
/// and a Taylor series is evaluated in the vector unit, for one pair of angles (sine and cosine of
/// each in one vector), for four pairs, or for arrays of pairs. Each result is checked against the
/// XDK's XMVectorSin/XMVectorCos (MyVerifySinCos).
///
/// The functions sit on the lines of the original file (#line), so the asserts and the profile
/// handles report the binary's line numbers.

#include "trig.h"

#include "rw/math/fpu/constants.h"
#include "xcore/impl/assert.h"

#include <math.h>
#include <xboxmath.h>

/// 2 pi as the binary's literal (the angle range the functions accept).
#define TRIG_TWO_PI 6.2831855f

/// 3 pi / 4.
#define TRIG_THREE_QUARTER_PI 2.3561945f

/// How far a result of the 7-term ("Fast") series may be from XMVectorSin/XMVectorCos.
#define TRIG_FAST_EPSILON 0.0000006f

/// How far a result of the 4-term ("Fastest") series and the pair functions may be off.
#define TRIG_FASTEST_EPSILON 0.000006f

/// The most angles the array functions take (the most bones of a skeleton).
#define TRIG_MAX_ANGLES 200

/// Taylor coefficients for one pair of angles in one vector (sin A, cos A, sin B, cos B): row k
/// holds the coefficients of x^(2k+1) for the sine lanes and of x^(2k) for the cosine lanes.
static const __declspec(align(16)) float invfactorialvec[32] = {
    1.0f, 1.0f, 1.0f, 1.0f,
    -0.166666672f, -0.5f, -0.166666672f, -0.5f,
    0.00833333284f, 0.0416666679f, 0.00833333284f, 0.0416666679f,
    -0.000198412701f, -0.00138888892f, -0.000198412701f, -0.00138888892f,
    2.75573188e-06f, 2.48015876e-05f, 2.75573188e-06f, 2.48015876e-05f,
    -2.5051083e-08f, -2.755732e-07f, -2.5051083e-08f, -2.755732e-07f,
    1.60590444e-10f, 2.08767559e-09f, 1.60590444e-10f, 2.08767559e-09f,
    7.64716361e-13f, 1.14707454e-11f, 7.64716361e-13f, 1.14707454e-11f
};

/// Taylor coefficients for four angles at once: row k holds +-1/k! in every lane (the coefficient
/// of x^k in the sine series for odd k, in the cosine series for even k).
static const __declspec(align(16)) float invfactorialvec4[64] = {
    1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -0.5f,
    -0.166666672f, -0.166666672f, -0.166666672f, -0.166666672f,
    0.0416666679f, 0.0416666679f, 0.0416666679f, 0.0416666679f,
    0.00833333284f, 0.00833333284f, 0.00833333284f, 0.00833333284f,
    -0.00138888892f, -0.00138888892f, -0.00138888892f, -0.00138888892f,
    -0.000198412701f, -0.000198412701f, -0.000198412701f, -0.000198412701f,
    2.48015876e-05f, 2.48015876e-05f, 2.48015876e-05f, 2.48015876e-05f,
    2.75573188e-06f, 2.75573188e-06f, 2.75573188e-06f, 2.75573188e-06f,
    -2.755732e-07f, -2.755732e-07f, -2.755732e-07f, -2.755732e-07f,
    -2.5051083e-08f, -2.5051083e-08f, -2.5051083e-08f, -2.5051083e-08f,
    2.08767559e-09f, 2.08767559e-09f, 2.08767559e-09f, 2.08767559e-09f,
    1.60590444e-10f, 1.60590444e-10f, 1.60590444e-10f, 1.60590444e-10f,
    1.14707454e-11f, 1.14707454e-11f, 1.14707454e-11f, 1.14707454e-11f,
    7.64716361e-13f, 7.64716361e-13f, 7.64716361e-13f, 7.64716361e-13f
};

namespace Math {

/**
  \brief Asserts that the given sines and cosines of A and B are within EPS of XMVectorSin and
         XMVectorCos.
  \param A     First angle, in radians.
  \param B     Second angle, in radians.
  \param SinA  sin A to check.
  \param CosA  cos A to check.
  \param SinB  sin B to check.
  \param CosB  cos B to check.
  \param EPS   The largest error allowed.
*/
// 0x83739EE8
void MyVerifySinCos(float A, float B, float SinA, float CosA, float SinB, float CosB, const float EPS)
#line 48
{
    XMVECTOR refSinA = XMVectorSin(XMVectorReplicate(A));
    XMVECTOR refCosA = XMVectorCos(XMVectorReplicate(A));
    XMVECTOR refSinB = XMVectorSin(XMVectorReplicate(B));
    XMVECTOR refCosB = XMVectorCos(XMVectorReplicate(B));

    const float errorSinA = fabsf(refSinA.x - SinA);
    const float errorCosA = fabsf(refCosA.x - CosA);
    const float errorSinB = fabsf(refSinB.x - SinB);
    const float errorCosB = fabsf(refCosB.x - CosB);
#line 64
    XCORE_ASSERT_MSG(errorSinA <= EPS && errorCosA <= EPS && errorSinB <= EPS && errorCosB <= EPS, "VerifySinCos:: Error is larger than expected - see Lisa\n");
}

/**
  \brief Folds an angle into -pi/4..pi/4 for the series, and says how to undo the fold.

  The angle is first wrapped into -pi..pi. In pi/4..3pi/4 (either sign) it is reflected about
  +-pi/2, so its sine and cosine swap (invertA = +-1: the sign of the angle, which the swapped
  sine takes); in 3pi/4..pi it is reflected about +-pi, so the cosine changes sign (signcosA).

  \param A         The angle, in radians (-2pi..2pi).
  \param newA      The folded angle.
  \param signcosA  The sign to give the cosine of newA (1 or -1).
  \param invertA   0 when sine and cosine keep their places, else the sign of the angle.
*/
// 0x8373A008
void TrigClampQUARTERPI(const float A, float *newA, float *signcosA, float *invertA)
#line 71
{
    *signcosA = 1.0f;
    *newA = A;
    *invertA = 0.0f;

    if (*newA < -rw::math::PI)
        *newA += TRIG_TWO_PI;
    else if (*newA > rw::math::PI)
        *newA -= TRIG_TWO_PI;

    const float angle = *newA;
    const float absAngle = fabsf(angle);
    const float sign = (angle >= 0.0f) ? 1.0f : -1.0f;
    if (absAngle > rw::math::QUARTER_PI && absAngle <= rw::math::HALF_PI)
    {
        *invertA = (angle >= 0.0f) ? 1.0f : -1.0f;
        *newA = sign * rw::math::HALF_PI - *newA;
        *signcosA = 1.0f;
    }
    else if (absAngle > rw::math::HALF_PI && absAngle <= TRIG_THREE_QUARTER_PI)
    {
        *invertA = (angle >= 0.0f) ? 1.0f : -1.0f;
        *newA = -(sign * rw::math::HALF_PI - *newA);
        *signcosA = -1.0f;
    }
    else if (absAngle > TRIG_THREE_QUARTER_PI && absAngle <= rw::math::PI)
    {
        *newA = sign * rw::math::PI - *newA;
        *invertA = 0.0f;
        *signcosA = -1.0f;
    }
    else
    {
        *signcosA = 1.0f;
        *invertA = 0.0f;
    }
}

/**
  \brief TrigClampQUARTERPI over an array of angles.
  \param A         The angles.
  \param Num       How many.
  \param newA      The folded angles.
  \param signcosA  The cosine signs.
  \param invertA   The swap signs.
*/
// 0x837450C0
void TrigClampQUARTERPI_N(const float *A, int Num, float *newA, float *signcosA, float *invertA)
#line 135
{
    PROFILE_FUNCTION();
    for (int i = 0; i < Num; ++i)
        TrigClampQUARTERPI(A[i], &newA[i], &signcosA[i], &invertA[i]);
}

/**
  \brief Sines and cosines of two angles from a 7-term series.
  \param A  First angle, in radians (-2pi..2pi).
  \param B  Second angle, in radians (-2pi..2pi).
  \return   (sin A, cos A, sin B, cos B).
*/
// 0x83745150
rw::math::vpu::Vector4 AnimSinCos2Fast(float A, float B)
#line 147
{
    PROFILE_FUNCTION();

    XCORE_ASSERT_MSG(fabsf(A) < TRIG_TWO_PI && fabsf(B) < TRIG_TWO_PI, "AnimSinCos2: Alpha and Beta must be between -2PI and 2PI\n");

    float newA, newB, signCosA, signCosB, invertA, invertB;
    TrigClampQUARTERPI(A, &newA, &signCosA, &invertA);
    TrigClampQUARTERPI(B, &newB, &signCosB, &invertB);

    // Lanes (sin A, cos A, sin B, cos B): the sine series starts from the angle, the cosine
    // series from 1, and both go up by the square of the angle.
    __vector4 angles;
    angles.x = newA;
    angles.y = 1.0f;
    angles.z = newB;
    angles.w = 1.0f;
    __vector4 invert;
    invert.x = invertA;
    invert.y = invertA;
    invert.z = invertB;
    invert.w = invertB;
    __vector4 angleSq;
    angleSq.x = newA * newA;
    angleSq.y = newA * newA;
    angleSq.z = newB * newB;
    angleSq.w = newB * newB;
    __vector4 cosSign;
    cosSign.x = 1.0f;
    cosSign.y = signCosA;
    cosSign.z = 1.0f;
    cosSign.w = signCosB;

    const __vector4 *invFact = reinterpret_cast<const __vector4 *>(invfactorialvec);
    __vector4 term1 = __vmulfp(angles, angleSq);
    __vector4 term2 = __vmulfp(term1, angleSq);
    __vector4 sum01 = __vmaddfp(invFact[0], angles, __vmulfp(invFact[1], term1));
    __vector4 term3 = __vmulfp(term2, angleSq);
    __vector4 term4 = __vmulfp(term3, angleSq);
    __vector4 sum23 = __vmaddfp(invFact[2], term2, __vmulfp(invFact[3], term3));
    __vector4 term5 = __vmulfp(term4, angleSq);
    __vector4 sum0123 = __vaddfp(sum23, sum01);
    __vector4 sum45 = __vmaddfp(invFact[4], term4, __vmulfp(invFact[5], term5));
    __vector4 term6 = __vmulfp(term5, angleSq);
    __vector4 sum = __vaddfp(sum0123, __vmaddfp(invFact[6], term6, sum45));

    // A folded angle swaps its sine and cosine: (cos A, sin A, cos B, sin B), from the first four
    // terms only.
    __vector4 swapped = __vmrghw(__vmrghw(__vspltw(sum0123, 1), __vspltw(sum0123, 3)),
                                 __vmrghw(__vspltw(sum0123, 0), __vspltw(sum0123, 2)));
    __vector4 sinCos = __vsel(swapped, sum, __vcmpeqfp(invert, __vcfux(__vspltisw(0), 0)));
    // invert | 1.0f is 1.0f with the sign of invert.
    rw::math::vpu::Vector4 result;
    result.mV = __vmulfp(__vmulfp(sinCos, cosSign), __vor(invert, __vcfux(__vspltisw(1), 0)));

    MyVerifySinCos(A, B, result.GetX().GetFloat(), result.GetY().GetFloat(), result.GetZ().GetFloat(), result.GetW().GetFloat(), TRIG_FASTEST_EPSILON);
    return result;
}

/**
  \brief Sines and cosines of two angles from a 4-term series.
  \param A  First angle, in radians (-2pi..2pi).
  \param B  Second angle, in radians (-2pi..2pi).
  \return   (sin A, cos A, sin B, cos B).
*/
// 0x83745398
rw::math::vpu::Vector4 AnimSinCos2Fastest(float A, float B)
#line 310
{
    PROFILE_FUNCTION();

    XCORE_ASSERT_MSG(fabsf(A) < TRIG_TWO_PI && fabsf(B) < TRIG_TWO_PI, "AnimSinCos2: Alpha and Beta must be between -2PI and 2PI\n");

    float newA, newB, signCosA, signCosB, invertA, invertB;
    TrigClampQUARTERPI(A, &newA, &signCosA, &invertA);
    TrigClampQUARTERPI(B, &newB, &signCosB, &invertB);

    // Lanes (sin A, cos A, sin B, cos B), as in AnimSinCos2Fast.
    __vector4 angles;
    angles.x = newA;
    angles.y = 1.0f;
    angles.z = newB;
    angles.w = 1.0f;
    __vector4 invert;
    invert.x = invertA;
    invert.y = invertA;
    invert.z = invertB;
    invert.w = invertB;
    __vector4 angleSq;
    angleSq.x = newA * newA;
    angleSq.y = newA * newA;
    angleSq.z = newB * newB;
    angleSq.w = newB * newB;
    __vector4 cosSign;
    cosSign.x = 1.0f;
    cosSign.y = signCosA;
    cosSign.z = 1.0f;
    cosSign.w = signCosB;

    const __vector4 *invFact = reinterpret_cast<const __vector4 *>(invfactorialvec);
    __vector4 term1 = __vmulfp(angles, angleSq);
    __vector4 term2 = __vmulfp(term1, angleSq);
    __vector4 term3 = __vmulfp(term2, angleSq);
    __vector4 sum = __vaddfp(__vmaddfp(invFact[2], term2, __vmulfp(invFact[3], term3)),
                             __vmaddfp(invFact[0], angles, __vmulfp(invFact[1], term1)));

    // A folded angle swaps its sine and cosine: (cos A, sin A, cos B, sin B).
    __vector4 swapped = __vmrghw(__vmrghw(__vspltw(sum, 1), __vspltw(sum, 3)),
                                 __vmrghw(__vspltw(sum, 0), __vspltw(sum, 2)));
    __vector4 sinCos = __vsel(swapped, sum, __vcmpeqfp(invert, __vcfux(__vspltisw(0), 0)));
    rw::math::vpu::Vector4 result;
    result.mV = __vmulfp(__vmulfp(sinCos, cosSign), __vor(invert, __vcfux(__vspltisw(1), 0)));

    MyVerifySinCos(A, B, result.GetX().GetFloat(), result.GetY().GetFloat(), result.GetZ().GetFloat(), result.GetW().GetFloat(), TRIG_FASTEST_EPSILON);
    return result;
}

/**
  \brief Sines and cosines of arrays of angle pairs from a 4-term series, four at a time (the
         rest through AnimSinCos2Fastest).
  \param NumQuats  How many pairs (at most 200).
  \param A         First angles, in radians (-2pi..2pi).
  \param B         Second angles, in radians (-2pi..2pi).
  \param SinA      sin A of each pair (16-byte aligned, like the other outputs).
  \param CosA      cos A.
  \param SinB      sin B.
  \param CosB      cos B.
*/
// 0x837455D0
void AnimSinCosNFastest(unsigned int NumQuats, const float *A, const float *B, float *SinA, float *CosA, float *SinB, float *CosB)
#line 464
{
    PROFILE_FUNCTION();

#line 468
    XCORE_ASSERT_MSG(NumQuats < TRIG_MAX_ANGLES, "AnimSinCosNFastest: NumQUats exceeds Max Bones Per Skeleton\n");

    // The folded angles go to SinA/SinB and the cosine signs to CosA/CosB; the results replace
    // them.
    __declspec(align(16)) float invertA[TRIG_MAX_ANGLES];
    __declspec(align(16)) float invertB[TRIG_MAX_ANGLES];
    TrigClampQUARTERPI_N(A, NumQuats, SinA, CosA, invertA);
    TrigClampQUARTERPI_N(B, NumQuats, SinB, CosB, invertB);

    const __vector4 *angleA = reinterpret_cast<const __vector4 *>(SinA);
    const __vector4 *angleB = reinterpret_cast<const __vector4 *>(SinB);
    const __vector4 *cosSignA = reinterpret_cast<const __vector4 *>(CosA);
    const __vector4 *cosSignB = reinterpret_cast<const __vector4 *>(CosB);
    unsigned int numGroups = NumQuats >> 2;

    __dcbt(128, SinA);
    __dcbt(128, SinB);
    __dcbt(128, CosA);
    __dcbt(128, CosB);
    __dcbt(128, invertA);
    __dcbt(128, invertB);

    const __vector4 one = __vcuxwfp(__vspltisw(1), 0);
    const __vector4 zero = __vcuxwfp(__vspltisw(0), 0);
    const __vector4 *invFact = reinterpret_cast<const __vector4 *>(invfactorialvec4);

    unsigned int first = 0;
    for (unsigned int group = 0; group < numGroups; ++group)
    {
#line 528
        XCORE_ASSERT_MSG(fabsf(angleA->x) <= TRIG_TWO_PI, "AnimSinCosNFastest:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleA->y) <= TRIG_TWO_PI, "AnimSinCosNFastest:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleA->z) <= TRIG_TWO_PI, "AnimSinCosNFastest:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleA->w) <= TRIG_TWO_PI, "AnimSinCosNFastest:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleB->x) <= TRIG_TWO_PI, "AnimSinCosNFastest:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleB->y) <= TRIG_TWO_PI, "AnimSinCosNFastest:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleB->z) <= TRIG_TWO_PI, "AnimSinCosNFastest:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleB->w) <= TRIG_TWO_PI, "AnimSinCosNFastest:: angle exceeds -2PI..2PI\n");

        const __vector4 xA = *angleA;
        const __vector4 xB = *angleB;
        const __vector4 invA = *reinterpret_cast<const __vector4 *>(&invertA[first]);
        const __vector4 invB = *reinterpret_cast<const __vector4 *>(&invertB[first]);

        __vector4 x2A = __vmulfp(xA, xA);
        __vector4 x3A = __vmulfp(x2A, xA);
        __vector4 x4A = __vmulfp(x3A, xA);
        __vector4 x5A = __vmulfp(x4A, xA);
        __vector4 x6A = __vmulfp(x5A, xA);
        __vector4 x7A = __vmulfp(x6A, xA);
        __vector4 x2B = __vmulfp(xB, xB);
        __vector4 x3B = __vmulfp(x2B, xB);
        __vector4 x4B = __vmulfp(x3B, xB);
        __vector4 x5B = __vmulfp(x4B, xB);
        __vector4 x6B = __vmulfp(x5B, xB);
        __vector4 x7B = __vmulfp(x6B, xB);

        __vector4 sinA = __vaddfp(__vmaddfp(invFact[1], xA, __vmulfp(invFact[3], x3A)),
                                  __vmaddfp(invFact[5], x5A, __vmulfp(invFact[7], x7A)));
        __vector4 cosA = __vaddfp(__vmaddfp(invFact[0], one, __vmulfp(invFact[2], x2A)),
                                  __vmaddfp(invFact[4], x4A, __vmulfp(invFact[6], x6A)));
        __vector4 sinB = __vaddfp(__vmaddfp(invFact[1], xB, __vmulfp(invFact[3], x3B)),
                                  __vmaddfp(invFact[5], x5B, __vmulfp(invFact[7], x7B)));
        __vector4 cosB = __vaddfp(__vmaddfp(invFact[0], one, __vmulfp(invFact[2], x2B)),
                                  __vmaddfp(invFact[4], x4B, __vmulfp(invFact[6], x6B)));

        // Folded angles swap sine and cosine; invert | 1.0f is 1.0f with the sign of invert.
        __vector4 keepA = __vcmpeqfp(invA, zero);
        __vector4 keepB = __vcmpeqfp(invB, zero);
        __vector4 signA = __vor(invA, one);
        __vector4 signB = __vor(invB, one);
        *reinterpret_cast<__vector4 *>(SinA) = __vmulfp(__vsel(cosA, sinA, keepA), signA);
        *reinterpret_cast<__vector4 *>(SinB) = __vmulfp(__vsel(cosB, sinB, keepB), signB);
        *reinterpret_cast<__vector4 *>(CosA) = __vmulfp(__vmulfp(__vsel(sinA, cosA, keepA), *cosSignA), signA);
        *reinterpret_cast<__vector4 *>(CosB) = __vmulfp(__vmulfp(__vsel(sinB, cosB, keepB), *cosSignB), signB);

        for (int i = 0; i < 4; ++i)
            MyVerifySinCos(A[first + i], B[first + i], SinA[i], CosA[i], SinB[i], CosB[i], TRIG_FASTEST_EPSILON);

        ++angleA;
        ++angleB;
        ++cosSignA;
        ++cosSignB;
        SinA += 4;
        CosA += 4;
        SinB += 4;
        CosB += 4;
        first += 4;
        __dcbt(128, angleA);
        __dcbt(128, angleB);
    }

    for (unsigned int i = numGroups * 4; i < NumQuats; ++i)
    {
        rw::math::vpu::Vector4 result = AnimSinCos2Fastest(A[i], B[i]);
        *SinA++ = result.mV.x;
        *CosA++ = result.mV.y;
        *SinB++ = result.mV.z;
        *CosB++ = result.mV.w;
    }
}

/**
  \brief Sines and cosines of arrays of angle pairs from a 7-term series, four at a time (the
         rest through AnimSinCos2).
  \param NumQuats  How many pairs (at most 200).
  \param A         First angles, in radians (-2pi..2pi).
  \param B         Second angles, in radians (-2pi..2pi).
  \param SinA      sin A of each pair (16-byte aligned, like the other outputs).
  \param CosA      cos A.
  \param SinB      sin B.
  \param CosB      cos B.
*/
// 0x83745AF0
void AnimSinCosNFast(unsigned int NumQuats, const float *A, const float *B, float *SinA, float *CosA, float *SinB, float *CosB)
#line 674
{
    PROFILE_FUNCTION();

#line 680
    XCORE_ASSERT_MSG(NumQuats < TRIG_MAX_ANGLES, "AnimSinCosNFast: NumQuats exceeds Max Bones Per Skeleton\n");

    // The folded angles go to SinA/SinB and the cosine signs to CosA/CosB; the results replace
    // them.
    __declspec(align(16)) float invertA[TRIG_MAX_ANGLES];
    __declspec(align(16)) float invertB[TRIG_MAX_ANGLES];
    TrigClampQUARTERPI_N(A, NumQuats, SinA, CosA, invertA);
    TrigClampQUARTERPI_N(B, NumQuats, SinB, CosB, invertB);

    const __vector4 *angleA = reinterpret_cast<const __vector4 *>(SinA);
    const __vector4 *angleB = reinterpret_cast<const __vector4 *>(SinB);
    const __vector4 *cosSignA = reinterpret_cast<const __vector4 *>(CosA);
    const __vector4 *cosSignB = reinterpret_cast<const __vector4 *>(CosB);
    unsigned int numGroups = NumQuats >> 2;

    __dcbt(128, SinA);
    __dcbt(128, SinB);
    __dcbt(128, CosA);
    __dcbt(128, CosB);
    __dcbt(128, invertA);
    __dcbt(128, invertB);

    const __vector4 one = __vcuxwfp(__vspltisw(1), 0);
    const __vector4 zero = __vcuxwfp(__vspltisw(0), 0);
    const __vector4 *invFact = reinterpret_cast<const __vector4 *>(invfactorialvec4);

    unsigned int first = 0;
    for (unsigned int group = 0; group < numGroups; ++group)
    {
#line 741
        XCORE_ASSERT_MSG(fabsf(angleA->x) <= TRIG_TWO_PI, "AnimSinCosNFast:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleA->y) <= TRIG_TWO_PI, "AnimSinCosNFast:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleA->z) <= TRIG_TWO_PI, "AnimSinCosNFast:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleA->w) <= TRIG_TWO_PI, "AnimSinCosNFast:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleB->x) <= TRIG_TWO_PI, "AnimSinCosNFast:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleB->y) <= TRIG_TWO_PI, "AnimSinCosNFast:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleB->z) <= TRIG_TWO_PI, "AnimSinCosNFast:: angle exceeds -2PI..2PI\n");
        XCORE_ASSERT_MSG(fabsf(angleB->w) <= TRIG_TWO_PI, "AnimSinCosNFast:: angle exceeds -2PI..2PI\n");

        const __vector4 xA = *angleA;
        const __vector4 xB = *angleB;
        const __vector4 invA = *reinterpret_cast<const __vector4 *>(&invertA[first]);
        const __vector4 invB = *reinterpret_cast<const __vector4 *>(&invertB[first]);

        __vector4 x2A = __vmulfp(xA, xA);
        __vector4 x3A = __vmulfp(x2A, xA);
        __vector4 x4A = __vmulfp(x3A, xA);
        __vector4 x5A = __vmulfp(x4A, xA);
        __vector4 x6A = __vmulfp(x5A, xA);
        __vector4 x7A = __vmulfp(x6A, xA);
        __vector4 x8A = __vmulfp(x7A, xA);
        __vector4 x9A = __vmulfp(x8A, xA);
        __vector4 x10A = __vmulfp(x9A, xA);
        __vector4 x11A = __vmulfp(x10A, xA);
        __vector4 x12A = __vmulfp(x11A, xA);
        __vector4 x13A = __vmulfp(x12A, xA);
        __vector4 x2B = __vmulfp(xB, xB);
        __vector4 x3B = __vmulfp(x2B, xB);
        __vector4 x4B = __vmulfp(x3B, xB);
        __vector4 x5B = __vmulfp(x4B, xB);
        __vector4 x6B = __vmulfp(x5B, xB);
        __vector4 x7B = __vmulfp(x6B, xB);
        __vector4 x8B = __vmulfp(x7B, xB);
        __vector4 x9B = __vmulfp(x8B, xB);
        __vector4 x10B = __vmulfp(x9B, xB);
        __vector4 x11B = __vmulfp(x10B, xB);
        __vector4 x12B = __vmulfp(x11B, xB);
        __vector4 x13B = __vmulfp(x12B, xB);

        __vector4 sinA = __vaddfp(__vaddfp(__vmaddfp(invFact[1], xA, __vmulfp(invFact[3], x3A)),
                                           __vmaddfp(invFact[5], x5A, __vmulfp(invFact[7], x7A))),
                                  __vaddfp(__vmaddfp(invFact[9], x9A, __vmulfp(invFact[11], x11A)),
                                           __vmulfp(invFact[13], x13A)));
        __vector4 cosA = __vaddfp(__vaddfp(__vmaddfp(invFact[0], one, __vmulfp(invFact[2], x2A)),
                                           __vmaddfp(invFact[4], x4A, __vmulfp(invFact[6], x6A))),
                                  __vaddfp(__vmaddfp(invFact[8], x8A, __vmulfp(invFact[10], x10A)),
                                           __vmulfp(invFact[12], x12A)));
        __vector4 sinB = __vaddfp(__vaddfp(__vmaddfp(invFact[1], xB, __vmulfp(invFact[3], x3B)),
                                           __vmaddfp(invFact[5], x5B, __vmulfp(invFact[7], x7B))),
                                  __vaddfp(__vmaddfp(invFact[9], x9B, __vmulfp(invFact[11], x11B)),
                                           __vmulfp(invFact[13], x13B)));
        __vector4 cosB = __vaddfp(__vaddfp(__vmaddfp(invFact[0], one, __vmulfp(invFact[2], x2B)),
                                           __vmaddfp(invFact[4], x4B, __vmulfp(invFact[6], x6B))),
                                  __vaddfp(__vmaddfp(invFact[8], x8B, __vmulfp(invFact[10], x10B)),
                                           __vmulfp(invFact[12], x12B)));

        // Folded angles swap sine and cosine; invert | 1.0f is 1.0f with the sign of invert.
        __vector4 keepA = __vcmpeqfp(invA, zero);
        __vector4 keepB = __vcmpeqfp(invB, zero);
        __vector4 signA = __vor(invA, one);
        __vector4 signB = __vor(invB, one);
        *reinterpret_cast<__vector4 *>(SinA) = __vmulfp(__vsel(cosA, sinA, keepA), signA);
        *reinterpret_cast<__vector4 *>(SinB) = __vmulfp(__vsel(cosB, sinB, keepB), signB);
        *reinterpret_cast<__vector4 *>(CosA) = __vmulfp(__vmulfp(__vsel(sinA, cosA, keepA), *cosSignA), signA);
        *reinterpret_cast<__vector4 *>(CosB) = __vmulfp(__vmulfp(__vsel(sinB, cosB, keepB), *cosSignB), signB);

        for (int i = 0; i < 4; ++i)
            MyVerifySinCos(A[first + i], B[first + i], SinA[i], CosA[i], SinB[i], CosB[i], TRIG_FAST_EPSILON);

        ++angleA;
        ++angleB;
        ++cosSignA;
        ++cosSignB;
        SinA += 4;
        CosA += 4;
        SinB += 4;
        CosB += 4;
        first += 4;
        __dcbt(128, angleA);
        __dcbt(128, angleB);
    }

    for (unsigned int i = numGroups * 4; i < NumQuats; ++i)
    {
        rw::math::vpu::Vector4 result = AnimSinCos2(A[i], B[i]);
        *SinA++ = result.mV.x;
        *CosA++ = result.mV.y;
        *SinB++ = result.mV.z;
        *CosB++ = result.mV.w;
    }
}

/**
  \brief Sines and cosines of four angle pairs from a 7-term series.

  As the binary computes it, the x^9, x^11 and x^13 sine terms are one vector shared by both
  results: the x^9 and x^11 terms of A with the x^13 term of B.

  \param A     First angles, in radians (-2pi..2pi).
  \param B     Second angles, in radians (-2pi..2pi).
  \param SinA  sin A of each pair (16-byte aligned, like the other outputs).
  \param CosA  cos A.
  \param SinB  sin B.
  \param CosB  cos B.
*/
// 0x837460B8
void AnimSinCos4Fast(const float *A, const float *B, float *SinA, float *CosA, float *SinB, float *CosB)
#line 916
{
    PROFILE_FUNCTION();

#line 921
    XCORE_ASSERT_MSG(fabsf(A[0]) < TRIG_TWO_PI && fabsf(B[0]) < TRIG_TWO_PI, "AnimSinCos4Fast: Alpha and Beta must be between -2PI and 2PI\n");
    XCORE_ASSERT_MSG(fabsf(A[1]) < TRIG_TWO_PI && fabsf(B[1]) < TRIG_TWO_PI, "AnimSinCos4Fast: Alpha and Beta must be between -2PI and 2PI\n");
    XCORE_ASSERT_MSG(fabsf(A[2]) < TRIG_TWO_PI && fabsf(B[2]) < TRIG_TWO_PI, "AnimSinCos4Fast: Alpha and Beta must be between -2PI and 2PI\n");
    XCORE_ASSERT_MSG(fabsf(A[3]) < TRIG_TWO_PI && fabsf(B[3]) < TRIG_TWO_PI, "AnimSinCos4Fast: Alpha and Beta must be between -2PI and 2PI\n");

    __declspec(align(16)) float newA[4];
    __declspec(align(16)) float newB[4];
    __declspec(align(16)) float invertA[4];
    __declspec(align(16)) float invertB[4];
    __declspec(align(16)) float signCosA[4];
    __declspec(align(16)) float signCosB[4];
    TrigClampQUARTERPI_N(A, 4, newA, signCosA, invertA);
    TrigClampQUARTERPI_N(B, 4, newB, signCosB, invertB);

    const __vector4 one = __vcfux(__vspltisw(1), 0);
    const __vector4 zero = __vcfux(__vspltisw(0), 0);
    const __vector4 *invFact = reinterpret_cast<const __vector4 *>(invfactorialvec4);
    const __vector4 xA = *reinterpret_cast<const __vector4 *>(newA);
    const __vector4 xB = *reinterpret_cast<const __vector4 *>(newB);

    __vector4 x2A = __vmulfp(xA, xA);
    __vector4 x3A = __vmulfp(x2A, xA);
    __vector4 x4A = __vmulfp(x3A, xA);
    __vector4 x5A = __vmulfp(x4A, xA);
    __vector4 x6A = __vmulfp(x5A, xA);
    __vector4 x7A = __vmulfp(x6A, xA);
    __vector4 x8A = __vmulfp(x7A, xA);
    __vector4 x9A = __vmulfp(x8A, xA);
    __vector4 x10A = __vmulfp(x9A, xA);
    __vector4 x11A = __vmulfp(x10A, xA);
    __vector4 x12A = __vmulfp(x11A, xA);
    __vector4 x2B = __vmulfp(xB, xB);
    __vector4 x3B = __vmulfp(x2B, xB);
    __vector4 x4B = __vmulfp(x3B, xB);
    __vector4 x5B = __vmulfp(x4B, xB);
    __vector4 x6B = __vmulfp(x5B, xB);
    __vector4 x7B = __vmulfp(x6B, xB);
    __vector4 x8B = __vmulfp(x7B, xB);
    __vector4 x9B = __vmulfp(x8B, xB);
    __vector4 x10B = __vmulfp(x9B, xB);
    __vector4 x11B = __vmulfp(x10B, xB);
    __vector4 x12B = __vmulfp(x11B, xB);
    __vector4 x13B = __vmulfp(x12B, xB);

    __vector4 sinHigh = __vmaddfp(invFact[13], x13B, __vmaddfp(invFact[9], x9A, __vmulfp(invFact[11], x11A)));
    __vector4 sinA = __vaddfp(__vaddfp(__vmaddfp(invFact[1], xA, __vmulfp(invFact[3], x3A)),
                                       __vmaddfp(invFact[5], x5A, __vmulfp(invFact[7], x7A))),
                              sinHigh);
    __vector4 sinB = __vaddfp(__vaddfp(__vmaddfp(invFact[1], xB, __vmulfp(invFact[3], x3B)),
                                       __vmaddfp(invFact[5], x5B, __vmulfp(invFact[7], x7B))),
                              sinHigh);
    __vector4 cosA = __vaddfp(__vaddfp(__vmaddfp(invFact[0], one, __vmulfp(invFact[2], x2A)),
                                       __vmaddfp(invFact[4], x4A, __vmulfp(invFact[6], x6A))),
                              __vmaddfp(invFact[12], x12A, __vmaddfp(invFact[8], x8A, __vmulfp(invFact[10], x10A))));
    __vector4 cosB = __vaddfp(__vaddfp(__vmaddfp(invFact[0], one, __vmulfp(invFact[2], x2B)),
                                       __vmaddfp(invFact[4], x4B, __vmulfp(invFact[6], x6B))),
                              __vmaddfp(invFact[12], x12B, __vmaddfp(invFact[8], x8B, __vmulfp(invFact[10], x10B))));

    // Folded angles swap sine and cosine; invert | 1.0f is 1.0f with the sign of invert.
    const __vector4 invA = *reinterpret_cast<const __vector4 *>(invertA);
    const __vector4 invB = *reinterpret_cast<const __vector4 *>(invertB);
    __vector4 keepA = __vcmpeqfp(invA, zero);
    __vector4 keepB = __vcmpeqfp(invB, zero);
    __vector4 signA = __vor(invA, one);
    __vector4 signB = __vor(invB, one);
    *reinterpret_cast<__vector4 *>(SinA) = __vmulfp(__vsel(cosA, sinA, keepA), signA);
    *reinterpret_cast<__vector4 *>(SinB) = __vmulfp(__vsel(cosB, sinB, keepB), signB);
    *reinterpret_cast<__vector4 *>(CosA) = __vmulfp(__vmulfp(__vsel(sinA, cosA, keepA), *reinterpret_cast<const __vector4 *>(signCosA)), signA);
    *reinterpret_cast<__vector4 *>(CosB) = __vmulfp(__vmulfp(__vsel(sinB, cosB, keepB), *reinterpret_cast<const __vector4 *>(signCosB)), signB);

    for (int i = 0; i < 4; ++i)
        MyVerifySinCos(A[i], B[i], SinA[i], CosA[i], SinB[i], CosB[i], TRIG_FASTEST_EPSILON);
}

/**
  \brief Sines and cosines of four angle pairs from a 4-term series.
  \param A     First angles, in radians (-2pi..2pi).
  \param B     Second angles, in radians (-2pi..2pi).
  \param SinA  sin A of each pair (16-byte aligned, like the other outputs).
  \param CosA  cos A.
  \param SinB  sin B.
  \param CosB  cos B.
*/
// 0x83746488
void AnimSinCos4Fastest(const float *A, const float *B, float *SinA, float *CosA, float *SinB, float *CosB)
#line 1084
{
    PROFILE_FUNCTION();

#line 1089
    XCORE_ASSERT_MSG(fabsf(A[0]) < TRIG_TWO_PI && fabsf(B[0]) < TRIG_TWO_PI, "AnimSinCos4Fastest:: Alpha and Beta must be between -2PI and 2PI\n");
    XCORE_ASSERT_MSG(fabsf(A[1]) < TRIG_TWO_PI && fabsf(B[1]) < TRIG_TWO_PI, "AnimSinCos4Fastest:: Alpha and Beta must be between -2PI and 2PI\n");
    XCORE_ASSERT_MSG(fabsf(A[2]) < TRIG_TWO_PI && fabsf(B[2]) < TRIG_TWO_PI, "AnimSinCos4Fastest:: Alpha and Beta must be between -2PI and 2PI\n");
    XCORE_ASSERT_MSG(fabsf(A[3]) < TRIG_TWO_PI && fabsf(B[3]) < TRIG_TWO_PI, "AnimSinCos4Fastest:: Alpha and Beta must be between -2PI and 2PI\n");

    __declspec(align(16)) float newA[4];
    __declspec(align(16)) float newB[4];
    __declspec(align(16)) float invertA[4];
    __declspec(align(16)) float invertB[4];
    __declspec(align(16)) float signCosA[4];
    __declspec(align(16)) float signCosB[4];
    TrigClampQUARTERPI_N(A, 4, newA, signCosA, invertA);
    TrigClampQUARTERPI_N(B, 4, newB, signCosB, invertB);

    const __vector4 one = __vcfux(__vspltisw(1), 0);
    const __vector4 zero = __vcfux(__vspltisw(0), 0);
    const __vector4 *invFact = reinterpret_cast<const __vector4 *>(invfactorialvec4);
    const __vector4 xA = *reinterpret_cast<const __vector4 *>(newA);
    const __vector4 xB = *reinterpret_cast<const __vector4 *>(newB);

    __vector4 x2A = __vmulfp(xA, xA);
    __vector4 x3A = __vmulfp(x2A, xA);
    __vector4 x4A = __vmulfp(x3A, xA);
    __vector4 x5A = __vmulfp(x4A, xA);
    __vector4 x6A = __vmulfp(x5A, xA);
    __vector4 x7A = __vmulfp(x6A, xA);
    __vector4 x2B = __vmulfp(xB, xB);
    __vector4 x3B = __vmulfp(x2B, xB);
    __vector4 x4B = __vmulfp(x3B, xB);
    __vector4 x5B = __vmulfp(x4B, xB);
    __vector4 x6B = __vmulfp(x5B, xB);
    __vector4 x7B = __vmulfp(x6B, xB);

    __vector4 sinA = __vaddfp(__vmaddfp(invFact[1], xA, __vmulfp(invFact[3], x3A)),
                              __vmaddfp(invFact[5], x5A, __vmulfp(invFact[7], x7A)));
    __vector4 cosA = __vaddfp(__vmaddfp(invFact[0], one, __vmulfp(invFact[2], x2A)),
                              __vmaddfp(invFact[4], x4A, __vmulfp(invFact[6], x6A)));
    __vector4 sinB = __vaddfp(__vmaddfp(invFact[1], xB, __vmulfp(invFact[3], x3B)),
                              __vmaddfp(invFact[5], x5B, __vmulfp(invFact[7], x7B)));
    __vector4 cosB = __vaddfp(__vmaddfp(invFact[0], one, __vmulfp(invFact[2], x2B)),
                              __vmaddfp(invFact[4], x4B, __vmulfp(invFact[6], x6B)));

    // Folded angles swap sine and cosine; invert | 1.0f is 1.0f with the sign of invert.
    const __vector4 invA = *reinterpret_cast<const __vector4 *>(invertA);
    const __vector4 invB = *reinterpret_cast<const __vector4 *>(invertB);
    __vector4 keepA = __vcmpeqfp(invA, zero);
    __vector4 keepB = __vcmpeqfp(invB, zero);
    __vector4 signA = __vor(invA, one);
    __vector4 signB = __vor(invB, one);
    *reinterpret_cast<__vector4 *>(SinA) = __vmulfp(__vsel(cosA, sinA, keepA), signA);
    *reinterpret_cast<__vector4 *>(SinB) = __vmulfp(__vsel(cosB, sinB, keepB), signB);
    *reinterpret_cast<__vector4 *>(CosA) = __vmulfp(__vmulfp(__vsel(sinA, cosA, keepA), *reinterpret_cast<const __vector4 *>(signCosA)), signA);
    *reinterpret_cast<__vector4 *>(CosB) = __vmulfp(__vmulfp(__vsel(sinB, cosB, keepB), *reinterpret_cast<const __vector4 *>(signCosB)), signB);

    for (int i = 0; i < 4; ++i)
        MyVerifySinCos(A[i], B[i], SinA[i], CosA[i], SinB[i], CosB[i], TRIG_FASTEST_EPSILON);
}

} // namespace Math
