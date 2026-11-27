// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cVector: Lion's four-component vector.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include <xtl.h>  // sqrtf

#ifndef EXT_INCLUDE_MATHS_VECTOR_H
#define EXT_INCLUDE_MATHS_VECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

/// game types.
struct S128
{
    int v[4];
};

/// Lion particle system types (LionREC.lib).
struct U128
{
    unsigned int v[4];
};

/// Four floats in a U128 (x, y, z, w); most operations use only x, y and z.
class cVector
{
public:
    U128 q;

    // 0x831E4740
    cVector(const float aX, const float aY, const float aZ, const float aW)
    {
        Set(aX, aY, aZ, aW);
    }

    // 0x831CF8D8: w is cleared.
    cVector(const float aX, const float aY, const float aZ)
    {
        Set(aX, aY, aZ);
    }

    // 0x831D59C0: leaves the components unset.
    cVector()
    {
    }

    // 0x831CF988
    cVector &operator=(const cVector &aVec)
    {
        SetX(aVec.GetX());
        SetY(aVec.GetY());
        SetZ(aVec.GetZ());
        SetW(aVec.GetW());
        return *this;
    }

    // 0x831CF898
    float GetX() const
    {
        return reinterpret_cast<const float *>(q.v)[0];
    }

    // 0x831CF8A0
    void SetX(const float aX)
    {
        reinterpret_cast<float *>(q.v)[0] = aX;
    }

    // 0x831CF8A8
    float GetY() const
    {
        return reinterpret_cast<const float *>(q.v)[1];
    }

    // 0x831CF8B0
    void SetY(const float aY)
    {
        reinterpret_cast<float *>(q.v)[1] = aY;
    }

    // 0x831CF8B8
    float GetZ() const
    {
        return reinterpret_cast<const float *>(q.v)[2];
    }

    // 0x831CF8C0
    void SetZ(const float aZ)
    {
        reinterpret_cast<float *>(q.v)[2] = aZ;
    }

    // 0x831CF8C8
    float GetW() const
    {
        return reinterpret_cast<const float *>(q.v)[3];
    }

    // 0x831CF8D0
    void SetW(const float aW)
    {
        reinterpret_cast<float *>(q.v)[3] = aW;
    }

    // 0x831DF0E0: w is cleared.
    void Set(const float aX, const float aY, const float aZ)
    {
        SetX(aX);
        SetY(aY);
        SetZ(aZ);
        SetW(0.0f);
    }

    // 0x831D7C80
    void Set(const float aX, const float aY, const float aZ, const float aW)
    {
        SetX(aX);
        SetY(aY);
        SetZ(aZ);
        SetW(aW);
    }

    operator void *() const;

    bool operator!() const;

    // 0x831DF140: x, y, z (w cleared).
    cVector operator-(const cVector &aVec) const
    {
        return cVector(GetX() - aVec.GetX(), GetY() - aVec.GetY(), GetZ() - aVec.GetZ());
    }

    cVector operator-() const;

    bool operator!=(const cVector &) const;

    // 0x831DF100: x, y and z.
    bool operator==(const cVector &aVec) const
    {
        return GetX() == aVec.GetX() && GetY() == aVec.GetY() && GetZ() == aVec.GetZ();
    }

    bool operator<(const float) const;

    bool operator<(const cVector &) const;

    bool operator>(const float) const;

    bool operator>(const cVector &) const;

    // 0x831E4758: x, y, z (w cleared).
    cVector operator+(const cVector &aVec) const
    {
        return cVector(GetX() + aVec.GetX(), GetY() + aVec.GetY(), GetZ() + aVec.GetZ());
    }

    // 0x831CF918: x, y, z.
    cVector &operator+=(const cVector &aVec)
    {
        SetX(GetX() + aVec.GetX());
        SetY(GetY() + aVec.GetY());
        SetZ(GetZ() + aVec.GetZ());
        return *this;
    }

    // 0x831EDBF0: x, y, z.
    cVector &operator-=(const cVector &aVec)
    {
        SetX(GetX() - aVec.GetX());
        SetY(GetY() - aVec.GetY());
        SetZ(GetZ() - aVec.GetZ());
        return *this;
    }

    cVector operator*(const cVector &) const;

    // 0x831CF950: x, y, z (w cleared).
    cVector operator*(const float aScale) const
    {
        return cVector(GetX() * aScale, GetY() * aScale, GetZ() * aScale);
    }

    // 0x831E93D0: x, y, z.
    cVector &operator*=(const float aScale)
    {
        SetX(GetX() * aScale);
        SetY(GetY() * aScale);
        SetZ(aScale * GetZ());
        return *this;
    }

    cVector operator/(const float) const;

    // 0x831F2D80: x, y, z, multiplied by the reciprocal.
    cVector &operator/=(const float aDivisor)
    {
        const float recip = 1.0f / aDivisor;
        SetX(GetX() * recip);
        SetY(GetY() * recip);
        SetZ(GetZ() * recip);
        return *this;
    }

    float operator%(const cVector &) const;

    // 0x831DF180: x, y, z.
    void Add(const cVector &aA, const cVector &aB)
    {
        SetX(aA.GetX() + aB.GetX());
        SetY(aA.GetY() + aB.GetY());
        SetZ(aA.GetZ() + aB.GetZ());
    }

    // 0x831D6270: x, y, z.
    void Sub(const cVector &aA, const cVector &aB)
    {
        SetX(aA.GetX() - aB.GetX());
        SetY(aA.GetY() - aB.GetY());
        SetZ(aA.GetZ() - aB.GetZ());
    }

