// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelTint: the ICE channel that overrides the presentation's NIS near and far tint colours and negative
/// flags during a scene.

#include "iceuserchanneltint.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/ui/widgets/icewidgetcolorpicker.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the tint channel handler (hidden) with its info list line formats, its editor info list and its
         near and far colour pickers (the far one drawn above the near one, intensity and contrast bars off).
*/
// 0x82A73F20
ICEUserChannelTint::ICEUserChannelTint()
: mTypeID(eICE_CHANNEL_TINT),
  mFormatNear("Near( %.0f, %.0f, %.0f )"),
  mFormatFar("Far( %.0f, %.0f, %.0f )"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Tint"),
  mInfoList(NULL),
  mColorPickerNear(NULL),
  mColorPickerFar(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
    mColorPickerNear = new ICEWidgetColorPicker;
    // The binary calls GetRenderHeight here and drops the result.
    mColorPickerNear->GetRenderHeight();
    mColorPickerFar = new ICEWidgetColorPicker;
    mColorPickerFar->SetDeltaY(-mColorPickerNear->GetRenderHeight());

    mColorPickerNear->EnableLeftIntensity(false);
    mColorPickerNear->EnableRightIntensity(false);
    mColorPickerNear->EnableContrast(false);
    mColorPickerFar->EnableLeftIntensity(false);
    mColorPickerFar->EnableRightIntensity(false);
    mColorPickerFar->EnableContrast(false);
}

/**
  \brief Releases the editor info list and colour pickers.
*/
// 0x82A74110
ICEUserChannelTint::~ICEUserChannelTint()
{
    if (mInfoList != NULL)
        delete mInfoList;
    if (mColorPickerNear != NULL)
        delete mColorPickerNear;
    if (mColorPickerFar != NULL)
        delete mColorPickerFar;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6EC28
void ICEUserChannelTint::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's tint override is on, its near and far colours (colour wheel positions,
         converted to RGB) and negative flags replace the presentation's ICE NIS values; otherwise those return to
         their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6EC30
void ICEUserChannelTint::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_TINT_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        float h;
        float s;
        float v;
        float r;
        float g;
        float b;

        float nearX = t->GetValueFloat(eICE_KEY_TINT_NEAR_COLOR_X);
        float nearY = t->GetValueFloat(eICE_KEY_TINT_NEAR_COLOR_Y);
        float nearZ = t->GetValueFloat(eICE_KEY_TINT_NEAR_COLOR_Z);
        ICE::XYZ2HSV(nearX, nearY, nearZ, h, s, v);
        ICE::HSV2RGB(h, s, v, r, g, b);
        postfx.SetICETintNear(r, g, b);
        postfx.SetICENegativeNear(t->GetValueInt(eICE_INTERVAL_TINT_NEAR_NEGATIVE) != 0);

        float farX = t->GetValueFloat(eICE_KEY_TINT_FAR_COLOR_X);
        float farY = t->GetValueFloat(eICE_KEY_TINT_FAR_COLOR_Y);
        float farZ = t->GetValueFloat(eICE_KEY_TINT_FAR_COLOR_Z);
        ICE::XYZ2HSV(farX, farY, farZ, h, s, v);
        ICE::HSV2RGB(h, s, v, r, g, b);
        postfx.SetICETintFar(r, g, b);
        postfx.SetICENegativeFar(t->GetValueInt(eICE_INTERVAL_TINT_FAR_NEGATIVE) != 0);
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICETintNear();
        postfx.ResetICENegativeNear();
        postfx.ResetICETintFar();
        postfx.ResetICENegativeFar();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6EED0
const ICE::Vector4 *ICEUserChannelTint::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_TINT_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the tint channel has no stepped values.
  \return  0.
*/
// 0x82A6EF90
unsigned int ICEUserChannelTint::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the tint channel has none.
  \return  NULL.
*/
// 0x82A6EFA0
const char *ICEUserChannelTint::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6EFB0
void ICEUserChannelTint::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor UI: the near and far tint colours on their colour wheels, each followed by its colour as
         0-255 RGB, the info list placed below both wheels.
  \param t  The take.
*/
// 0x82A6EFD0
void ICEUserChannelTint::RenderUI(ICETake *t)
{
    mInfoList->Clear();

    // The take keeps each colour as a colour wheel position; convert it to RGB for the readout.
    float h;
    float s;
    float v;
    float r;
    float g;
    float b;

    float nearX = t->GetValueFloat(eICE_KEY_TINT_NEAR_COLOR_X);
    float nearY = t->GetValueFloat(eICE_KEY_TINT_NEAR_COLOR_Y);
    float nearZ = t->GetValueFloat(eICE_KEY_TINT_NEAR_COLOR_Z);
    ICE::XYZ2HSV(nearX, nearY, nearZ, h, s, v);
    ICE::HSV2RGB(h, s, v, r, g, b);
    mColorPickerNear->SetSelectedColorPos(nearX, nearY, nearZ);
    mColorPickerNear->Render();
    mInfoList->AddFormattedItem(mFormatNear, r * 255.0f, g * 255.0f, b * 255.0f);

    float farX = t->GetValueFloat(eICE_KEY_TINT_FAR_COLOR_X);
    float farY = t->GetValueFloat(eICE_KEY_TINT_FAR_COLOR_Y);
    float farZ = t->GetValueFloat(eICE_KEY_TINT_FAR_COLOR_Z);
    ICE::XYZ2HSV(farX, farY, farZ, h, s, v);
    ICE::HSV2RGB(h, s, v, r, g, b);
    mColorPickerFar->SetSelectedColorPos(farX, farY, farZ);
    mColorPickerFar->Render();
    mInfoList->AddFormattedItem(mFormatFar, r * 255.0f, g * 255.0f, b * 255.0f);

    mInfoList->SetDeltaY(-(mColorPickerFar->GetRenderHeight() + mColorPickerNear->GetRenderHeight() + 30.0f));
    mInfoList->Render();
}
