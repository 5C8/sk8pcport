// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine colour types: RGBA32 (four floats in a VMX vector) and RGBA8 (packed 8-bit
/// components, red in the top byte).

#ifndef RENDERENGINE_TYPES_H
#define RENDERENGINE_TYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/vector4.h"

namespace renderengine {

/// A floating-point colour: red, green, blue and alpha in the x, y, z and w lanes of a Vector4.
class RGBA32 : public rw::math::vpu::Vector4
{
public:
    // 0x827F0578
    RGBA32(float red, float green, float blue, float alpha)
    : rw::math::vpu::Vector4(red, green, blue, alpha)
    {
    }

    // 0x82A22ED0
    const rw::math::vpu::VecFloatRefX Red() const
    {
        return rw::math::vpu::VecFloatRefX(const_cast<RGBA32 *>(this)->mV);
    }

    // 0x82EF4D40
    rw::math::vpu::VecFloatRefX Red()
    {
        return rw::math::vpu::VecFloatRefX(mV);
    }

    // 0x82A22EE0
    const rw::math::vpu::VecFloatRefY Green() const
    {
        return rw::math::vpu::VecFloatRefY(const_cast<RGBA32 *>(this)->mV);
    }

    // 0x82EF4D50
    rw::math::vpu::VecFloatRefY Green()
    {
        return rw::math::vpu::VecFloatRefY(mV);
    }

    // 0x82A22EF0
    const rw::math::vpu::VecFloatRefZ Blue() const
    {
        return rw::math::vpu::VecFloatRefZ(const_cast<RGBA32 *>(this)->mV);
    }

    // 0x82EF4D60
    rw::math::vpu::VecFloatRefZ Blue()
    {
        return rw::math::vpu::VecFloatRefZ(mV);
    }

    // 0x82A22F00
    const rw::math::vpu::VecFloatRefW Alpha() const
    {
        return rw::math::vpu::VecFloatRefW(const_cast<RGBA32 *>(this)->mV);
    }

    // 0x827FF800
    rw::math::vpu::VecFloatRefW Alpha()
    {
        return rw::math::vpu::VecFloatRefW(mV);
    }
};

/// A colour packed into 32 bits: red in bits 24-31, green 16-23, blue 8-15, alpha 0-7 (the reverse
/// of rw::RGBA, which keeps red in the low byte).
class RGBA8
{
public:
    static const unsigned int RedShift = 24;
    static const unsigned int GreenShift = 16;
    static const unsigned int BlueShift = 8;
    static const unsigned int AlphaShift = 0;
private:
    unsigned int m_rgba;

public:
    RGBA8(const rw::math::vpu::Vector3 &);

    RGBA8(const rw::math::vpu::Vector4 &);

    // 0x82EE3130
    RGBA8(const rw::RGBA &rgba)
    {
        // Repack: rw::RGBA has red in the low byte, RGBA8 in the high byte.
        m_rgba = ((unsigned int)rgba.GetRed() << RedShift) | ((unsigned int)rgba.GetGreen() << GreenShift)
               | ((unsigned int)rgba.GetBlue() << BlueShift) | ((unsigned int)rgba.GetAlpha() << AlphaShift);
    }

    // 0x82EE3110
    RGBA8(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
    : m_rgba(((unsigned int)r << RedShift) | ((unsigned int)g << GreenShift) | ((unsigned int)b << BlueShift)
             | ((unsigned int)a << AlphaShift))
    {
    }

    RGBA8();

    // 0x83957F08
    unsigned char GetRed() const
    {
        return (unsigned char)(m_rgba >> RedShift);
    }

    void SetRed(unsigned char);

    // 0x83957F10
    unsigned char GetGreen() const
    {
        return (unsigned char)(m_rgba >> GreenShift);
    }

    void SetGreen(unsigned char);

    // 0x83957F20
    unsigned char GetBlue() const
    {
        return (unsigned char)(m_rgba >> BlueShift);
    }

    void SetBlue(unsigned char);

    // 0x83957F30
    unsigned char GetAlpha() const
    {
        return (unsigned char)(m_rgba >> AlphaShift);
    }

    void SetAlpha(unsigned char);

    // 0x83957F40
    bool operator==(const RGBA8 &other) const
    {
        return m_rgba == other.m_rgba;
    }

    unsigned int GetValue() const;
};

} // namespace renderengine

#endif // RENDERENGINE_TYPES_H
