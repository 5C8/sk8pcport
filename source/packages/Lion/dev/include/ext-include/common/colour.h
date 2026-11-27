// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cColour8: Lion's packed 32-bit RGBA colour.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
class cVector;  // ext-include/maths/vector.h, included below for the inline SetRGBA
#ifndef EXT_INCLUDE_COMMON_COLOUR_H
#define EXT_INCLUDE_COMMON_COLOUR_H

#if defined _MSC_VER
    #pragma once
#endif

/// Packed value of cColour8::BuildIdentity (0x80 in each channel).
#define COLOUR8_IDENTITY 0x80808080u

/// RGBA colour packed into 32 bits, one byte per channel (0..255 for 0..1).
class cColour8
{
public:
    enum
    {
        oneLog2 = 8,
        one = 255,
    };

private:
    unsigned int m_RGBA;

public:
    // 0x831D7CE0
    cColour8(const unsigned char aR, const unsigned char aG, const unsigned char aB, const unsigned char aA)
    {
        m_RGBA = (aA << 24) | (aB << 16) | (aG << 8) | aR;
    }

    // 0x831CE9D0: mid grey, the identity (see BuildIdentity).
    cColour8()
    {
        BuildIdentity();
    }

    // 0x831CD630: user-declared (the generator dropped it as implicit; dropped_copies.tsv), which makes
    // cColour8 passed by value through a copy in memory.
    cColour8(const cColour8 &aColour)
    {
        m_RGBA = aColour.m_RGBA;
    }

    // 0x831CD610
    ~cColour8()
    {
    }

    // 0x831CD618: 128 in every channel, the colour that leaves another unchanged when the two are
    // modulated (x2).
    void BuildIdentity()
    {
        m_RGBA = COLOUR8_IDENTITY;
    }

    // 0x831D7CF8
    unsigned int GetRGBA() const
    {
        return m_RGBA;
    }

    // 0x831CD640
    unsigned char GetR() const
    {
        return (unsigned char)m_RGBA;
    }

    // 0x831CD650
    unsigned char GetG() const
    {
        return (unsigned char)(m_RGBA >> 8);
    }

    // 0x831CD660
    unsigned char GetB() const
    {
        return (unsigned char)(m_RGBA >> 16);
    }

    // 0x831CD670
    unsigned char GetA() const
    {
        return (unsigned char)(m_RGBA >> 24);
    }

    // 0x831CD678
    void SetRGBA(const unsigned char aR, const unsigned char aG, const unsigned char aB, const unsigned char aA)
    {
        m_RGBA = (aA << 24) | (aB << 16) | (aG << 8) | aR;
    }

    void SetRGBA(const cVector &);

    // 0x831CD628
    void SetRGBA(const unsigned int aRGBA)
    {
        m_RGBA = aRGBA;
    }

    // 0x831D7D00
    void SetR(const unsigned char aR)
    {
        m_RGBA = (m_RGBA & 0xFFFFFF00) | aR;
    }

    // 0x831D7D10
    void SetG(const unsigned char aG)
    {
        m_RGBA = (m_RGBA & 0xFFFF00FF) | (aG << 8);
    }

    // 0x831D7D20
    void SetB(const unsigned char aB)
    {
        m_RGBA = (m_RGBA & 0xFF00FFFF) | (aB << 16);
    }

    // 0x831D7D30
    void SetA(const unsigned char aA)
    {
        m_RGBA = (m_RGBA & 0x00FFFFFF) | (aA << 24);
    }

