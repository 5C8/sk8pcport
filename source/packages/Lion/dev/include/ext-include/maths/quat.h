// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cQuat: Lion's quaternion.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "ext-include/maths/vector.h"  // cVector
#include "vector.h"  // U128
class cMatrix;

#ifndef EXT_INCLUDE_MATHS_QUAT_H
#define EXT_INCLUDE_MATHS_QUAT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/maths/qtrig.h"    // qacosf, qsinf, qsqrtf

/// Quaternion of four floats in a U128 (x, y, z, w).
class cQuat
{
public:
    U128 q;

    // 0x831DF660: leaves the components unset.
    cQuat()
    {
    }

    // 0x831DF668
    float GetX() const
    {
        return reinterpret_cast<const float *>(q.v)[0];
    }

    // 0x831DF670
    void SetX(const float aX)
    {
        reinterpret_cast<float *>(q.v)[0] = aX;
    }

    // 0x831DF678
    float GetY() const
    {
        return reinterpret_cast<const float *>(q.v)[1];
    }

    // 0x831DF680
    void SetY(const float aY)
    {
        reinterpret_cast<float *>(q.v)[1] = aY;
    }

    // 0x831DF688
    float GetZ() const
    {
        return reinterpret_cast<const float *>(q.v)[2];
    }

    // 0x831DF690
    void SetZ(const float aZ)
    {
        reinterpret_cast<float *>(q.v)[2] = aZ;
    }

    // 0x831DF698
    float GetW() const
    {
        return reinterpret_cast<const float *>(q.v)[3];
    }

    // 0x831DF6A0
    void SetW(const float aW)
    {
        reinterpret_cast<float *>(q.v)[3] = aW;
    }

    // 0x831DF6A8
    void Set(const float aX, const float aY, const float aZ, const float aW)
    {
        SetX(aX);
        SetY(aY);
        SetZ(aZ);
        SetW(aW);
    }

    void BuildZero();

    // 0x831F2F78: no rotation.
    void BuildIdentity()
    {
        Set(0.0f, 0.0f, 0.0f, 1.0f);
    }

    void Build(const cVector &, const float);

    void Build(const cVector &);

    cQuat operator+(const cQuat) const;

    cQuat &operator+=(const cQuat);

    cQuat operator-(const cQuat) const;

    cQuat &operator-=(const cQuat);

    cQuat operator*(const cQuat) const;

    cQuat operator*(const float) const;

    cQuat &operator*=(const float);

    cQuat &operator=(const cQuat);

    void Lerp(const cQuat, const cQuat, float);

    // 0x831DF6C0: spherical interpolation along the shorter arc (linear when the two are within
    // acos(0.999999) of each other).
    void Slerp(const cQuat aFrom, const cQuat aTo, float aWeight)
    {
        float cosOmega = aFrom.GetX() * aTo.GetX() + aFrom.GetY() * aTo.GetY() + aFrom.GetZ() * aTo.GetZ() + aFrom.GetW() * aTo.GetW();
        bool flip;

        if (cosOmega < 0.0f)
        {
            cosOmega = -cosOmega;
            flip = true;
        }
        else
        {
            flip = false;
        }

        float scaleFrom;
        float scaleTo;

        if (cosOmega <= 0.999999f)
        {
            const float omega = qacosf(cosOmega);
            const float recipSinOmega = 1.0f / qsinf(omega);

            scaleFrom = qsinf((1.0f - aWeight) * omega) * recipSinOmega;
            scaleTo = qsinf(omega * aWeight) * recipSinOmega;
        }
        else
        {
            scaleFrom = 1.0f - aWeight;
            scaleTo = aWeight;
        }

        if (flip)
        {
            scaleTo = -scaleTo;
        }

        SetX(aFrom.GetX() * scaleFrom + aTo.GetX() * scaleTo);
        SetY(aFrom.GetY() * scaleFrom + aTo.GetY() * scaleTo);
        SetZ(aFrom.GetZ() * scaleFrom + aTo.GetZ() * scaleTo);
        SetW(aFrom.GetW() * scaleFrom + aTo.GetW() * scaleTo);
    }

