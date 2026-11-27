// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE colour picker widget: the colour wheel with intensity and contrast bars of the ICE editor.

#include "icewidgetcolorpicker.h"

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/icemath.h"  // ICE::Poly

// Screen position of the editor's main time bar (icecontroller.cpp).
extern const float MAIN_BAR_X;
extern const float MAIN_BAR_Y;

/// Number of hue segments the colour wheel is drawn with.
enum { kWheelSegments = 36 };

/**
  \brief A colour picker centred at (x, y) with every bar enabled and the selection at full value.
  \param x       Centre of the colour wheel on screen.
  \param y       Centre of the colour wheel on screen.
  \param radius  Radius of the colour wheel.
*/
// 0x83946660
ICEWidgetColorPicker::ICEWidgetColorPicker(float x, float y, float radius)
: mX(x),
  mY(y),
  mRadius(radius),
  mWheelPosX(0.5f),
  mWheelPosY(0.5f),
  mWheelPosZ(1.0f),
  mIntensityL(0.0f),
  mIntensityR(0.0f),
  mContrast(0.0f),
  mBarWidth(10.0f),
  mEnableLeft(true),
  mEnableRight(true),
  mEnableContrast(true),
  mDeltaY(0.0f)
{
}

/**
  \brief A colour picker of radius 50 to the right of the main time bar.
*/
// 0x839466C0
ICEWidgetColorPicker::ICEWidgetColorPicker()
: mX(MAIN_BAR_X + 500.0f),
  mY(MAIN_BAR_Y - 60.0f),
  mRadius(50.0f),
  mWheelPosX(0.5f),
  mWheelPosY(0.5f),
  mWheelPosZ(1.0f),
  mIntensityL(0.0f),
  mIntensityR(0.0f),
  mContrast(0.0f),
  mBarWidth(10.0f),
  mEnableLeft(true),
  mEnableRight(true),
  mEnableContrast(true),
  mDeltaY(0.0f)
{
}

/**
  \brief Draws the colour wheel and the enabled bars.
*/
// 0x8394B648
void ICEWidgetColorPicker::Render()
{
    RenderColorWheel(mWheelPosX, mWheelPosY, mWheelPosZ);
    if (mEnableLeft)
        RenderIntensityBar(mIntensityL, true);
    if (mEnableRight)
        RenderIntensityBar(mIntensityR, false);
    if (mEnableContrast)
        RenderContrastBar(mContrast);
}

/**
  \brief Height of the widget on screen.
  \return  The wheel's diameter, plus twice the bar width when the contrast bar is shown.
*/
// 0x83946750
float ICEWidgetColorPicker::GetRenderHeight()
{
    float height = mRadius * 2.0f;
    if (mEnableContrast)
        height += mBarWidth * 2.0f;
    return height;
}