    // 0x831EDC60: x, y, z.
    void Mul(const cVector &aVec, const float aScale)
    {
        SetX(aVec.GetX() * aScale);
        SetY(aVec.GetY() * aScale);
        SetZ(aVec.GetZ() * aScale);
    }

    // 0x831E93F8: x, y, z, component by component.
    void Mul(const cVector &aA, const cVector &aB)
    {
        SetX(aA.GetX() * aB.GetX());
        SetY(aA.GetY() * aB.GetY());
        SetZ(aA.GetZ() * aB.GetZ());
    }

    void Div(const cVector &, const float);

    // 0x831CF8F8
    void Zero()
    {
        Set(0.0f, 0.0f, 0.0f, 0.0f);
    }

    // 0x831D6248: x, y, z.
    float Dot(const cVector &aVec) const
    {
        return GetX() * aVec.GetX() + GetY() * aVec.GetY() + GetZ() * aVec.GetZ();
    }

    // 0x831EDC88: this = aA x aB (x, y, z; w unchanged).
    cVector &Cross(const cVector &aA, const cVector &aB)
    {
        SetX(aB.GetZ() * aA.GetY() - aB.GetY() * aA.GetZ());
        SetY(aB.GetX() * aA.GetZ() - aA.GetX() * aB.GetZ());
        SetZ(aA.GetX() * aB.GetY() - aB.GetX() * aA.GetY());
        return *this;
    }

    // 0x831D62A8
    float Length() const
    {
        return sqrtf(SquaredLength());
    }

    // 0x831EDCE0: 1 / Length(), or 0 for a zero vector.
    float RecipLength() const
    {
        float length = Length();
        if (length != 0.0f)
            length = 1.0f / length;
        return length;
    }

    // 0x831EDBD0
    float SquaredLength() const
    {
        return GetX() * GetX() + GetY() * GetY() + GetZ() * GetZ();
    }

    // 0x831EDD20: scales x, y, z to length 1 (a zero vector stays zero).
    cVector &Normalise()
    {
        const float recip = RecipLength();
        SetX(GetX() * recip);
        SetY(GetY() * recip);
        SetZ(GetZ() * recip);
        return *this;
    }

    void Min(const cVector &, const cVector &);

    void Max(const cVector &, const cVector &);

    // 0x831DF1B8: aFrom + (aTo - aFrom) * aWeight (x, y, z).
    void Lerp(const cVector &aFrom, const cVector &aTo, const float aWeight)
    {
        Add(aFrom, (aTo - aFrom) * aWeight);
    }

    // 0x831EDDD8: all four components.
    void Add4(const cVector &aA, const cVector &aB)
    {
        SetX(aA.GetX() + aB.GetX());
        SetY(aA.GetY() + aB.GetY());
        SetZ(aA.GetZ() + aB.GetZ());
        SetW(aA.GetW() + aB.GetW());
    }

    // 0x831D7C98: all four components.
    void Sub4(const cVector &aA, const cVector &aB)
    {
        SetX(aA.GetX() - aB.GetX());
        SetY(aA.GetY() - aB.GetY());
        SetZ(aA.GetZ() - aB.GetZ());
        SetW(aA.GetW() - aB.GetW());
    }

    // 0x831EDE20: all four components.
    void Mul4(const cVector &aVec, const float aScale)
    {
        SetX(aVec.GetX() * aScale);
        SetY(aVec.GetY() * aScale);
        SetZ(aVec.GetZ() * aScale);
        SetW(aVec.GetW() * aScale);
    }

    void Mul4(const cVector &, const cVector &);

    // 0x831E4798: (aTo - aFrom) * aWeight + aFrom, all four components.
    void Lerp4(const cVector &aFrom, const cVector &aTo, const float aWeight)
    {
        SetX((aTo.GetX() - aFrom.GetX()) * aWeight + aFrom.GetX());
        SetY((aTo.GetY() - aFrom.GetY()) * aWeight + aFrom.GetY());
        SetZ((aTo.GetZ() - aFrom.GetZ()) * aWeight + aFrom.GetZ());
        SetW((aTo.GetW() - aFrom.GetW()) * aWeight + aFrom.GetW());
    }

    // 0x831F5828: the four bytes of a packed colour, lowest byte into x, as 0..255 floats.
    void FromU32(const unsigned int aValue)
    {
        SetX((float)(int)(aValue & 0xFF));
        SetY((float)(int)((aValue >> 8) & 0xFF));
        SetZ((float)(int)((aValue >> 16) & 0xFF));
        SetW((float)(int)(aValue >> 24));
    }

    // 0x831F5890: packs x, y, z, w (truncated to integers) into bytes 0..3; the inverse of FromU32.
    // Written from x up: this order is the one that, inlined (cLionFog::GetFoggedRGBA), schedules as the binary.
    unsigned int ToU32() const
    {
        return ((int)GetX() & 0xFF) | (((int)GetY() & 0xFF) << 8) | (((int)GetZ() & 0xFF) << 16) | ((int)GetW() << 24);
    }
};

// 0x831EDC28: aVec * aScale (x, y, z; w cleared).
inline cVector operator*(const float aScale, const cVector &aVec)
{
    return cVector(aVec.GetX() * aScale, aVec.GetY() * aScale, aVec.GetZ() * aScale);
}

#include "ext-include/maths/c/vector_c.inl"

#endif // EXT_INCLUDE_MATHS_VECTOR_H