    // 0x831E2F78: the rotation matrix of this (unit) quaternion, no translation.
    void ToMatrix(cMatrix &aMatrix) const
    {
        const float x2 = GetX() * 2.0f;
        const float y2 = GetY() * 2.0f;
        const float z2 = GetZ() * 2.0f;
        const float xx = GetX() * x2;
        const float xy = GetY() * x2;
        const float xz = GetZ() * x2;
        const float yy = GetY() * y2;
        const float yz = GetZ() * y2;
        const float zz = GetZ() * z2;
        const float wx = GetW() * x2;
        const float wy = GetW() * y2;
        const float wz = GetW() * z2;

        aMatrix.xa.Set(1.0f - (zz + yy), xy - wz, xz + wy);
        aMatrix.ya.Set(xy + wz, 1.0f - (zz + xx), yz - wx);
        aMatrix.za.Set(xz - wy, yz + wx, 1.0f - (yy + xx));
        aMatrix.wa.Set(0.0f, 0.0f, 0.0f, 1.0f);
    }

    // 0x831DF860: the quaternion of a rotation matrix, from its largest diagonal combination (the
    // numerically safest of the four solutions).
    void FromMatrix(const cMatrix &aMatrix)
    {
        const float m00 = aMatrix.xa.GetX();
        const float m11 = aMatrix.ya.GetY();
        const float m22 = aMatrix.za.GetZ();
        const float traceX = ((m00 + 1.0f) - m11) - m22;
        const float traceW = ((m22 + m11) + m00) + 1.0f;
        const float traceY = ((1.0f - m00) + m11) - m22;
        const float traceZ = ((1.0f - m00) - m11) + m22;
        float largest = traceX;

        if (traceY > largest)
        {
            largest = traceY;
        }

        if (traceZ > largest)
        {
            largest = traceZ;
        }

        if (traceW > largest)
        {
            largest = traceW;
        }

        if (largest == traceW)
        {
            const float scale = traceW * 4.0f;
            const float recipRoot = 1.0f / qsqrtf(scale);

            SetX((aMatrix.za.GetY() - aMatrix.ya.GetZ()) * recipRoot);
            SetY((aMatrix.xa.GetZ() - aMatrix.za.GetX()) * recipRoot);
            SetZ((aMatrix.ya.GetX() - aMatrix.xa.GetY()) * recipRoot);
            SetW(qsqrtf(scale) * 0.25f);
        }
        else if (largest == traceX)
        {
            const float scale = traceX * 4.0f;
            const float recipRoot = 1.0f / qsqrtf(scale);

            SetX(qsqrtf(scale) * 0.25f);
            SetY((aMatrix.ya.GetX() + aMatrix.xa.GetY()) * recipRoot);
            SetZ((aMatrix.za.GetX() + aMatrix.xa.GetZ()) * recipRoot);
            SetW((aMatrix.za.GetY() - aMatrix.ya.GetZ()) * recipRoot);
        }
        else if (largest == traceY)
        {
            const float scale = traceY * 4.0f;
            const float recipRoot = 1.0f / qsqrtf(scale);

            SetX((aMatrix.ya.GetX() + aMatrix.xa.GetY()) * recipRoot);
            SetY(qsqrtf(scale) * 0.25f);
            SetZ((aMatrix.za.GetY() + aMatrix.ya.GetZ()) * recipRoot);
            SetW((aMatrix.xa.GetZ() - aMatrix.za.GetX()) * recipRoot);
        }
        else
        {
            const float scale = traceZ * 4.0f;
            const float recipRoot = 1.0f / qsqrtf(scale);

            SetX((aMatrix.za.GetX() + aMatrix.xa.GetZ()) * recipRoot);
            SetY((aMatrix.za.GetY() + aMatrix.ya.GetZ()) * recipRoot);
            SetZ(qsqrtf(scale) * 0.25f);
            SetW((aMatrix.ya.GetX() - aMatrix.xa.GetY()) * recipRoot);
        }
    }

    cVector Apply(const cVector &) const;

    float Dot(const cQuat) const;

    void Invert();

    void Mul(const cQuat, const cQuat);

    cQuat &Normalise();

    float Length() const;

    float RecipLength() const;

    float SquaredLength() const;
};

#include "ext-include/maths/c/quat_c.inl"

#endif // EXT_INCLUDE_MATHS_QUAT_H