    // 0x831DF210: per channel, clamped to 255.
    cColour8 operator+(const cColour8 aColour) const
    {
        int r = GetR() + aColour.GetR();
        int g = GetG() + aColour.GetG();
        int b = GetB() + aColour.GetB();
        int a = GetA() + aColour.GetA();

        if (r >= one)
        {
            r = one;
        }

        if (g >= one)
        {
            g = one;
        }

        if (b >= one)
        {
            b = one;
        }

        if (a >= one)
        {
            a = one;
        }

        return cColour8((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
    }

    cColour8 operator-(const cColour8) const;

    // 0x831EE988 (emitted in ParticleEmitter.obj): scaled by aScale (0..1), see operator*(unsigned char).
    cColour8 operator*(const float aScale) const
    {
        return cColour8(*this * (unsigned char)(char)(aScale * (float)one));
    }

    // 0x831DF2A0: per channel, scaled by aScale / 256 (clamped to 255).
    cColour8 operator*(const unsigned char aScale) const
    {
        int r = (unsigned int)(GetR() * aScale) >> oneLog2;
        int g = (unsigned int)(GetG() * aScale) >> oneLog2;
        int b = (unsigned int)(GetB() * aScale) >> oneLog2;
        int a = (unsigned int)(GetA() * aScale) >> oneLog2;

        if (r >= one)
        {
            r = one;
        }

        if (g >= one)
        {
            g = one;
        }

        if (b >= one)
        {
            b = one;
        }

        if (a >= one)
        {
            a = one;
        }

        return cColour8((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
    }

    // 0x831EDFE0 (emitted in ParticleEmitter.obj): modulated per channel (x / 256), clamped to 255.
    cColour8 operator*(const cColour8 aColour) const
    {
        int r = (unsigned int)(GetR() * aColour.GetR()) >> oneLog2;
        int g = (unsigned int)(GetG() * aColour.GetG()) >> oneLog2;
        int b = (unsigned int)(GetB() * aColour.GetB()) >> oneLog2;
        int a = (unsigned int)(GetA() * aColour.GetA()) >> oneLog2;

        if (r >= one)
        {
            r = one;
        }

        if (g >= one)
        {
            g = one;
        }

        if (b >= one)
        {
            b = one;
        }

        if (a >= one)
        {
            a = one;
        }

        return cColour8((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
    }

    // 0x831CD690: per channel, clamped to 255; returns a copy, not a reference.
    cColour8 operator+=(const cColour8 aColour)
    {
        int r = GetR() + aColour.GetR();
        int g = GetG() + aColour.GetG();
        int b = GetB() + aColour.GetB();
        int a = GetA() + aColour.GetA();

        if (r >= one)
        {
            r = one;
        }

        if (g >= one)
        {
            g = one;
        }

        if (b >= one)
        {
            b = one;
        }

        if (a >= one)
        {
            a = one;
        }

        SetRGBA((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
        return *this;
    }

    // 0x831E47F0: per channel, clamped to 0; returns a copy, not a reference.
    cColour8 operator-=(const cColour8 aColour)
    {
        int r = GetR() - aColour.GetR();
        int g = GetG() - aColour.GetG();
        int b = GetB() - aColour.GetB();
        int a = GetA() - aColour.GetA();

        if (r <= 0)
        {
            r = 0;
        }

        if (g <= 0)
        {
            g = 0;
        }

        if (b <= 0)
        {
            b = 0;
        }

        if (a <= 0)
        {
            a = 0;
        }

        SetRGBA((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
        return *this;
    }

    cColour8 operator*=(const unsigned char);

    // 0x831EE080 (emitted in ParticleEmitter.obj): modulated per channel (x / 256), clamped to 255; returns a
    // copy, not a reference.
    cColour8 operator*=(const cColour8 aColour)
    {
        int r = (unsigned int)(aColour.GetR() * GetR()) >> oneLog2;
        int g = (unsigned int)(aColour.GetG() * GetG()) >> oneLog2;
        int b = (unsigned int)(GetB() * aColour.GetB()) >> oneLog2;
        int a = (unsigned int)(aColour.GetA() * GetA()) >> oneLog2;

        if (r >= one)
        {
            r = one;
        }

        if (g >= one)
        {
            g = one;
        }

        if (b >= one)
        {
            b = one;
        }

        if (a >= one)
        {
            a = one;
        }

        SetRGBA((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
        return *this;
    }

    // 0x831D7D40: returns a copy, not a reference.
    cColour8 operator=(const cColour8 aColour)
    {
        m_RGBA = aColour.m_RGBA;
        return *this;
    }

    bool operator==(const cColour8);

    void Lerp(const cColour8, const cColour8, const unsigned char);

    // 0x831E2E80: aFrom * (1 - aWeight) + aTo * aWeight, the weight in 1/255 steps.
    void Lerp(const cColour8 aFrom, const cColour8 aTo, const float aWeight)
    {
        const unsigned char weight = (unsigned char)(aWeight * (float)one);

        *this = aFrom * (unsigned char)(one - weight) + aTo * weight;
    }
};

// cVector (defined after this header in the former global PDB type header) for the inline SetRGBA below.
#include "ext-include/maths/vector.h"

// 0x831DA8F8: each channel from 0..255 floats (x, y, z, w), truncated.
inline void cColour8::SetRGBA(const cVector &aColour)
{
    SetR((unsigned char)aColour.GetX());
    SetG((unsigned char)aColour.GetY());
    SetB((unsigned char)aColour.GetZ());
    SetA((unsigned char)aColour.GetW());
}

#include "ext-include/common/c/colour_c.inl"

#endif // EXT_INCLUDE_COMMON_COLOUR_H