/**
  \brief Draws the colour wheel at the brightness of the selected colour, and a cross of four ticks
         around the selected colour's position on it.
  \param x  Selected colour's x coordinate on the colour wheel.
  \param y  Selected colour's y coordinate on the colour wheel.
  \param z  Selected colour's value; a negative value is an inverted (darkening) colour.
*/
// 0x83946778
void ICEWidgetColorPicker::RenderColorWheel(float x, float y, float z)
{
    ICE::Poly poly;
    float hue;
    float saturation;
    float value;
    ICE::XYZ2HSV(x, y, z, hue, saturation, value);

    bool inverted = value < 0.0f;
    float brightness = ICE::Abs(value) * 0.9f + 0.1f;

    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 8.0f;

    // One segment per step: two vertices at the centre in the grey of the brightness, two on the
    // rim in the colours of the segment's start and end hues.
    for (int segment = 0; segment < kWheelSegments; ++segment)
    {
        float r = brightness;
        float g = brightness;
        float b = brightness;
        if (inverted)
        {
            b = 1.0f - brightness;
            r = b;
            g = b;
        }
        ICE::Vector4 centreColor(r * 255.0f, g * 255.0f, b * 255.0f, 255.0f);

        float startHue = segment * (1.0f / kWheelSegments);
        ICE::HSV2RGB(startHue, 1.0f, brightness, r, g, b);
        if (inverted)
        {
            r = 1.0f - r;
            g = 1.0f - g;
            b = 1.0f - b;
        }
        ICE::Vector4 startColor(r * 255.0f, g * 255.0f, b * 255.0f, 255.0f);

        float endHue = (segment + 1) * (1.0f / kWheelSegments);
        ICE::HSV2RGB(endHue, 1.0f, brightness, r, g, b);
        if (inverted)
        {
            r = 1.0f - r;
            g = 1.0f - g;
            b = 1.0f - b;
        }
        ICE::Vector4 endColor(r * 255.0f, g * 255.0f, b * 255.0f, 255.0f);

        poly.Vertices[0].x = poly.Vertices[1].x = mX;
        poly.Vertices[0].y = poly.Vertices[1].y = mDeltaY + mY;
        poly.Vertices[2].x = ICE::Sin(ICE::RevToAng(startHue)) * mRadius + mX;
        poly.Vertices[2].y = mRadius * ICE::Sin(0x4000 - ICE::RevToAng(-startHue)) + mDeltaY + mY;
        poly.Vertices[3].x = ICE::Sin(ICE::RevToAng(endHue)) * mRadius + mX;
        poly.Vertices[3].y = mRadius * ICE::Sin(0x4000 - ICE::RevToAng(-endHue)) + mDeltaY + mY;
        TheICERenderer->RenderPoly(&poly, &centreColor, &centreColor, &startColor, &endColor, ICE::eSolid, NULL);
    }

    // The selected colour's position on the wheel.
    float markX;
    float markY;
    float markZ;
    ICE::HSV2XYZ(hue, saturation, 0.0f, markX, markY, markZ);

    // The ticks contrast with the wheel's brightness.
    float grey = (1.0f - brightness * brightness) * 255.0f;
    if (inverted)
        grey = brightness * brightness * 255.0f;
    ICE::Vector4 markColor(grey, grey, grey, 255.0f);

    // Tick above the position.
    float centreX = mRadius * markX + mX;
    float centreY = mRadius * markY + mDeltaY + mY;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = centreX - 1.0f;
    poly.Vertices[1].x = poly.Vertices[2].x = centreX + 1.0f;
    poly.Vertices[0].y = poly.Vertices[1].y = centreY - 1.0f;
    poly.Vertices[2].y = poly.Vertices[3].y = centreY - 6.0f;
    TheICERenderer->RenderPoly(&poly, &markColor, &markColor, ICE::eSolid, NULL);

    // Tick below the position.
    centreX = mRadius * markX + mX;
    centreY = mRadius * markY + mDeltaY + mY;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = centreX - 1.0f;
    poly.Vertices[1].x = poly.Vertices[2].x = centreX + 1.0f;
    poly.Vertices[0].y = poly.Vertices[1].y = centreY + 1.0f;
    poly.Vertices[2].y = poly.Vertices[3].y = centreY + 6.0f;
    TheICERenderer->RenderPoly(&poly, &markColor, &markColor, ICE::eSolid, NULL);

    // Tick left of the position.
    centreX = mRadius * markX + mX;
    centreY = mRadius * markY + mDeltaY + mY;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = centreX - 6.0f;
    poly.Vertices[1].x = poly.Vertices[2].x = centreX - 1.0f;
    poly.Vertices[0].y = poly.Vertices[1].y = centreY - 1.0f;
    poly.Vertices[2].y = poly.Vertices[3].y = centreY + 1.0f;
    TheICERenderer->RenderPoly(&poly, &markColor, &markColor, ICE::eSolid, NULL);

    // Tick right of the position.
    centreX = mRadius * markX + mX;
    centreY = mRadius * markY + mDeltaY + mY;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = centreX + 1.0f;
    poly.Vertices[1].x = poly.Vertices[2].x = centreX + 6.0f;
    poly.Vertices[0].y = poly.Vertices[1].y = centreY - 1.0f;
    poly.Vertices[2].y = poly.Vertices[3].y = centreY + 1.0f;
    TheICERenderer->RenderPoly(&poly, &markColor, &markColor, ICE::eSolid, NULL);
}

