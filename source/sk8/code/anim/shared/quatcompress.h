// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Compression of animation rotations and translations: quaternions packed into 32 bits, into
/// axis-angle bytes or into three or four quantized shorts, translations into three shorts.

#ifndef ANIM_SHARED_QUATCOMPRESS_H
#define ANIM_SHARED_QUATCOMPRESS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/shared/animformats.h"
#include "rw/math/math.h"
#include "xcore/impl/assert.h"

#include <xboxmath.h>
#include "dataman/datatracking/datatracker_types.h"
namespace Anim {

namespace QuatComponent {

/// Index of a quaternion component (x, y, z, w).
enum Component
{
    x = 0,
    y = 1,
    z = 2,
    w = 3,
};

} // namespace QuatComponent

/**
  \brief The sines and cosines of two angles in one vector.
  \return (sin(a), cos(a), sin(b), cos(b)).
*/
// 0x8284CB58
inline rw::math::vpu::Vector4 AnimSinCos2(float a, float b)
{
    rw::math::vpu::Vector4 result;
    result = rw::math::vpu::SinCosFast2(rw::math::vpu::VecFloat(a), rw::math::vpu::VecFloat(b));
    return result;
}

/**
  \brief Splits a unit quaternion into the direction of its axis (yaw and pitch) and its half
         angle, the form QuatCompressAxisAngle packs.

  q and -q are the same rotation, so w is taken positive. Rotations whose half angle is below one
  step of the given precision come back as all zeros.

  \param q          The unit quaternion.
  \param yaw        The angle of the axis around z, from the x axis, in [-PI, PI].
  \param pitch      The angle of the axis above the xy plane, in [-PI/2, PI/2].
  \param halfAngle  Half the rotation angle, in [0, PI/2].
  \param sample     The number of steps halfAngle is quantized to.
*/
// 0x82AD6D00
inline void QuatToAxisAngle(const rw::math::vpu::Quaternion &q, float &yaw, float &pitch, float &halfAngle, float sample)
{
    using namespace rw::math::vpu;

    float w = q.GetW();
    float x = q.GetX();
    float z = q.GetZ();
    float y = q.GetY();

    if (w < 0.0f)
    {
        w = -w;
    }

    halfAngle = ACos(VecFloat(w));

    if (halfAngle < rw::math::fpu::HALF_PI / (sample + 1.0f))
    {
        // No rotation worth an axis.
        yaw = 0.0f;
        pitch = 0.0f;
        halfAngle = 0.0f;
    }
    else
    {
        float sinHalfAngle = Sqrt(VecFloat(1.0f - w * w));
        yaw = ATan2(VecFloat(x), VecFloat(z));
        pitch = ASin(VecFloat(y / sinHalfAngle));
    }
}

/**
  \brief The unit quaternion of an axis given by yaw and pitch and a half angle (the inverse of
         QuatToAxisAngle).
*/
// 0x82E933F0
inline void AxisAngleToQuat(float yaw, float pitch, float halfAngle, rw::math::vpu::Quaternion &q)
{
    using namespace rw::math::vpu;

    float sinHalfAngle = Sin(VecFloat(halfAngle));

    // (sin(pitch), cos(pitch), sin(yaw), cos(yaw))
    Vector4 result = AnimSinCos2(pitch, yaw);

    q.SetX(result.GetY() * result.GetZ() * sinHalfAngle);
    q.SetY(result.GetX() * sinHalfAngle);
    q.SetZ(result.GetY() * result.GetW() * sinHalfAngle);
    q.SetW(Cos(VecFloat(halfAngle)));
}

/**
  \brief Quantizes a value of [-posDomain, posDomain] to a whole number of [0, precision] (rounded
         to nearest) and ors it into dest at bit shift.
*/
// 0x82AC9F78
inline void PackSigned(float value, float posDomain, float precision, int shift, unsigned int &dest)
{
    float val = (value / (posDomain * 2.0f) + 0.5f) * precision + 0.5f;
    dest |= (unsigned int)rw::math::vpu::Floor(rw::math::vpu::VecFloat(val)) << shift;
}

/**
  \brief Reads back a value PackSigned stored: the field at bit shift (precision is its mask) mapped
         back to [-posDomain, posDomain].
*/
// 0x82E8C270
inline void UnpackSigned(float &value, float posDomain, float precision, int shift, unsigned int source)
{
    unsigned int bits = (source >> shift) & (unsigned int)precision;
    value = ((float)bits / precision - 0.5f) * posDomain * 2.0f;
}

/**
  \brief Quantizes a value of [0, posDomain] to a whole number of [0, precision] (rounded to nearest)
         and ors it into dest at bit shift.
*/
// 0x82AC9FF8
inline void PackUnsigned(float value, float posDomain, float precision, int shift, unsigned int &dest)
{
    float val = value / posDomain * precision + 0.5f;
    dest |= (unsigned int)rw::math::vpu::Floor(rw::math::vpu::VecFloat(val)) << shift;
}

/**
  \brief Reads back a value PackUnsigned stored: the field at bit shift (precision is its mask)
         mapped back to [0, posDomain].
*/
// 0x82E8C2E0
inline void UnpackUnsigned(float &value, float posDomain, float precision, int shift, unsigned int source)
{
    unsigned int bits = (source >> shift) & (unsigned int)precision;
    value = (float)bits / precision * posDomain;
}

/**
  \brief Packs a unit quaternion into six bytes: yaw, pitch and half angle of its axis-angle form
         (QuatToAxisAngle), 16 bits each, big-endian.
*/
// 0x82AD6F48
inline void QuatCompressAxisAngle(const rw::math::vpu::Quaternion &q, tQuatAxisAngle &v)
{
    using namespace rw::math::vpu;

    float yaw;
    float pitch;
    float halfAngle;
    QuatToAxisAngle(q, yaw, pitch, halfAngle, 65535.0f);

    unsigned int yI = (unsigned int)Floor(VecFloat((yaw * (1.0f / rw::math::fpu::TWO_PI) + 0.5f) * 65535.0f + 0.5f));
    unsigned int pI = (unsigned int)Floor(VecFloat((pitch * (1.0f / rw::math::fpu::PI) + 0.5f) * 65535.0f + 0.5f));
    unsigned int aI = (unsigned int)Floor(VecFloat(65535.0f * (halfAngle * (1.0f / rw::math::fpu::HALF_PI)) + 0.5f));

    v.data[0] = (unsigned char)(yI >> 8);
    v.data[1] = (unsigned char)yI;
    v.data[2] = (unsigned char)(pI >> 8);
    v.data[3] = (unsigned char)pI;
    v.data[4] = (unsigned char)(aI >> 8);
    v.data[5] = (unsigned char)aI;
}

/**
  \brief Unpacks a quaternion QuatCompressAxisAngle packed.
*/
// 0x82E93590
inline void QuatDecompressAxisAngle(const tQuatAxisAngle &v, rw::math::vpu::Quaternion &q)
{
    // Each element is a big-endian 16-bit fraction of its range.
    unsigned int yI = ((v.data[0] << 8) | v.data[1]) & 0xFFFF;
    unsigned int pI = ((v.data[2] << 8) | v.data[3]) & 0xFFFF;
    unsigned int aI = ((v.data[4] << 8) | v.data[5]) & 0xFFFF;

    AxisAngleToQuat(((float)yI * (1.0f / 65535.0f) - 0.5f) * rw::math::fpu::TWO_PI,
                    ((float)pI * (1.0f / 65535.0f) - 0.5f) * rw::math::fpu::PI,
                    rw::math::fpu::HALF_PI * ((float)aI * (1.0f / 65535.0f)),
                    q);
}

/**
  \brief Quantizes n unit quaternions to their x, y and z as shorts (w is rebuilt from them, so the
         sign is chosen to make it positive).
  \param qParam     The first quaternion; the following ones are stride quaternions apart.
  \param v          The n compressed quaternions written.
  \param vRatio     The scale to the short range (32767).
  \param vZero      0.
  \param vOne       1 (unused).
  \param vMinusOne  -1.
*/
// 0x82DFE7E8
inline void QuatCompressQuantize3(int n, const rw::math::vpu::Quaternion *qParam, int stride, tQuatQuantize3 *__restrict v, const rw::math::vpu::VecFloat &vRatio, const rw::math::vpu::VecFloat &vZero, const rw::math::vpu::VecFloat &vOne, const rw::math::vpu::VecFloat &vMinusOne)
{
    using namespace rw::math::vpu;

    // The next quaternion is loaded while the current one is compressed; the last one is
    // compressed after the loop.
    Quaternion q = *qParam;
    qParam += stride;

    --n;
    for (int i = 0; i < n; ++i)
    {
        Quaternion qNext = *qParam;
        qParam += stride;

        q *= vRatio;
        // q and -q are the same rotation.
        q = (q.GetW() < vZero) ? q * vMinusOne : q;

        v->data[0] = (short)q.GetX();
        v->data[1] = (short)q.GetY();
        v->data[2] = (short)q.GetZ();
        ++v;

        q = qNext;
    }

    q *= vRatio;
    q = (q.GetW() < vZero) ? q * vMinusOne : q;

    v->data[0] = (short)q.GetX();
    v->data[1] = (short)q.GetY();
    v->data[2] = (short)q.GetZ();
}

/**
  \brief Unpacks n quaternions QuatCompressQuantize3 packed: w is the positive root that makes them
         unit length (0 where rounding left x, y and z longer than 1).
*/
// 0x82DF6EC8
inline void QuatDecompressQuantize3(int n, const tQuatQuantize3 *__restrict v, rw::math::vpu::Quaternion *__restrict qParam)
{
    using namespace rw::math::vpu;

    for (int i = 0; i < n; ++i)
    {
        float x = v->data[0] * (1.0f / 32767.0f);
        float y = v->data[1] * (1.0f / 32767.0f);
        float z = v->data[2] * (1.0f / 32767.0f);
        ++v;

        float clamp = 1.0f - (x * x + y * y + z * z);
        float w = (clamp < 0.0f) ? 0.0f : (float)Sqrt(VecFloat(clamp));

        *qParam++ = Quaternion(x, y, z, w);
    }
}

/**
  \brief Quantizes a quaternion to its four elements as shorts.
  \param vRatio  The scale to the short range (32767).
*/
// 0x82DFE9C8
inline void QuatCompressQuantize4(const rw::math::vpu::Quaternion &qParam, tQuatQuantize4 *__restrict v, const rw::math::vpu::VecFloat &vRatio, const rw::math::vpu::VecFloat &vZero, const rw::math::vpu::VecFloat &vOne, const rw::math::vpu::VecFloat &vMinusOne)
{
    v->data[0] = (short)(qParam * vRatio).GetX();
    v->data[1] = (short)(qParam * vRatio).GetY();
    v->data[2] = (short)(qParam * vRatio).GetZ();
    v->data[3] = (short)(qParam * vRatio).GetW();
}

/**
  \brief Unpacks n quaternions QuatCompressQuantize4 packed, normalized again.
*/
// 0x82DF7060
inline void QuatDecompressQuantize4(int n, const tQuatQuantize4 *__restrict v, rw::math::vpu::Quaternion *__restrict qParam)
{
    using namespace rw::math::vpu;

    for (int i = 0; i < n; ++i)
    {
        float x = v->data[0] * (1.0f / 32767.0f);
        float y = v->data[1] * (1.0f / 32767.0f);
        float z = v->data[2] * (1.0f / 32767.0f);
        float w = v->data[3] * (1.0f / 32767.0f);
        ++v;

        Quaternion q(x, y, z, w);
        float invLength = 1.0f / Sqrt(VecFloat(x * x + y * y + z * z + w * w));
        q *= invLength;
        *qParam++ = q;
    }
}

/**
  \brief Compresses n quaternions as QuatCompressQuantize3 does and their n translations as
         TransCompress does.
  \param qParam   The first quaternion; the following ones are stride quaternions apart.
  \param tParam   The first translation; the following ones are stride vectors apart.
  \param vQ       The n compressed quaternions written.
  \param vT       The n compressed translations written.
  \param range    The bound of the translation elements, which must lie in (-range, range).
  \param vRatioQ  The scale of the quaternions to the short range (32767).
*/
// 0x82DFEA68
inline void QuatTransCompressQ3(int n, const rw::math::vpu::Quaternion *qParam, const rw::math::vpu::Vector4 *tParam, int stride, tQuatQuantize3 *__restrict vQ, tTransCompressed *__restrict vT, float range, const rw::math::vpu::VecFloat &vRatioQ, const rw::math::vpu::VecFloat &vZero, const rw::math::vpu::VecFloat &vOne, const rw::math::vpu::VecFloat &vMinusOne)
{
    using namespace rw::math::vpu;

    VecFloat vRatioT(32767.0f / range);

    // The next key is loaded while the current one is compressed; the last one is compressed
    // after the loop.
    Quaternion q = *qParam;
    Vector4 t = *tParam;
    qParam += stride;
    tParam += stride;

    --n;
    for (int i = 0; i < n; ++i)
    {
        Quaternion qNext = *qParam;
        Vector4 tNext = *tParam;
        qParam += stride;
        tParam += stride;

        q = q * vRatioQ;

#line 508
        XCORE_ASSERT(t.GetX()< range && t.GetX()> -range);
        XCORE_ASSERT(t.GetY()< range && t.GetY()> -range);
        XCORE_ASSERT(t.GetZ()< range && t.GetZ()> -range);

        // q and -q are the same rotation.
        q = (q.GetW() < vZero) ? q * vMinusOne : q;
        t = t * vRatioT;

        vQ->data[0] = (short)q.GetX();
        vQ->data[1] = (short)q.GetY();
        vQ->data[2] = (short)q.GetZ();
        vT->t[0] = (short)t.GetX();
        vT->t[1] = (short)t.GetY();
        vT->t[2] = (short)t.GetZ();
        ++vQ;
        ++vT;

        q = qNext;
        t = tNext;
    }

    q = q * vRatioQ;

#line 531
    XCORE_ASSERT(t.GetX()< range && t.GetX()> -range);
    XCORE_ASSERT(t.GetY()< range && t.GetY()> -range);
    XCORE_ASSERT(t.GetZ()< range && t.GetZ()> -range);

    q = (q.GetW() < vZero) ? q * vMinusOne : q;
    t = t * vRatioT;

    vQ->data[0] = (short)q.GetX();
    vQ->data[1] = (short)q.GetY();
    vQ->data[2] = (short)q.GetZ();
    vT->t[0] = (short)t.GetX();
    vT->t[1] = (short)t.GetY();
    vT->t[2] = (short)t.GetZ();
}

/**
  \brief Quantizes a translation of (-range, range) to its x, y and z as shorts.
  \param vRatio  The short range (32767).
*/
// 0x82DFF238
inline void TransCompress(const rw::math::vpu::Vector4 &tParam, tTransCompressed *__restrict v, float range, const rw::math::vpu::VecFloat &vRatio)
{
    using namespace rw::math::vpu;

    VecFloat vRange(range);
    Vector4 t = tParam;

#line 555
    XCORE_ASSERT(t.GetX()< range && t.GetX()> -range);
    XCORE_ASSERT(t.GetY()< range && t.GetY()> -range);
    XCORE_ASSERT(t.GetZ()< range && t.GetZ()> -range);

    t = t * (vRatio / vRange);

    v->t[0] = (short)t.GetX();
    v->t[1] = (short)t.GetY();
    v->t[2] = (short)t.GetZ();
}

/**
  \brief Unpacks n translations TransCompress packed (w is 1).
*/
// 0x82DF7270
inline void TransDecompress(int n, const tTransCompressed *__restrict vParam, rw::math::vpu::Vector4 *__restrict tParam, float range)
{
    using namespace rw::math::vpu;

    VecFloat scale(range * (1.0f / 32767.0f));

    for (int i = 0; i < n; ++i)
    {
        *tParam = Vector4(vParam->t[0], vParam->t[1], vParam->t[2], 1.0f) * scale;
        tParam->SetW(1.0f);
        ++vParam;
        ++tParam;
    }
}

/**
  \brief Packs a unit quaternion into 32 bits: the yaw (11 bits) and pitch (10 bits) of its axis
         and the length of its x, y and z (11 bits), w being rebuilt as the positive root.
*/
// 0x82E866C0
inline void QuatCompress(const rw::math::vpu::Quaternion &q, unsigned int &qcomp)
{
    using namespace rw::math::vpu;

    const VecFloat zero(0.0f);
    const VecFloat half(0.5f);
    const VecFloat epsilon(0.00001f);
    const VecFloat max11Bits(2047.0f);
    const VecFloat max10Bits(1023.0f);
    const VecFloat pi(rw::math::fpu::PI);
    const VecFloat twoPi(rw::math::fpu::TWO_PI);
    const VecFloat halfPi(rw::math::fpu::HALF_PI);

    VecFloat x = q.GetX();
    VecFloat y = q.GetY();
    VecFloat z = q.GetZ();
    VecFloat w = q.GetW();

    // q and -q are the same rotation: take the one with a positive w.
    if (w < zero)
    {
        x = -x;
        y = -y;
        z = -z;
    }

    VecFloat length = Sqrt(x * x + y * y + z * z);
    VecFloat yaw = zero;
    VecFloat pitch = zero;

    if (length > epsilon)
    {
        pitch = ASin(z / length);
        yaw = ATan2(y, x);
    }

    unsigned int yawI = (unsigned int)Min(max11Bits, Max(zero, (yaw + pi) / twoPi * max11Bits + half));
    unsigned int pitchI = (unsigned int)Min(max10Bits, Max(zero, (pitch + halfPi) / pi * max10Bits + half));
    unsigned int lengthI = (unsigned int)Min(max11Bits, Max(zero, length * max11Bits + half));

    qcomp = (((yawI << 10) | pitchI) << 11) | lengthI;
}

/**
  \brief Unpacks a quaternion QuatCompress packed.
*/
// 0x8284CBF0
inline void QuatDecompress(unsigned int qcomp, rw::math::vpu::Quaternion &q)
{
    using namespace rw::math::vpu;

    unsigned int yawI = (qcomp >> 21) & 0x7FF;
    unsigned int pitchI = (qcomp >> 11) & 0x3FF;
    unsigned int lengthI = qcomp & 0x7FF;

    float length = lengthI * (1.0f / 2047.0f);

    // (sin(yaw), cos(yaw), sin(pitch), cos(pitch))
    Vector4 result = AnimSinCos2(yawI * (rw::math::fpu::TWO_PI / 2047.0f) - rw::math::fpu::PI,
                                 pitchI * (rw::math::fpu::PI / 1023.0f) - rw::math::fpu::HALF_PI);

    float cosPitch = result.GetW();
    Vector4 scaled = result * length;
    Vector4 xy = scaled * cosPitch;

    q = Quaternion(xy.GetY(), xy.GetX(), scaled.GetZ(), Sqrt(VecFloat(1.0f - length * length)));
}

} // namespace Anim

#endif // ANIM_SHARED_QUATCOMPRESS_H
