// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Colour space conversions: HSV to real RGB and back, 8 bit RGB to 8 bit YUV (YCbCr) and back.

#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/math/fpu/scalar.h"
#include "rw/graphics/imageoperate/argb.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts an HSV colour to real RGB.

  The hue is first brought into [0, 360) degrees, and saturation and value (percentages) are
  scaled and clamped to [0, 1]. Without saturation the colour is the grey of the value; otherwise
  the hue picks one of six 60 degree sectors of the colour hexagon, in which one component is the
  value, one is the minimum value * (1 - saturation), and the third moves linearly between them:

  sector  hue (degrees)   red      green    blue
  0       0 to 60         value    rising   minimum
  1       60 to 120       falling  value    minimum
  2       120 to 180      minimum  value    rising
  3       180 to 240      minimum  falling  value
  4       240 to 300      rising   minimum  value
  5       300 to 360      value    minimum  falling

  \param out  Receives the RGB colour, each component in [0, 1].
  \param in   The HSV colour: hue in degrees (any angle), saturation and value in percent.
*/
// 0x8345BD50
void HSVToRGB(RwRGBRealTag *out, const rw::graphics::RwHSV &in)
{

    rwASSERT(out != NULL);

    // Bring the hue into [0, 360).
    float hue = static_cast<float>(in.hue);
    while (hue < 0.0f)
    {
        hue += 360.0f;
    }
    while (hue >= 360.0f)
    {
        hue -= 360.0f;
    }

    const float saturation = rw::math::fpu::Clamp(static_cast<float>(in.saturation) * 0.01f, 0.0f, 1.0f);
    const float value = rw::math::fpu::Clamp(static_cast<float>(in.value) * 0.01f, 0.0f, 1.0f);

    if (saturation <= 0.0f)    // no saturation: the grey of the value
    {
        out->red = value;
        out->green = value;
        out->blue = value;
    }
    else
    {
        // The sector of the colour hexagon (0 to 5) and the position inside it.
        hue *= 1.0f / 60.0f;
        const int sector = rw::math::fpu::IntFloor(hue);
        const float fraction = hue - static_cast<float>(sector);

        // The component at its minimum, the one falling from value to minimum over the sector and
        // the one rising from minimum to value.
        const float minimum = (1.0f - saturation) * value;
        const float falling = (1.0f - fraction * saturation) * value;
        const float rising = (1.0f - (1.0f - fraction) * saturation) * value;

        switch (sector)
        {
            case 0:    // red to yellow
                out->red = value;
                out->green = rising;
                out->blue = minimum;
                break;

            case 1:    // yellow to green
                out->red = falling;
                out->green = value;
                out->blue = minimum;
                break;

            case 2:    // green to cyan
                out->red = minimum;
                out->green = value;
                out->blue = rising;
                break;

            case 3:    // cyan to blue
                out->red = minimum;
                out->green = falling;
                out->blue = value;
                break;

            case 4:    // blue to magenta
                out->red = rising;
                out->green = minimum;
                out->blue = value;
                break;

            case 5:    // magenta to red
                out->red = value;
                out->green = minimum;
                out->blue = falling;
                break;

            default:
                rwASSERTM(0, ("Hue angle too large: %f.", hue));
                break;
        }
    }
}