/**
  \brief Draws a vertical intensity bar beside the colour wheel: a grey frame, a black to white
         gradient and a yellow line at the intensity.
  \param intensity  Intensity to mark, 0 (bottom) to 1 (top).
  \param leftSide   true for the bar left of the wheel, false for the one on the right.
*/
// 0x83946D80
void ICEWidgetColorPicker::RenderIntensityBar(float intensity, bool leftSide)
{
    ICE::Poly poly;
    float radius = mRadius;
    float centreY = mDeltaY + mY;
    float wheelLeft = mX - mRadius;
    float barWidth = mBarWidth;
    float wheelRight = mBarWidth + mX;
    ICE::Vector4 frameColor(128.0f, 128.0f, 128.0f, 255.0f);
    float height = radius * 2.0f;

    float barX = wheelRight + radius + 2.0f;
    if (leftSide)
        barX = wheelLeft - barWidth - 2.0f;

    // Frame.
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 8.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = barX - mBarWidth * 0.5f - 2.0f;
    poly.Vertices[0].y = poly.Vertices[1].y = height * 0.5f + centreY + 2.0f;
    poly.Vertices[1].x = poly.Vertices[2].x = mBarWidth * 0.5f + barX + 2.0f;
    poly.Vertices[2].y = poly.Vertices[3].y = centreY - height * 0.5f - 2.0f;
    TheICERenderer->RenderPoly(&poly, &frameColor, &frameColor, ICE::eSolid, NULL);

    // Gradient, black at the bottom to white at the top.
    ICE::Vector4 white(255.0f, 255.0f, 255.0f, 255.0f);
    ICE::Vector4 black(0.0f, 0.0f, 0.0f, 255.0f);
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = barX - mBarWidth * 0.5f;
    poly.Vertices[0].y = poly.Vertices[1].y = height * 0.5f + centreY;
    poly.Vertices[1].x = poly.Vertices[2].x = mBarWidth * 0.5f + barX;
    poly.Vertices[2].y = poly.Vertices[3].y = centreY - height * 0.5f;
    TheICERenderer->RenderPoly(&poly, &black, &black, &white, &white, ICE::eSolid, NULL);

    // Marker line at the intensity.
    ICE::Vector4 markColor(HALF_NTSC_YRES, HALF_NTSC_YRES, 64.0f, 255.0f);
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 6.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = barX - mBarWidth * 0.5f;
    poly.Vertices[1].x = poly.Vertices[2].x = mBarWidth * 0.5f + barX;
    poly.Vertices[0].y = poly.Vertices[1].y = (0.5f - intensity) * height + centreY - 1.0;
    poly.Vertices[2].y = poly.Vertices[3].y = (0.5f - intensity) * height + centreY + 1.0;
    TheICERenderer->RenderPoly(&poly, &markColor, &markColor, ICE::eSolid, NULL);
}

/**
  \brief Draws the horizontal contrast bar above the colour wheel: a grey frame, a gradient and a
         yellow line at the contrast.
  \param contrast  Contrast to mark, 0 (left) to 1 (right).
*/
// 0x83947030
void ICEWidgetColorPicker::RenderContrastBar(float contrast)
{
    ICE::Poly poly;
    float radius = mRadius;
    float y = mY;
    float barWidth = mBarWidth;
    float deltaY = mDeltaY;
    float x = mX;
    ICE::Vector4 black(0.0f, 0.0f, 0.0f, 255.0f);
    ICE::Vector4 frameColor(128.0f, 128.0f, 128.0f, 255.0f);
    ICE::Vector4 white(255.0f, 255.0f, 255.0f, 255.0f);
    float width = radius * 2.0f;

    float left = x - width * 0.5f;
    float right = width * 0.5f + x;
    float barY = y - radius - barWidth - 2.0f + deltaY;
    float bottom = barWidth * 0.5f + barY;
    float top = barY - barWidth * 0.5f;

    // Frame.
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 8.0f;
    poly.Vertices[0].y = poly.Vertices[1].y = barWidth * 0.5f + barY + 2.0f;
    poly.Vertices[2].y = poly.Vertices[3].y = barY - barWidth * 0.5f - 2.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = x - width * 0.5f - 2.0f;
    poly.Vertices[1].x = poly.Vertices[2].x = width * 0.5f + x + 2.0f;
    TheICERenderer->RenderPoly(&poly, &frameColor, &white, &black, &frameColor, ICE::eSolid, NULL);

    // Gradient.
    poly.Vertices[0].x = poly.Vertices[3].x = left;
    poly.Vertices[1].x = poly.Vertices[2].x = right;
    poly.Vertices[0].y = poly.Vertices[1].y = bottom;
    poly.Vertices[2].y = poly.Vertices[3].y = top;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
    TheICERenderer->RenderPoly(&poly, &frameColor, &black, &white, &frameColor, ICE::eSolid, NULL);

    // Marker line at the contrast.
    poly.Vertices[0].y = poly.Vertices[1].y = bottom;
    poly.Vertices[2].y = poly.Vertices[3].y = top;
    ICE::Vector4 markColor(HALF_NTSC_YRES, HALF_NTSC_YRES, 64.0f, 255.0f);
    float markX = (contrast - 0.5f) * width + x;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 6.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = markX - 1.0;
    poly.Vertices[1].x = poly.Vertices[2].x = markX + 1.0;
    TheICERenderer->RenderPoly(&poly, &markColor, &markColor, ICE::eSolid, NULL);
}
