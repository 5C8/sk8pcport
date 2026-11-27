// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelFog: the ICE channel that overrides the presentation's fog colour, start, distance and maximum during a scene.

#include "iceuserchannelfog.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/ui/widgets/icewidgetcolorpicker.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the fog channel handler (hidden) with its info list line formats, its editor info list and
         its colour picker.
*/
// 0x82A736A0
ICEUserChannelFog::ICEUserChannelFog()
: mTypeID(eICE_CHANNEL_FOG),
  mFormat("RGB( %.0f, %.0f, %.0f )"),
  mFormatStart("Start:  %.2f"),
  mFormatDist("Distance:  %.2f"),
  mFormatMax("Max:  %.1f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Fog"),
  mInfoList(NULL),
  mColorPicker(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
    mColorPicker = new ICEWidgetColorPicker;
}

/**
  \brief Releases the editor info list and colour picker.
*/
// 0x82A73828
ICEUserChannelFog::~ICEUserChannelFog()
{
    if (mInfoList != NULL)
        delete mInfoList;
    if (mColorPicker != NULL)
        delete mColorPicker;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6DE28
void ICEUserChannelFog::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's fog override is on, its colour, maximum, start and distance replace
         the presentation's ICE fog values; otherwise those return to their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6DE30
void ICEUserChannelFog::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_FOG_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        // Locals keep the binary's read order (arguments evaluate right to left).
        float colorX = t->GetValueFloat(eICE_KEY_FOG_COLOR_X);
        float colorY = t->GetValueFloat(eICE_KEY_FOG_COLOR_Y);
        float colorZ = t->GetValueFloat(eICE_KEY_FOG_COLOR_Z);
        postfx.SetICEFogColor(colorX, colorY, colorZ);
        postfx.SetICEFogMax(t->GetValueFloat(eICE_KEY_FOG_MAX));
        postfx.SetICEFogStart(t->GetValueFloat(eICE_KEY_FOG_START));
        postfx.SetICEFogEnd(t->GetValueFloat(eICE_KEY_FOG_DISTANCE));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEFogColor();
        postfx.ResetICEFogMax();
        postfx.ResetICEFogStart();
        postfx.ResetICEFogEnd();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6DF80
const ICE::Vector4 *ICEUserChannelFog::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_FOG_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the fog channel has no stepped values.
  \return  0.
*/
// 0x82A6E040
unsigned int ICEUserChannelFog::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the fog channel has none.
  \return  NULL.
*/
// 0x82A6E050
const char *ICEUserChannelFog::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6E060
void ICEUserChannelFog::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor UI: the fog colour on the colour wheel (intensity and contrast bars off) and, below
         it, the colour as 0-255 RGB.
  \param t  The take.
*/
// 0x82A6E080
void ICEUserChannelFog::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float x = t->GetValueFloat(eICE_KEY_FOG_COLOR_X);
    float y = t->GetValueFloat(eICE_KEY_FOG_COLOR_Y);
    float z = t->GetValueFloat(eICE_KEY_FOG_COLOR_Z);

    // The take keeps the colour as a colour wheel position; convert it to RGB for the readout.
    float h;
    float s;
    float v;
    ICE::XYZ2HSV(x, y, z, h, s, v);
    float r;
    float g;
    float b;
    ICE::HSV2RGB(h, s, v, r, g, b);

    mColorPicker->EnableLeftIntensity(false);
    mColorPicker->EnableRightIntensity(false);
    mColorPicker->EnableContrast(false);
    mColorPicker->SetSelectedColorPos(x, y, z);
    mColorPicker->Render();

    mInfoList->AddFormattedItem(mFormat, r * 255.0f, g * 255.0f, b * 255.0f);
    mInfoList->SetDeltaY(-mColorPicker->GetRenderHeight());
    mInfoList->Render();
}
