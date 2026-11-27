// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The packed-animation decoders: Scalar_ExtractPackedN (rwmath), Vector_ExtractPackedN (VMX, four
/// bones at a time) and Test_ExtractPackedN (both, compared), chosen by kFetchVectorized.

#include "extractpacked.h"

#include "anim/animtree/settableatt.h"
#include "anim/shared/animationpart.h"
#include "anim/shared/quatcompress.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "EASTL/fixed_map.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "animcmd/animcommandsystem.h"
#include "animcmd/vectorutilities.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include <string.h>
#include <xtl.h>

namespace Anim {
namespace AnimCmd {

// Its values kFetchScalar/kFetchVector/kFetchTest are in extractpacked.h; animsys.cpp, ahead of this
// file in anim_lib, declares it extern (MSVC then gives the object this definition's internal linkage).
static cVarEnumRef kFetchVectorized("Animation", "kFetchVectorized", "Fetch impl", 1, "scalar,vector,test", NULL);

/**
  \brief Splits an affine matrix into scale (the axis lengths), rotation and translation (a copy
         of FetchSys's rwMatrixToSQT).
  \param mat  The matrix.
  \param sqt  Receives the scale, rotation and translation.
*/
// 0x82848100 (#line: the assert reports line 36, as in the binary)
void rwMatrixToSQT2(const rw::math::vpu::Matrix44Affine &mat, Anim::SQTData &sqt)
{
    rw::math::vpu::Matrix44Affine localmat(mat);

    // Only the x axis is checked before the axes are divided by their lengths.
    const rw::math::vpu::Vector3 xAxis = mat.XAxis();
    const float scaleX = rw::math::vpu::Magnitude(xAxis);
#line 36
    XCORE_ASSERT_MSG(scaleX != 0.0f, "AnimCommandSystem::rwMatrixToSQT - Division by 0");
    sqt.mScale.SetX(scaleX);
    localmat.XAxis() = xAxis / scaleX;

    const rw::math::vpu::Vector3 yAxis = mat.YAxis();
    const float scaleY = rw::math::vpu::Magnitude(yAxis);
    sqt.mScale.SetY(scaleY);
    localmat.YAxis() = yAxis / scaleY;

    const rw::math::vpu::Vector3 zAxis = mat.ZAxis();
    const float scaleZ = rw::math::vpu::Magnitude(zAxis);
    sqt.mScale.SetZ(scaleZ);
    localmat.ZAxis() = zAxis / scaleZ;

    sqt.mQuat = rw::math::vpu::QuaternionFromMatrix44Affine(localmat, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    sqt.mTrans = localmat.Pos();
}

/**
  \brief Applies the trajectory delta of an extraction to the decoded trajectory bone: the bone is
         moved by deltaT (in its own frame) and rotated by deltaQ, then expressed relative to the
         trajectory bone of the previous frames.
  \param trajBone       The decoded trajectory bone (the first bone of the output).
  \param channelAnim    Whether the animation has channels (the translation's w is then set to
                        channelCoef).
  \param channelCoef    The first channel coefficient of the part.
  \param prevTrajQuat   The trajectory bone's rotation at the previous frames.
  \param prevTrajTrans  The trajectory bone's translation at the previous frames.
  \param deltaQ         The rotation to apply.
  \param deltaT         The translation to apply.
*/
// 0x82848520
void TrajectoryCalculation(Anim::SQTData *trajBone, bool channelAnim, float channelCoef, const rw::math::vpu::Quaternion &prevTrajQuat, const rw::math::vpu::Vector3 &prevTrajTrans, const rw::math::vpu::Quaternion &deltaQ, const rw::math::vpu::Vector3 &deltaT)
{
    using namespace rw::math::vpu;

    const Quaternion invPrevTrajQuat = Conj(prevTrajQuat);

    trajBone->mTrans = TransformVector(TransformVector(deltaT, trajBone->mQuat) + trajBone->mTrans - prevTrajTrans, invPrevTrajQuat);
    trajBone->mQuat = deltaQ * trajBone->mQuat * invPrevTrajQuat;

    if (channelAnim)
    {
        trajBone->mTrans.SetComponent(3, channelCoef);
    }
}

/**
  \brief Normalized linear interpolation of four quaternions at once, held as four vectors of x,
         y, z and w, along the shorter arc.
  \param t               The interpolation parameter, per quaternion.
  \param zero            0.0f in each element.
  \param one             1.0f in each element.
  \param half            0.5f in each element.
  \param vRotCorrection  The factor q1 would be multiplied by (see below).
  \param q0x             x of the first quaternions (q0y, q0z and q0w likewise).
  \param q1x             x of the second quaternions (q1y, q1z and q1w likewise).
  \param rx              Receives x of the results (ry, rz and rw likewise).
*/
// 0x8283FD48
void vec_nlerp(__vector4 t, __vector4 zero, __vector4 one, __vector4 half, __vector4 vRotCorrection, __vector4 q0x, __vector4 q0y, __vector4 q0z, __vector4 q0w, __vector4 q1x, __vector4 q1y, __vector4 q1z, __vector4 q1w, __vector4 &rx, __vector4 &ry, __vector4 &rz, __vector4 &rw)
{
    const __vector4 minusT = __vsubfp(zero, t);
    const __vector4 dot = __vmaddfp(q0x, q1x, __vmaddfp(q0y, q1y, __vmaddfp(q0z, q1z, __vmulfp(q0w, q1w))));

    // As in Scalar_ExtractPackedN, the correction is chosen by the squared length of q0's vector
    // part, which is never negative: it is always one (shipped so).
    const __vector4 q0LengthSq = __vmaddfp(q0x, q0x, __vmaddfp(q0y, q0y, __vmulfp(q0z, q0z)));
    const __vector4 correction = __vsel(vRotCorrection, one, __vcmpgefp(q0LengthSq, zero));
    const __vector4 sameHemisphere = __vcmpgtfp(dot, zero);

    // q0 + t * (q1 - q0), or q0 + t * (-q1 - q0) when q1 is on the other hemisphere.
    const __vector4 x = __vsel(__vmaddfp(__vmaddfp(correction, q1x, q0x), minusT, q0x), __vmaddfp(__vnmsubfp(correction, q1x, q0x), minusT, q0x), sameHemisphere);
    const __vector4 y = __vsel(__vmaddfp(__vmaddfp(correction, q1y, q0y), minusT, q0y), __vmaddfp(__vnmsubfp(correction, q1y, q0y), minusT, q0y), sameHemisphere);
    const __vector4 z = __vsel(__vmaddfp(__vmaddfp(correction, q1z, q0z), minusT, q0z), __vmaddfp(__vnmsubfp(correction, q1z, q0z), minusT, q0z), sameHemisphere);
    const __vector4 w = __vsel(__vmaddfp(__vmaddfp(correction, q1w, q0w), minusT, q0w), __vmaddfp(__vnmsubfp(correction, q1w, q0w), minusT, q0w), sameHemisphere);

    const __vector4 invLength = vec_recip_sqrt(__vmaddfp(x, x, __vmaddfp(y, y, __vmaddfp(z, z, __vmulfp(w, w)))), zero, one, half);
    rx = __vmulfp(x, invLength);
    ry = __vmulfp(y, invLength);
    rz = __vmulfp(z, invLength);
    rw = __vmulfp(w, invLength);
}

/**
  \brief Reduces four angles for the sine and cosine series: wraps them into [-PI, PI], then maps
         the angle to [-PI/4, PI/4] by its octant.
  \param A            The angles.
  \param vPi          PI in each element.
  \param vPosFactors  (1/4, 1/2, 3/4, 2), the multiples of PI the octants and the wrap use.
  \param vNegFactors  (-1/2, -1, -2, 1).
  \param signcosA     Receives the sign of the cosine (-1 beyond PI/2, else 1).
  \param invertA      Receives 0 where the series give sin and cos as they are, else the sign of
                      the angle (between PI/4 and 3PI/4 the sine and cosine series swap).
  \param result       Receives the reduced angle.
*/
// 0x8283FE48
void vec_trigclamp(__vector4 A, __vector4 vPi, __vector4 vPosFactors, __vector4 vNegFactors, __vector4 &signcosA, __vector4 &invertA, __vector4 &result)
{
    const __vector4 zero = __vspltisw(0);
    const __vector4 negPiFactors = __vmulfp(vNegFactors, vPi);  // (-PI/2, -PI, -2PI, PI)
    const __vector4 posPiFactors = __vmulfp(vPosFactors, vPi);  // (PI/4, PI/2, 3PI/4, 2PI)
    const __vector4 one = __vspltw(vNegFactors, 3);
    const __vector4 minusOne = __vspltw(vNegFactors, 1);
    const __vector4 quarterPi = __vspltw(posPiFactors, 0);
    const __vector4 halfPi = __vspltw(posPiFactors, 1);
    const __vector4 threeQuarterPi = __vspltw(posPiFactors, 2);

    // Into [-PI, PI]: 2PI added below -PI, taken off above PI.
    __vector4 wrap = __vsel(zero, __vspltw(posPiFactors, 3), __vcmpgtfp(__vspltw(negPiFactors, 1), A));
    wrap = __vsel(wrap, __vspltw(negPiFactors, 2), __vcmpgtfp(A, vPi));
    const __vector4 angle = __vaddfp(A, wrap);

    const __vector4 sign = __vsel(minusOne, one, __vcmpgtfp(angle, zero));
    const __vector4 absAngle = __vmulfp(angle, sign);
    const __vector4 beyondThreeQuarterPi = __vcmpgtfp(absAngle, threeQuarterPi);
    const __vector4 beyondHalfPi = __vcmpgtfp(absAngle, halfPi);
    const __vector4 beyondQuarterPi = __vcmpgtfp(absAngle, quarterPi);
    const __vector4 thirdOctant = __vandc(beyondHalfPi, beyondThreeQuarterPi);
    const __vector4 secondOctant = __vandc(beyondQuarterPi, beyondHalfPi);

    invertA = __vsel(__vsel(__vsel(zero, zero, beyondThreeQuarterPi), sign, thirdOctant), sign, secondOctant);
    signcosA = __vsel(__vsel(__vsel(one, minusOne, beyondThreeQuarterPi), minusOne, thirdOctant), one, secondOctant);

    // Beyond 3PI/4: PI - |A|; third octant: |A| - PI/2; second octant: PI/2 - |A| (signed).
    result = __vsel(__vsel(__vsel(angle, __vsubfp(__vmulfp(sign, vPi), angle), beyondThreeQuarterPi),
                           __vnmsubfp(sign, halfPi, angle), thirdOctant),
                    __vsubfp(__vmulfp(sign, halfPi), angle), secondOctant);
}

/**
  \brief The sines and cosines of four angles: the angles reduced by vec_trigclamp, then Taylor
         series up to the 13th power.
  \param A            The angles.
  \param vPosFactors  (1/4, 1/2, 3/4, 2) (see vec_trigclamp).
  \param vNegFactors  (-1/2, -1, -2, 1).
  \param vfac3to6     The series coefficients -1/3!, 1/4!, 1/5!, -1/6!.
  \param vfac7to10    -1/7!, 1/8!, 1/9!, -1/10!.
  \param vfac11to13   -1/11!, 1/12!, 1/13!, and PI.
  \param sinA         Receives the sines.
  \param cosA         Receives the cosines.
*/
// 0x8283FF30
void vec_sincos(__vector4 A, __vector4 vPosFactors, __vector4 vNegFactors, __vector4 vfac3to6, __vector4 vfac7to10, __vector4 vfac11to13, __vector4 &sinA, __vector4 &cosA)
{
    const __vector4 zero = __vspltisw(0);
    const __vector4 one = __vspltw(vNegFactors, 3);

    __vector4 signcosA;
    __vector4 invertA;
    __vector4 a;
    vec_trigclamp(A, __vspltw(vfac11to13, 3), vPosFactors, vNegFactors, signcosA, invertA, a);

    const __vector4 a2 = __vmulfp(a, a);
    const __vector4 a3 = __vmulfp(a2, a);
    const __vector4 a4 = __vmulfp(a3, a);
    const __vector4 a5 = __vmulfp(a4, a);
    const __vector4 a6 = __vmulfp(a5, a);
    const __vector4 a7 = __vmulfp(a6, a);
    const __vector4 a8 = __vmulfp(a7, a);
    const __vector4 a9 = __vmulfp(a8, a);
    const __vector4 a10 = __vmulfp(a9, a);
    const __vector4 a11 = __vmulfp(a10, a);
    const __vector4 a12 = __vmulfp(a11, a);
    const __vector4 a13 = __vmulfp(a12, a);

    // 1 - a^2/2! + a^4/4! - ... + a^12/12!
    const __vector4 cosSeries = __vaddfp(__vaddfp(__vmaddfp(one, one, __vmulfp(__vspltw(vNegFactors, 0), a2)),
                                                  __vmaddfp(__vspltw(vfac3to6, 1), a4, __vmulfp(__vspltw(vfac3to6, 3), a6))),
                                         __vmaddfp(__vspltw(vfac11to13, 1), a12, __vmaddfp(__vspltw(vfac7to10, 1), a8, __vmulfp(__vspltw(vfac7to10, 3), a10))));
    // a - a^3/3! + a^5/5! - ... + a^13/13!
    const __vector4 sinSeries = __vaddfp(__vaddfp(__vmaddfp(one, a, __vmulfp(__vspltw(vfac3to6, 0), a3)),
                                                  __vmaddfp(__vspltw(vfac3to6, 2), a5, __vmulfp(__vspltw(vfac7to10, 0), a7))),
                                         __vmaddfp(__vspltw(vfac11to13, 2), a13, __vmaddfp(__vspltw(vfac7to10, 2), a9, __vmulfp(__vspltw(vfac11to13, 0), a11))));

    // Where the octant swapped the series, the angle's sign goes onto both results (or-ing the
    // bits of 1.0f into invertA gives 1.0f or its sign).
    const __vector4 notInverted = __vcmpeqfp(invertA, zero);
    const __vector4 inversionSign = __vor(invertA, one);
    sinA = __vmulfp(__vsel(cosSeries, sinSeries, notInverted), inversionSign);
    cosA = __vmulfp(__vmulfp(__vsel(sinSeries, cosSeries, notInverted), signcosA), inversionSign);
}

/**
  \brief Unpacks four quaternions QuatCompress packed into 32 bits each (yaw in bits 21-31, pitch
         in bits 11-20, the length of x, y and z in bits 0-10), as vectors of x, y, z and w.
  \param pq                         The four packed quaternions.
  \param twoPow10minus1             1023 in each element (integers).
  \param twoPow11minus1             2047 in each element (integers).
  \param invTwoPow11minus1          1/2047.
  \param invTwoPow10minus1TimesPi   PI/1023.
  \param invTwoPow11minus1Times2Pi  2PI/2047.
  \param vPosFactors                The constants of vec_sincos (vfac3to6, vfac7to10, vfac11to13
                                    likewise).
  \param qx                         Receives x of the quaternions (qy, qz and qw likewise).
*/
// 0x82840110
void vec_unpack4quat32(__vector4 pq, __vector4 twoPow10minus1, __vector4 twoPow11minus1, __vector4 invTwoPow11minus1, __vector4 invTwoPow10minus1TimesPi, __vector4 invTwoPow11minus1Times2Pi, __vector4 vPosFactors, __vector4 vNegFactors, __vector4 vfac3to6, __vector4 vfac7to10, __vector4 vfac11to13, __vector4 &qx, __vector4 &qy, __vector4 &qz, __vector4 &qw)
{
    const __vector4 zero = __vspltisw(0);
    const __vector4 one = __vspltw(vNegFactors, 3);
    const __vector4 half = __vspltw(vPosFactors, 1);
    const __vector4 vPi = __vspltw(vfac11to13, 3);

    // A byte rotation of the whole quadword plus a bit shift brings each word's field down to the
    // low bits of the word (the bits shifted in from the neighbour word are masked off).
    const __vector4 lengthBits = __vand(twoPow11minus1, pq);
    const __vector4 yawBits = __vand(twoPow11minus1, __vsr(__vsldoi(pq, pq, 14), __vspltisb(5)));
    const __vector4 length = __vmulfp(__vcfux(lengthBits, 0), invTwoPow11minus1);
    const __vector4 yaw = __vmaddfp(__vcfux(yawBits, 0), invTwoPow11minus1Times2Pi, __vmulfp(vPi, __vspltw(vNegFactors, 1)));
    __vector4 sinYaw;
    __vector4 cosYaw;
    vec_sincos(yaw, vPosFactors, vNegFactors, vfac3to6, vfac7to10, vfac11to13, sinYaw, cosYaw);

    const __vector4 pitchBits = __vand(twoPow10minus1, __vsr(__vsldoi(pq, pq, 15), __vspltisb(3)));
    const __vector4 pitch = __vmaddfp(__vcfux(pitchBits, 0), invTwoPow10minus1TimesPi, __vmulfp(vPi, __vspltw(vNegFactors, 0)));
    __vector4 sinPitch;
    __vector4 cosPitch;
    vec_sincos(pitch, vPosFactors, vNegFactors, vfac3to6, vfac7to10, vfac11to13, sinPitch, cosPitch);

    const __vector4 xyLength = __vmulfp(cosPitch, length);
    qx = __vmulfp(xyLength, cosYaw);
    qy = __vmulfp(xyLength, sinYaw);
    qz = __vmulfp(sinPitch, length);
    qw = vec_sqrt(__vnmsubfp(length, length, one), zero, one, half);
}

/**
  \brief Fills SQTs with one scale, rotation and translation, four (192 bytes) at a time with the
         cache lines zeroed ahead of the stores so they are not read from memory.
  \param dst    The first SQT.
  \param count  The number of SQTs.
  \param s      The scale.
  \param q      The rotation.
  \param t      The translation.
  \return       The end of the filled SQTs.
*/
// 0x82840508
static Anim::SQTData *vec_fillsqts(Anim::SQTData *dst, unsigned int count, __vector4 s, __vector4 q, __vector4 t)
{
    Anim::SQTData *end = dst + count;
    char *cachezero_ptr = (char *)dst + 127;

    while (dst + 4 <= end)
    {
        __dcbz128(0, cachezero_ptr);
        __dcbz128(128, cachezero_ptr);
        dst[0].mScale = s;
        dst[0].mQuat = q;
        dst[0].mTrans = t;
        dst[1].mScale = s;
        dst[1].mQuat = q;
        dst[1].mTrans = t;
        dst[2].mScale = s;
        dst[2].mQuat = q;
        dst[2].mTrans = t;
        dst[3].mScale = s;
        dst[3].mQuat = q;
        dst[3].mTrans = t;
        dst += 4;
        cachezero_ptr = (char *)dst + 128;
    }

    switch (end - dst)
    {
    case 3:
        dst[2].mScale = s;
        dst[2].mQuat = q;
        dst[2].mTrans = t;
    case 2:
        dst[1].mScale = s;
        dst[1].mQuat = q;
        dst[1].mTrans = t;
    case 1:
        dst[0].mScale = s;
        dst[0].mQuat = q;
        dst[0].mTrans = t;
    }

    return end;
}

// The packed-data loads of Vector_ExtractPackedN: 16 bytes from any address (two aligned loads
// merged), and a scalar mask (0 or all ones; only its low bit counts) splatted into every byte.
#if defined(EA_PLATFORM_XENON)
#define VEC_LOAD_UNALIGNED(ptr) __vperm(__lvx((ptr), 0), __lvx((ptr), 15), __lvsl((ptr), 0))
#else
// PC: the records are 2-byte aligned after a 6-byte translation, where the lvsl idiom is not a raw
// load in the compat layer; read the 16 bytes as their memory image (words = the little-endian
// floats / packed rotations as the converter writes them, see port/compat/README.md).
#define VEC_LOAD_UNALIGNED(ptr) sk8_vmx_loadu_raw((ptr))
#endif
// Compressed translations are int16: on PC their vector image has the halves of each word swapped.
#if defined(EA_PLATFORM_XENON)
#define SK8_ANIM_SHORTS(v) (v)
#else
#define SK8_ANIM_SHORTS(v) sk8_vmx_halves(v)
#endif
#define VEC_SPLAT_MASK(mask) __vsububm(__vspltisb(0), __vand(__vspltisb(1), __vspltb(__lvsl((const void *)(mask), 0), 0)))

/**
  \brief Decodes the extraction records with VMX, branch-free per bone: the scale and translation
         of each bone are blended as they are read; the rotations are gathered four at a time
         (across the records of one output) and unpacked, blended and stored together.
  \param ExtractBuffer    The records.
  \param ExtractBuffSize  The number of records.
*/
// 0x82853608 (#line: the profile marker reports line 430, the asserts lines 925, 928 and 950)
void Vector_ExtractPackedN(ExtractType *ExtractBuffer, unsigned int ExtractBuffSize)
{
#line 430
    PROFILE_FUNCTION();

    __dcbt(0, ExtractBuffer);

    const __vector4 v1 = __vcfux(__vspltisw(1), 0);
    const __vector4 v0 = __vspltisw(0);

    // The series coefficients of vec_sincos: -1/3!, 1/4!, ..., 1/13!, and PI. -1/11! has two
    // digits swapped (-2.5051083e-8 for -2.5052108e-8; shipped so).
    static const float invfactorialvec4[12] =
    {
        -0.16666667f, 0.041666667f, 0.008333333f, -0.0013888889f,
        -0.0001984127f, 2.4801587e-5f, 2.7557319e-6f, -2.755732e-7f,
        -2.5051083e-8f, 2.0876757e-9f, 1.6059044e-10f, rw::math::fpu::PI
    };
    // The multiples of PI of vec_trigclamp.
    __declspec(align(16)) static const float factorsofpi[8] =
    {
        0.25f, 0.5f, 0.75f, 2.0f,
        -0.5f, -1.0f, -2.0f, 1.0f
    };
    // Compressed translations are shorts in 1/8191 units.
    static const float tScaleFactor = 1.0f / 8191.0f;
    // The translation w of animations without channels.
    static const float noChannelCoef = 1.0f;

    const __vector4 qI = __vsldoi(v0, v1, 4);                         // (0, 0, 0, 1)
    const __vector4 w0 = __vsldoi(__vspltisw(-1), v0, 4);             // all ones in x, y and z
    const __vector4 twoPow11minus1 = __vsubuwm(__vslw(__vspltisw(1), __vspltisw(11)), __vspltisw(1));
    const __vector4 twoPow10minus1 = __vsubuwm(__vslw(__vspltisw(1), __vspltisw(10)), __vspltisw(1));
    const __vector4 vfac3to6 = *(const __vector4 *)&invfactorialvec4[0];
    const __vector4 vfac7to10 = *(const __vector4 *)&invfactorialvec4[4];
    const __vector4 vfac11to13 = *(const __vector4 *)&invfactorialvec4[8];
    const __vector4 vPosFactors = *(const __vector4 *)&factorsofpi[0];
    const __vector4 vNegFactors = *(const __vector4 *)&factorsofpi[4];
    const __vector4 invTwoPow11minus1 = vec_recip(__vcfux(twoPow11minus1, 0), v1);
    const __vector4 invTwoPow10minus1TimesPi = __vmulfp(vec_recip(__vcfux(twoPow10minus1, 0), v1), __vspltw(vfac11to13, 3));
    const __vector4 invTwoPow11minus1Times2Pi = __vmulfp(invTwoPow11minus1, __vspltw(__vmulfp(vfac11to13, vPosFactors), 3));
    const __vector4 vScaleFactor = vec_loadsplatword(&tScaleFactor);

    // The packed rotations of frame 0 and 1 gathered so far (the newest in w), the rotations of
    // uncompressed parts, and where each goes; slots quatsNeeded to quatsNeeded + 3 hold the batch
    // (slots 4 to 7 stay NULL, so a partial batch stores only its gathered rotations).
    __vector4 pq0 = v0;
    __vector4 pq1 = v0;
    unsigned int quatsNeeded = 4;
    __vector4 *dqPtr[8] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    __vector4 dqUncomp[8][2];
    TemplateBuffer<Anim::SQTData, 1> prevTrajSQT;

    for (unsigned int extract = 0; extract < ExtractBuffSize; ++extract)
    {
        ExtractType &thisExtract = ExtractBuffer[extract];
        const unsigned int extract_next = fast_minint(extract + 1, ExtractBuffSize - 1);
        ExtractType &nextExtract = ExtractBuffer[extract_next];
        __dcbt(2 * sizeof(ExtractType), &thisExtract);

        Anim::SQTData *sqtBuffer = thisExtract.sqtBuff;
        Anim::SQTData *dst = sqtBuffer + thisExtract.sqtOffset;
        void *prev_output_buffersqtbuf = sqtBuffer;
        unsigned int prev_output_bytessqtbuf = thisExtract.sqtSize * sizeof(Anim::SQTData);

        // The identity, with the translation's w 1 (or 0 for animations with channels).
        const __vector4 vT = __vsldoi(v0, __vsel(v1, v0, VEC_SPLAT_MASK(thisExtract.channelAnim)), 4);

        const Anim::AnimationPart *header = thisExtract.header;
        if (header != NULL)
        {
            fetchmainmemory(header, 0, thisExtract.headersize);
            fetchmainmemory(nextExtract.header, 0, nextExtract.headersize);

            // The record of the first part of a pose resets the whole output first.
            if (thisExtract.sqtOffset == 0)
            {
                vec_fillsqts(sqtBuffer, thisExtract.sqtSize, v1, qI, vT);
            }

            unsigned short *blendptr = &thisExtract.currblend;
            unsigned int dataOffset0 = thisExtract.data[0];
            unsigned int dataOffset1 = thisExtract.data[1];
            const unsigned int channelAdvance = thisExtract.channelAnim;
            unsigned int doTrajCalc = 0;

            // All ones or 0: branch-free selects of pointers and sizes below.
            const unsigned int notBoneZero = !thisExtract.sqtOffset - 1u;
            const unsigned int channelSelectMask = ~(thisExtract.channelAnim - 1u);
            const float *channelCoefs = (const float *)(((unsigned int)header->GetChannelCoefs() & channelSelectMask) | ((unsigned int)&noChannelCoef & ~channelSelectMask));
            const float *originalChannelCoefs = channelCoefs;
            const float channelZeroCoef = *channelCoefs;
            const unsigned int doTraj = thisExtract.doTraj;

            // Compressed translations are three shorts (6 bytes), others three floats (12); the
            // first bone of the output (the trajectory bone) always has floats.
            const unsigned int hasCompressedT = !header->HasCompressedT() - 1u;
            const unsigned int compressedTAndNotBoneZero = notBoneZero & hasCompressedT;
            unsigned int tAdvance = (compressedTAndNotBoneZero & 6) | (~compressedTAndNotBoneZero & 12);
            const __vector4 tSubsequentSizeSelect = VEC_SPLAT_MASK(hasCompressedT);
            __vector4 tSizeSelect = VEC_SPLAT_MASK(compressedTAndNotBoneZero);
            // Compressed rotations are 4 bytes, others four floats (16).
            const unsigned int hasCompressedQ = !header->HasCompressedQ() - 1u;
            const unsigned int tSubsequentAdvance = (hasCompressedT & 6) | (~hasCompressedT & 12);
            const unsigned int qAdvance = (hasCompressedQ & 4) | (~hasCompressedQ & 16);
            const unsigned int frameSize = header->GetFrameSize();
            unsigned int numBones = header->GetNbBones();
            vec_cache_table(channelCoefs, numBones);

            // One bit per bone of the part (bone i in bit i): scale, rotation and translation
            // animated.
            const unsigned int *masks = header->GetMasks();
            unsigned __int64 sMasks = ((unsigned __int64)masks[1] << 32) | masks[0];
            unsigned __int64 qMasks = ((unsigned __int64)masks[3] << 32) | masks[2];
            unsigned __int64 tMasks = ((unsigned __int64)masks[5] << 32) | masks[4];
            const char *animBase = (const char *)header->GetSQTBuffer();
            const unsigned __int64 sRootMask = sMasks & 1;
            const unsigned __int64 qRootMask = qMasks & 1;
            const unsigned __int64 tRootMask = tMasks & 1;

            // A second pass decodes the trajectory bone at the previous frames, for the delta.
            do
            {
                const char *frame0 = fetchmainmemory(animBase, dataOffset0, frameSize);
                // A batch of rotations may wait for the next record unless this is the last record of
                // the output (the last one, or the next writes elsewhere or has no data), or the
                // trajectory pass.
                const unsigned int extracts_remaining = !doTrajCalc & !(!(extract + 1 - ExtractBuffSize) | ((nextExtract.sqtBuff - thisExtract.sqtBuff) != 0) | !nextExtract.header);
                unsigned int getMoreQuats = (!numBones | !quatsNeeded) - 1;
                unsigned int doQuats = !(qMasks | (quatsNeeded & 4) | extracts_remaining);

                if (dataOffset0 != dataOffset1)
                {
                    const char *frame1 = fetchmainmemory(animBase, dataOffset1, frameSize);

                    // The blend in 1/65535 units: the short repeated in both halves of a word,
                    // read as a 1.31 fixed-point number, is blend * 65537 / 2^31.
                    const __vector4 half = __vspltw(vPosFactors, 1);
                    const __vector4 t = __vmulfp(half, __vcfux(vec_loadsplatushort(blendptr), 31));
                    const __vector4 oneMinusT = __vsubfp(v1, t);

                    while (numBones != 0)
                    {
                        while (getMoreQuats)
                        {
                            --numBones;

                            const __vector4 channelCoef = __vandc(vec_loadsplatword(channelCoefs), w0);
                            channelCoefs += channelAdvance;
                            const unsigned int sMask = -(unsigned int)(sMasks & 1);
                            const unsigned int qMask = -(unsigned int)(qMasks & 1);
                            const unsigned int tMask = -(unsigned int)(tMasks & 1);
                            sMasks >>= 1;
                            qMasks >>= 1;
                            tMasks >>= 1;
                            __dcbt(128, frame0);
                            __dcbt(128, frame1);

                            // Every field is read; the masks say whether the pointers move past it.
                            const __vector4 s0 = VEC_LOAD_UNALIGNED(frame0);
                            const __vector4 s1 = VEC_LOAD_UNALIGNED(frame1);
                            frame0 += sMask & 12;
                            frame1 += sMask & 12;
                            const unsigned int qOffset = qMask & qAdvance;
                            const __vector4 q0 = VEC_LOAD_UNALIGNED(frame0);
                            const __vector4 q1 = VEC_LOAD_UNALIGNED(frame1);
                            frame0 += qOffset;
                            frame1 += qOffset;
                            dst->mScale = __vsel(v1, __vmaddfp(oneMinusT, s0, __vmulfp(t, s1)), __vand(VEC_SPLAT_MASK(sMask), w0));

                            // Gather the rotation: its packed word goes into w of pq0/pq1, its
                            // floats into dqUncomp, its destination into dqPtr.
                            const __vector4 qMaskVec = VEC_SPLAT_MASK(qMask);
                            pq1 = __vsel(pq1, __vsldoi(pq1, __vspltw(q1, 0), 4), qMaskVec);
                            pq0 = __vsel(pq0, __vsldoi(pq0, __vspltw(q0, 0), 4), qMaskVec);
                            dqUncomp[quatsNeeded - 1][0] = q0;
                            dqUncomp[quatsNeeded - 1][1] = q1;
                            dqPtr[quatsNeeded - 1] = &dst->mQuat.mV;
                            quatsNeeded += qMask;

                            const __vector4 t0 = VEC_LOAD_UNALIGNED(frame0);
                            const __vector4 t1 = VEC_LOAD_UNALIGNED(frame1);
                            frame0 += tMask & tAdvance;
                            frame1 += tMask & tAdvance;
                            const __vector4 trans0 = __vsel(t0, __vmulfp(__vcfsx(__vupkhsh(SK8_ANIM_SHORTS(t0)), 0), vScaleFactor), tSizeSelect);
                            const __vector4 trans1 = __vsel(t1, __vmulfp(__vcfsx(__vupkhsh(SK8_ANIM_SHORTS(t1)), 0), vScaleFactor), tSizeSelect);
                            dst->mTrans = __vsel(channelCoef, __vmaddfp(oneMinusT, trans0, __vmulfp(t, trans1)), __vand(VEC_SPLAT_MASK(tMask), w0));
                            tSizeSelect = tSubsequentSizeSelect;
                            tAdvance = tSubsequentAdvance;
                            ++dst;

                            getMoreQuats = (!numBones | !quatsNeeded) - 1;
                            doQuats = !(qMasks | (quatsNeeded & 4) | extracts_remaining);
                        }

                        // A full batch, or the last rotations of the output: unpack, blend and
                        // store them.
                        if (quatsNeeded == 0 || doQuats)
                        {
                            __vector4 *dq0 = dqPtr[quatsNeeded + 3];
                            __vector4 *dq1 = dqPtr[quatsNeeded + 2];
                            __vector4 *dq2 = dqPtr[quatsNeeded + 1];
                            __vector4 *dq3 = dqPtr[quatsNeeded];

                            __vector4 q0x, q0y, q0z, q0w;
                            __vector4 q1x, q1y, q1z, q1w;
                            if (hasCompressedQ)
                            {
                                vec_unpack4quat32(pq0, twoPow10minus1, twoPow11minus1, invTwoPow11minus1, invTwoPow10minus1TimesPi, invTwoPow11minus1Times2Pi,
                                                  vPosFactors, vNegFactors, vfac3to6, vfac7to10, vfac11to13, q0x, q0y, q0z, q0w);
                                vec_unpack4quat32(pq1, twoPow10minus1, twoPow11minus1, invTwoPow11minus1, invTwoPow10minus1TimesPi, invTwoPow11minus1Times2Pi,
                                                  vPosFactors, vNegFactors, vfac3to6, vfac7to10, vfac11to13, q1x, q1y, q1z, q1w);
                            }
                            else
                            {
                                vec_transpose(dqUncomp[quatsNeeded + 3][0], dqUncomp[quatsNeeded + 2][0], dqUncomp[quatsNeeded + 1][0], dqUncomp[quatsNeeded][0], q0x, q0y, q0z, q0w);
                                vec_transpose(dqUncomp[quatsNeeded + 3][1], dqUncomp[quatsNeeded + 2][1], dqUncomp[quatsNeeded + 1][1], dqUncomp[quatsNeeded][1], q1x, q1y, q1z, q1w);
                            }

                            __vector4 rx, ry, rz, rw;
                            vec_nlerp(t, v0, v1, half, __vspltw(vNegFactors, 1), q0x, q0y, q0z, q0w, q1x, q1y, q1z, q1w, rx, ry, rz, rw);
                            __vector4 r0, r1, r2, r3;
                            vec_transpose(rx, ry, rz, rw, r0, r1, r2, r3);

                            switch (quatsNeeded)
                            {
                            case 0:
                                *dq0 = r0;
                            case 1:
                                *dq1 = r1;
                            case 2:
                                *dq2 = r2;
                            case 3:
                                *dq3 = r3;
                            }

                            quatsNeeded = 4;
                            getMoreQuats = (!numBones | !quatsNeeded) - 1;
                        }
                    }
                }
                else
                {
                    // Both frames are the same: no blending.
                    while (numBones != 0)
                    {
                        while (getMoreQuats)
                        {
                            --numBones;

                            const __vector4 channelCoef = __vandc(vec_loadsplatword(channelCoefs), w0);
                            channelCoefs += channelAdvance;
                            const unsigned int sMask = -(unsigned int)(sMasks & 1);
                            const unsigned int qMask = -(unsigned int)(qMasks & 1);
                            const unsigned int tMask = -(unsigned int)(tMasks & 1);
                            sMasks >>= 1;
                            qMasks >>= 1;
                            tMasks >>= 1;
                            __dcbt(128, frame0);

                            const __vector4 s = VEC_LOAD_UNALIGNED(frame0);
                            frame0 += sMask & 12;
                            dst->mScale = __vsel(v1, s, __vand(VEC_SPLAT_MASK(sMask), w0));

                            const __vector4 q = VEC_LOAD_UNALIGNED(frame0);
                            frame0 += qMask & qAdvance;
                            dqUncomp[quatsNeeded - 1][0] = q;
                            dqPtr[quatsNeeded - 1] = &dst->mQuat.mV;
                            quatsNeeded += qMask;
                            pq0 = __vsel(pq0, __vsldoi(pq0, __vspltw(q, 0), 4), VEC_SPLAT_MASK(qMask));

                            const __vector4 tr = VEC_LOAD_UNALIGNED(frame0);
                            frame0 += tMask & tAdvance;
                            const __vector4 trans = __vsel(tr, __vmulfp(__vcfsx(__vupkhsh(SK8_ANIM_SHORTS(tr)), 0), vScaleFactor), tSizeSelect);
                            dst->mTrans = __vsel(channelCoef, trans, __vand(VEC_SPLAT_MASK(tMask), w0));
                            tSizeSelect = tSubsequentSizeSelect;
                            tAdvance = tSubsequentAdvance;
                            ++dst;

                            getMoreQuats = (!numBones | !quatsNeeded) - 1;
                            doQuats = !(qMasks | (quatsNeeded & 4) | extracts_remaining);
                        }

                        if (quatsNeeded == 0 || doQuats)
                        {
                            __vector4 *dq0 = dqPtr[quatsNeeded + 3];
                            __vector4 *dq1 = dqPtr[quatsNeeded + 2];
                            __vector4 *dq2 = dqPtr[quatsNeeded + 1];
                            __vector4 *dq3 = dqPtr[quatsNeeded];

                            __vector4 r0, r1, r2, r3;
                            if (hasCompressedQ)
                            {
                                __vector4 qx, qy, qz, qw;
                                vec_unpack4quat32(pq0, twoPow10minus1, twoPow11minus1, invTwoPow11minus1, invTwoPow10minus1TimesPi, invTwoPow11minus1Times2Pi,
                                                  vPosFactors, vNegFactors, vfac3to6, vfac7to10, vfac11to13, qx, qy, qz, qw);
                                vec_transpose(qx, qy, qz, qw, r0, r1, r2, r3);
                            }
                            else
                            {
                                r0 = dqUncomp[quatsNeeded + 3][0];
                                r1 = dqUncomp[quatsNeeded + 2][0];
                                r2 = dqUncomp[quatsNeeded + 1][0];
                                r3 = dqUncomp[quatsNeeded][0];
                            }

                            switch (quatsNeeded)
                            {
                            case 0:
                                *dq0 = r0;
                            case 1:
                                *dq1 = r1;
                            case 2:
                                *dq2 = r2;
                            case 3:
                                *dq3 = r3;
                            }

                            quatsNeeded = 4;
                            getMoreQuats = (!numBones | !quatsNeeded) - 1;
                        }
                    }
                }

                if (doTraj)
                {
                    if (!doTrajCalc)
                    {
                        // Decode the trajectory bone (the first) at the previous frames into
                        // prevTrajSQT.
                        dataOffset0 = thisExtract.prev[0];
                        dataOffset1 = thisExtract.prev[1];
                        doTrajCalc = 1;
                        blendptr = &thisExtract.prevblend;
                        dst = prevTrajSQT.GetDataPointer();
                        dst->mScale = v1;
                        dst->mQuat = qI;
                        dst->mTrans = vT;
                        numBones = 1;
                        channelCoefs = originalChannelCoefs;
                        tAdvance = (compressedTAndNotBoneZero & 6) | (~compressedTAndNotBoneZero & 12);
                        tSizeSelect = VEC_SPLAT_MASK(compressedTAndNotBoneZero);
                        sMasks = sRootMask;
                        qMasks = qRootMask;
                        tMasks = tRootMask;
                    }
                    else
                    {
#line 925
                        XCORE_ASSERT_MSG(thisExtract.sqtOffset == 0, "Trajectory bone must be at offset zero");
                        Anim::SQTData *trajBone = sqtBuffer;
#line 928
                        XCORE_ASSERT_MSG(quatsNeeded == 4, "Partial set of quats not unpacked before trajectory calculation");
                        const rw::math::vpu::Vector3 prevTrans = prevTrajSQT.GetDataPointer()->mTrans;
                        const rw::math::vpu::Quaternion prevQuat = prevTrajSQT.GetDataPointer()->mQuat;
                        const rw::math::vpu::Vector3 deltaT(thisExtract.deltaT[0], thisExtract.deltaT[1], thisExtract.deltaT[2]);
                        TrajectoryCalculation(trajBone, thisExtract.channelAnim != 0, channelZeroCoef, prevQuat, prevTrans, thisExtract.deltaQ, deltaT);
                        doTrajCalc = 0;
                    }
                }
            } while (doTrajCalc);
        }
        else
        {
            // No animation data: the record only resets the output.
            if (thisExtract.sqtOffset == 0)
            {
                vec_fillsqts(sqtBuffer, thisExtract.sqtSize, v1, qI, vT);
            }
        }

        if (thisExtract.extraOut != NULL)
        {
            XMemCpy(thisExtract.extraOut, prev_output_buffersqtbuf, prev_output_bytessqtbuf);
        }
    }

#line 950
    XCORE_ASSERT_MSG(quatsNeeded == 4, "Partial set of quats left not unpacked");
}

#undef VEC_SPLAT_MASK
#undef VEC_LOAD_UNALIGNED
#undef SK8_ANIM_SHORTS


/**
  \brief Decodes the extraction records one bone at a time with the rwmath types (the reference
         for Vector_ExtractPackedN).
  \param ExtractBuffer    The records.
  \param ExtractBuffSize  The number of records.
*/
// 0x82855B90 (#line: the profile marker reports line 970)
void Scalar_ExtractPackedN(ExtractType *ExtractBuffer, unsigned int ExtractBuffSize)
{
    using namespace rw::math::vpu;

#line 970
    PROFILE_FUNCTION();

    const VecFloat one(1.0f);
    const VecFloat minusOne(-1.0f);

    for (unsigned int extractIndex = 0; extractIndex < ExtractBuffSize; ++extractIndex)
    {
        ExtractType &extract = ExtractBuffer[extractIndex];
        const Anim::AnimationPart *header = extract.header;
        Anim::SQTData *dst = &extract.sqtBuff[extract.sqtOffset];

        // The record of the first part resets the whole output first (the w of the translation
        // is the channel coefficient).
        if (extract.sqtOffset == 0)
        {
            Vector3 identityTrans = GetVector3_Zero();
            identityTrans.SetComponent(3, extract.channelAnim ? 0.0f : 1.0f);

            for (unsigned int bone = 0; bone < extract.sqtSize; ++bone)
            {
                dst[bone].mScale = GetVector3_One();
                dst[bone].mQuat = GetQuaternion_Identity();
                dst[bone].mTrans = identityTrans;
            }
        }

        if (header != NULL)
        {
            const unsigned int *masks = header->GetMasks();
            const unsigned int frameSize = header->GetFrameSize();
            const bool hasCompressedQ = header->HasCompressedQ();
            const bool hasCompressedT = header->HasCompressedT();
            unsigned int numBones = header->GetNbBones();
            const char *frame0 = (const char *)header->GetSQTBuffer() + extract.data[0] * frameSize;
            const char *frame1 = (const char *)header->GetSQTBuffer() + extract.data[1] * frameSize;
            float blendCoef = extract.currblend * (1.0f / 65535.0f);

            // Trajectory bone at the previous frames: decoded through an Anim::SQTData pointer and its mTrans
            // passed as a Vector3 in place (same 48-byte layout; a converted copy adds code the binary lacks).
            AnimCmdSys::SQTExt prevTrajSQT;
            bool prevDecoded = false;
            bool decode = true;

            // A second pass decodes the trajectory bone at the previous frames, for the delta.
            while (decode)
            {
                for (unsigned int bone = 0; bone < numBones; ++bone)
                {
                    const unsigned int boneBit = 1 << (bone & 31);
                    const unsigned int maskWord = bone >> 5;
                    Anim::SQTData &sqt = dst[bone];

                    // Scale: masks 0-1.
                    if (masks[maskWord] & boneBit)
                    {
                        const float *scale0 = (const float *)frame0;
                        const Vector3 s0(scale0[0], scale0[1], scale0[2]);
                        frame0 += 3 * sizeof(float);
                        const float *scale1 = (const float *)frame1;
                        const Vector3 s1(scale1[0], scale1[1], scale1[2]);
                        frame1 += 3 * sizeof(float);
                        sqt.mScale = Lerp(s0, s1, blendCoef);
                    }
                    else
                    {
                        sqt.mScale = GetVector3_One();
                    }

                    // Rotation: masks 2-3.
                    if (masks[maskWord + 2] & boneBit)
                    {
                        if (hasCompressedQ)
                        {
                            Quaternion q0;
                            Quaternion q1;
                            Anim::QuatDecompress(*(const unsigned int *)frame0, q0);
                            Anim::QuatDecompress(*(const unsigned int *)frame1, q1);

                            // Meant to flip q1 onto q0's hemisphere, but it tests the squared
                            // length of q0's vector part, which is never negative: q1 is always
                            // multiplied by one (NLerp takes the shorter arc anyway). Shipped so.
                            const VecFloat &rotCorrection = (Dot(Vector3(q0.mV), Vector3(q0.mV)) < 0.0f) ? minusOne : one;
                            frame0 += sizeof(unsigned int);
                            frame1 += sizeof(unsigned int);
                            q1 *= rotCorrection;
                            sqt.mQuat = NLerp(q0, q1, blendCoef);
                        }
                        else
                        {
                            // The floats are copied as integers.
                            unsigned int intfp[4];
                            intfp[0] = ((const unsigned int *)frame0)[0];
                            intfp[1] = ((const unsigned int *)frame0)[1];
                            intfp[2] = ((const unsigned int *)frame0)[2];
                            intfp[3] = ((const unsigned int *)frame0)[3];
                            frame0 += 4 * sizeof(float);
                            const Quaternion q0(*(float *)&intfp[0], *(float *)&intfp[1], *(float *)&intfp[2], *(float *)&intfp[3]);
                            intfp[0] = ((const unsigned int *)frame1)[0];
                            intfp[1] = ((const unsigned int *)frame1)[1];
                            intfp[2] = ((const unsigned int *)frame1)[2];
                            intfp[3] = ((const unsigned int *)frame1)[3];
                            frame1 += 4 * sizeof(float);
                            const Quaternion q1(*(float *)&intfp[0], *(float *)&intfp[1], *(float *)&intfp[2], *(float *)&intfp[3]);
                            sqt.mQuat = NLerp(q0, q1, blendCoef);
                        }
                    }
                    else
                    {
                        sqt.mQuat = GetQuaternion_Identity();
                    }

                    // Translation: masks 4-5. Compressed translations are three shorts in
                    // 1/8191 units, except the first bone of the output (the trajectory bone),
                    // whose translation is always three floats.
                    if (masks[maskWord + 4] & boneBit)
                    {
                        if (!hasCompressedT)
                        {
                            const float *trans0 = (const float *)frame0;
                            const Vector3 t0(trans0[0], trans0[1], trans0[2]);
                            frame0 += 3 * sizeof(float);
                            const float *trans1 = (const float *)frame1;
                            const Vector3 t1(trans1[0], trans1[1], trans1[2]);
                            frame1 += 3 * sizeof(float);
                            sqt.mTrans = Lerp(t0, t1, blendCoef);
                        }
                        else if (extract.sqtOffset + bone == 0)
                        {
                            unsigned int intfp[3];
                            intfp[0] = ((const unsigned int *)frame0)[0];
                            intfp[1] = ((const unsigned int *)frame0)[1];
                            intfp[2] = ((const unsigned int *)frame0)[2];
                            frame0 += 3 * sizeof(float);
                            const Vector3 t0(*(float *)&intfp[0], *(float *)&intfp[1], *(float *)&intfp[2]);
                            intfp[0] = ((const unsigned int *)frame1)[0];
                            intfp[1] = ((const unsigned int *)frame1)[1];
                            intfp[2] = ((const unsigned int *)frame1)[2];
                            frame1 += 3 * sizeof(float);
                            const Vector3 t1(*(float *)&intfp[0], *(float *)&intfp[1], *(float *)&intfp[2]);
                            sqt.mTrans = Lerp(t0, t1, blendCoef);
                        }
                        else
                        {
                            const short *trans0 = (const short *)frame0;
                            const short *trans1 = (const short *)frame1;
                            frame0 += 3 * sizeof(short);
                            frame1 += 3 * sizeof(short);
                            const Vector3 t0(trans0[0] * (1.0f / 8191.0f), trans0[1] * (1.0f / 8191.0f), trans0[2] * (1.0f / 8191.0f));
                            const Vector3 t1(trans1[0] * (1.0f / 8191.0f), trans1[1] * (1.0f / 8191.0f), trans1[2] * (1.0f / 8191.0f));
                            sqt.mTrans = Lerp(t0, t1, blendCoef);
                        }
                    }
                    else
                    {
                        sqt.mTrans = GetVector3_Zero();
                    }

                    if (extract.channelAnim)
                    {
                        sqt.mTrans.SetComponent(3, header->GetChannelCoefs()[bone]);
                    }
                }

                decode = false;

                if (extract.doTraj)
                {
                    if (!prevDecoded)
                    {
                        // Decode the trajectory bone (the first) at the previous frames.
                        prevDecoded = true;
                        decode = true;
                        dst = reinterpret_cast<Anim::SQTData *>(&prevTrajSQT);
                        numBones = 1;
                        frame0 = (const char *)header->GetSQTBuffer() + extract.prev[0] * header->GetFrameSize();
                        frame1 = (const char *)header->GetSQTBuffer() + extract.prev[1] * header->GetFrameSize();
                        blendCoef = extract.prevblend * (1.0f / 65535.0f);
                    }
                    else
                    {
                        const Vector3 deltaT(extract.deltaT[0], extract.deltaT[1], extract.deltaT[2]);
                        TrajectoryCalculation(&extract.sqtBuff[extract.sqtOffset], extract.channelAnim != 0, header->GetChannelCoefs()[0],
                                              prevTrajSQT.mQuat, reinterpret_cast<const Vector3 &>(prevTrajSQT.mTrans), extract.deltaQ, deltaT);
                    }
                }
            }
        }

        if (extract.extraOut != NULL)
        {
            memcpy(extract.extraOut, extract.sqtBuff, extract.sqtSize * sizeof(Anim::SQTData));
        }
    }
}

/**
  \brief Decodes the records with both decoders and reports where the vector results differ from
         the scalar ones (by more than SettableAtt::kSimilarThresh); on a difference both run again (to step through
         them in a debugger).
  \param ExtractBuffer    The records.
  \param ExtractBuffSize  The number of records.
*/
// 0x82856678 (#line: the prints report lines 1228 and 1234)
void Test_ExtractPackedN(ExtractType *ExtractBuffer, unsigned int ExtractBuffSize)
{
    using namespace rw::math::vpu;

    Scalar_ExtractPackedN(ExtractBuffer, ExtractBuffSize);

    // Consecutive records of one pose share an output buffer: keep a copy of each buffer once.
    unsigned int totalSQTs = 0;
    Anim::SQTData *lastBuffer = NULL;
    for (unsigned int extractIndex = 0; extractIndex < ExtractBuffSize; ++extractIndex)
    {
        if (lastBuffer != ExtractBuffer[extractIndex].sqtBuff)
        {
            lastBuffer = ExtractBuffer[extractIndex].sqtBuff;
            totalSQTs += ExtractBuffer[extractIndex].sqtSize;
        }
    }

    Anim::SQTData *scalarSQTs = new Anim::SQTData[totalSQTs];
    Anim::SQTData *copy = scalarSQTs;
    lastBuffer = NULL;
    for (unsigned int extractIndex = 0; extractIndex < ExtractBuffSize; ++extractIndex)
    {
        if (lastBuffer != ExtractBuffer[extractIndex].sqtBuff)
        {
            memcpy(copy, ExtractBuffer[extractIndex].sqtBuff, ExtractBuffer[extractIndex].sqtSize * sizeof(Anim::SQTData));
            lastBuffer = ExtractBuffer[extractIndex].sqtBuff;
            copy += ExtractBuffer[extractIndex].sqtSize;
        }
    }

    Vector_ExtractPackedN(ExtractBuffer, ExtractBuffSize);

    bool error = false;
    const Anim::SQTData *scalarSQT = scalarSQTs;
    lastBuffer = NULL;
    for (unsigned int extractIndex = 0; extractIndex < ExtractBuffSize; ++extractIndex)
    {
        if (lastBuffer != ExtractBuffer[extractIndex].sqtBuff)
        {
            for (int bone = 0; bone < ExtractBuffer[extractIndex].sqtSize; ++bone)
            {
                const Anim::SQTData &vectorSQT = ExtractBuffer[extractIndex].sqtBuff[bone];
                const Vector4 transDiff = Vector4(vectorSQT.mTrans.mV) - Vector4(scalarSQT[bone].mTrans.mV);
                const Vector4 quatDiff = Vector4(vectorSQT.mQuat.mV) - Vector4(scalarSQT[bone].mQuat.mV);

                if (Magnitude(transDiff) > AnimTree::SettableAtt::kSimilarThresh)
                {
#line 1228
                    XCORE_PRINT("Anim", "T error\n");
                    error = true;
                }

                if (Magnitude(quatDiff) > AnimTree::SettableAtt::kSimilarThresh)
                {
#line 1234
                    XCORE_PRINT("Anim", "Q error\n");
                    error = true;
                }
            }

            lastBuffer = ExtractBuffer[extractIndex].sqtBuff;
            scalarSQT += ExtractBuffer[extractIndex].sqtSize;
        }
    }

    if (error)
    {
        Vector_ExtractPackedN(ExtractBuffer, ExtractBuffSize);
        Scalar_ExtractPackedN(ExtractBuffer, ExtractBuffSize);
    }

    delete[] scalarSQTs;
}

/**
  \brief Decodes extraction records with the decoder kFetchVectorized selects.
  \param ExtractBuffer    The records.
  \param ExtractBuffSize  The number of records.
*/
// 0x82856AD8
void ExtractPackedN(ExtractType *ExtractBuffer, unsigned int ExtractBuffSize)
{
    const int fetchImpl = kFetchVectorized;
    if (fetchImpl == kFetchVector)
        Vector_ExtractPackedN(ExtractBuffer, ExtractBuffSize);
    else if (fetchImpl == kFetchTest)
        Test_ExtractPackedN(ExtractBuffer, ExtractBuffSize);
    else
        Scalar_ExtractPackedN(ExtractBuffer, ExtractBuffSize);
}

/**
  \brief The fetch job: decodes the extraction records in data.
  \param spuID               Not used.
  \param data                The records (ExtractType *).
  \param dataSize            Not used.
  \param numExtractRecords   The number of records.
*/
// 0x82856B10
void FetchJob(unsigned int spuID, unsigned int data, unsigned int dataSize, unsigned int numExtractRecords)
{
    ExtractPackedN(reinterpret_cast<ExtractType *>(data), numExtractRecords);
}

} // namespace AnimCmd
} // namespace Anim
