// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate colour conversions: HSV to real RGB and back, 8 bit RGB to YUV and back.

#ifndef RW_GRAPHICS_IMAGEOPERATE_ARGB_H
#define RW_GRAPHICS_IMAGEOPERATE_ARGB_H

#if defined _MSC_VER
    #pragma once
#endif

struct RwRGBTag;
struct RwRGBRealTag;

namespace rw {
namespace graphics {

/// A colour as hue (degrees, 0 to 360), saturation and value (percent, 0 to 100); value is also
/// called brightness.
struct RwHSV
{
    int hue;
    int saturation;
    union
    {
        int value;
        int brightness;
    };
};

/// A colour as 8 bit YCbCr (ITU-R BT.601 studio range: Y from 16, Cb and Cr centred on 128); Cb and
/// Cr are also called U and V.
struct RwYUV
{
    unsigned char Y;
    union
    {
        unsigned char Cb;
        unsigned char U;
    };
    union
    {
        unsigned char Cr;
        unsigned char V;
    };
};

/// A colour as hue, saturation and lightness.
struct RwHLS
{
    float hue;
    float saturation;
    float lightness;
};

/// A 16 bit luminance texel.
struct RwL16
{
    unsigned short luminescence;
};

/// An 8 bit luminance texel.
struct RwL8
{
    unsigned char luminescence;
};

namespace imageoperate {

void HSVToRGB(RwRGBRealTag *out, const rw::graphics::RwHSV &in);

void RGBToHSV(rw::graphics::RwHSV *out, const RwRGBRealTag &in);

void RGBToYUV(rw::graphics::RwYUV *out, const RwRGBTag &in);

void YUVToRGB(RwRGBTag *out, const rw::graphics::RwYUV &in);

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_ARGB_H