/**
  \brief Converts a real RGB colour to HSV.

  The value is the largest component and the saturation the spread of the components relative to
  it; the hue (only when there is saturation) is the angle on the colour hexagon, measured from the
  sector of the largest component. Black has saturation 0, and a colour without saturation hue 0.
  All three are rounded down to whole degrees and percent (the inverse of HSVToRGB up to that
  rounding).

  \param out  Receives the HSV colour: hue in [0, 360) degrees, saturation and value in percent.
  \param in   The RGB colour, each component in [0, 1].
*/
// 0x8345C010
void RGBToHSV(rw::graphics::RwHSV *out, const RwRGBRealTag &in)
{

    rwASSERT(out != NULL);

    float hue = 0.0f;
    const float max = rw::math::fpu::Max(in.red, in.green, in.blue);
    const float min = rw::math::fpu::Min(in.red, in.green, in.blue);
    const float delta = max - min;
    const float saturation = (max != 0.0f) ? delta / max : 0.0f;

    if (saturation > 0.0f)
    {
        // With saturation the components differ. The hue is measured in sixths of the circle (0 is
        // red, 2 green, 4 blue) from the largest component; where two components equal max, the
        // first of red, green, blue decides.

        rwASSERT(delta > 0.0f);

        if (in.red >= max)
        {
            // Between yellow and magenta.
            hue = (in.green - in.blue) / delta;
        }
        else if (in.green >= max)
        {
            // Between cyan and yellow.
            hue = (in.blue - in.red) / delta + 2.0f;
        }
        else if (in.blue >= max)
        {
            // Between magenta and cyan.
            hue = (in.red - in.green) / delta + 4.0f;
        }
        else
        {
            rwASSERTM(0, ("max should refer to the max of the rgb specified. max=%f, rgb=[%f, %f, %f]", max, in.red, in.green, in.blue));
        }

        hue *= 60.0f;
        if (hue < 0.0f)
        {
            hue += 360.0f;
        }
    }

    out->hue = rw::math::fpu::IntFloor(hue);
    out->saturation = rw::math::fpu::IntFloor(saturation * 100.0f);
    out->value = rw::math::fpu::IntFloor(max * 100.0f);
}

/**
  \brief Converts an 8 bit RGB colour to 8 bit YUV (ITU-R BT.601 studio range: Y from 16 to 235,
         Cb and Cr from 16 to 240), in 8.8 fixed point with rounding.

  Y  = ((66 R + 129 G + 25 B + 128) >> 8) + 16
  Cb = ((-38 R - 74 G + 112 B + 128) >> 8) + 128
  Cr = ((112 R - 94 G - 18 B + 128) >> 8) + 128

  The coefficients are the BT.601 matrix scaled by 256, Y by 219 / 255 and the chroma by 224 / 255
  (the studio range).

  \param out  Receives the YUV colour.
  \param in   The RGB colour.
*/
// 0x83445298
void RGBToYUV(rw::graphics::RwYUV *out, const RwRGBTag &in)
{

    rwASSERT(out != NULL);

    out->Y = static_cast<unsigned char>(((66 * in.red + 129 * in.green + 25 * in.blue + 128) >> 8) + 16);
    out->Cb = static_cast<unsigned char>(((-38 * in.red - 74 * in.green + 112 * in.blue + 128) >> 8) + 128);
    out->Cr = static_cast<unsigned char>(((112 * in.red - 94 * in.green - 18 * in.blue + 128) >> 8) + 128);
}

// The original has YUVToRGB on line 234 (its assert passes __LINE__ 236).












/**
  \brief Converts an 8 bit YUV colour (ITU-R BT.601 studio range) to 8 bit RGB, in 8.8 fixed point
         with rounding; each component is clamped to [0, 255].

  With C = 298 (Y - 16), D = Cb - 128 and E = Cr - 128 (298 = 256 * 255 / 219):
  R = clamp((C + 409 E + 128) >> 8)
  G = clamp((C - 100 D - 208 E + 128) >> 8)
  B = clamp((C + 516 D + 128) >> 8)

  \param out  Receives the RGB colour.
  \param in   The YUV colour.
*/
// 0x8346E068
void YUVToRGB(RwRGBTag *out, const rw::graphics::RwYUV &in)
{

    rwASSERT(out != NULL);

    const int y = in.Y - 16;
    const int cb = in.Cb - 128;
    const int cr = in.Cr - 128;

    out->red = static_cast<unsigned char>(rw::math::fpu::Clamp((298 * y + 409 * cr + 128) >> 8, 0, 255));
    out->green = static_cast<unsigned char>(rw::math::fpu::Clamp((298 * y - 100 * cb - 208 * cr + 128) >> 8, 0, 255));
    out->blue = static_cast<unsigned char>(rw::math::fpu::Clamp((298 * y + 516 * cb + 128) >> 8, 0, 255));
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
