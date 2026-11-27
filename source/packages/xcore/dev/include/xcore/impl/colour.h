// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::tRGBA: a floating-point RGBA colour (renderengine::RGBA32) with named colours and
/// component-wise arithmetic.

#ifndef XCORE_IMPL_COLOUR_H
#define XCORE_IMPL_COLOUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/types.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"

namespace xcore {

/// A floating-point RGBA colour; components are normally in [0, 1].
struct tRGBA : public renderengine::RGBA32
{
    static const tRGBA kRed;
    static const tRGBA kBlue;
    static const tRGBA kYellow;
    static const tRGBA kPurple;
    static const tRGBA kGreen;
    static const tRGBA kOrange;
    static const tRGBA kBlack;
    static const tRGBA kWhite;
    static const tRGBA kGray;
    static const tRGBA kTransparent;
    static const tRGBA kMagenta;
    static const tRGBA kCyan;

    /**
      \brief A colour from its components.
      \param r  Red.
      \param g  Green.
      \param b  Blue.
      \param a  Alpha.
    */
    // 0x827F05D8
    tRGBA(float r, float g, float b, float a)
        : renderengine::RGBA32(r, g, b, a)
    {
    }

    /**
      \brief Opaque white.
    */
    // 0x827F05A0
    tRGBA()
        : renderengine::RGBA32(1.0f, 1.0f, 1.0f, 1.0f)
    {
    }

    void set(float, float, float, float);

    float bracket(float, float, float);

    void bracket(float, float);

    void saturate(float);

    float getIntensity() const;

    void blend(const tRGBA &, float);

    /**
      \brief Multiplies each component by the same component of c.
      \param c  The colour to modulate by.
      \return   This colour.
    */
    // 0x8383C160
    const tRGBA &operator*=(const tRGBA &c)
    {
        Red() *= c.Red();
        Green() *= c.Green();
        Blue() *= c.Blue();
        Alpha() *= c.Alpha();
        return *this;
    }

    const tRGBA &operator*=(float);

    /**
      \brief Adds c component by component.
      \param c  The colour to add.
      \return   This colour.
    */
    // 0x82F4C378
    const tRGBA &operator+=(const tRGBA &c)
    {
        Red() += c.Red();
        Green() += c.Green();
        Blue() += c.Blue();
        Alpha() += c.Alpha();
        return *this;
    }

    const tRGBA &operator-=(const tRGBA &);

    const tRGBA &operator/=(const tRGBA &);

    bool operator==(const tRGBA &);

    bool operator!=(const tRGBA &);

    /**
      \brief The component-wise sum of this colour and c.
    */
    // 0x82A23138
    tRGBA operator+(const tRGBA &c) const
    {
        return tRGBA(Red() + c.Red(), Green() + c.Green(), Blue() + c.Blue(), Alpha() + c.Alpha());
    }

    /**
      \brief The component-wise difference of this colour and c.
    */
    // 0x82A23240
    tRGBA operator-(const tRGBA &c) const
    {
        return tRGBA(Red() - c.Red(), Green() - c.Green(), Blue() - c.Blue(), Alpha() - c.Alpha());
    }

    /**
      \brief This colour with every component, alpha included, scaled by s.
    */
    // 0x82A232F0
    tRGBA operator*(const float s) const
    {
        return tRGBA(Red() * s, Green() * s, Blue() * s, Alpha() * s);
    }

    /**
      \brief The component-wise product of this colour and c (modulation).
    */
    // 0x83830A60
    tRGBA operator*(const tRGBA &c) const
    {
        return tRGBA(Red() * c.Red(), Green() * c.Green(), Blue() * c.Blue(), Alpha() * c.Alpha());
    }

    tRGBA operator/(const tRGBA &) const;
};

} // namespace xcore

#endif // XCORE_IMPL_COLOUR_H
