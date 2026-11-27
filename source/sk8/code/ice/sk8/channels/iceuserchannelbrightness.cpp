// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelBrightness: the ICE channel that overrides the presentation's NIS near and far brightness during a
/// scene.

#include "iceuserchannelbrightness.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the brightness channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A73358
ICEUserChannelBrightness::ICEUserChannelBrightness()
: mTypeID(eICE_CHANNEL_BRIGHTNESS),
  mFormatNear("Near:  %.2f"),
  mFormatFar("Far:  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Bright"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A73490
ICEUserChannelBrightness::~ICEUserChannelBrightness()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6D7C8
void ICEUserChannelBrightness::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's brightness override is on, its near and far brightness replace the
         presentation's ICE NIS brightness values; otherwise those return to their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6D7D0
void ICEUserChannelBrightness::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_BRIGHTNESS_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEBrightnessNear(t->GetValueFloat(eICE_KEY_BRIGHTNESS_NEAR));
        postfx.SetICEBrightnessFar(t->GetValueFloat(eICE_KEY_BRIGHTNESS_FAR));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEBrightnessNear();
        postfx.ResetICEBrightnessFar();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6D878
const ICE::Vector4 *ICEUserChannelBrightness::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_BRIGHTNESS_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the brightness channel has no stepped values.
  \return  0.
*/
// 0x82A6D938
unsigned int ICEUserChannelBrightness::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the brightness channel has none.
  \return  NULL.
*/
// 0x82A6D948
const char *ICEUserChannelBrightness::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6D958
void ICEUserChannelBrightness::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current near and far brightness.
  \param t  The take.
*/
// 0x82A6D978
void ICEUserChannelBrightness::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float nearBrightness = t->GetValueFloat(eICE_KEY_BRIGHTNESS_NEAR);
    mInfoList->AddFormattedItem(mFormatNear, nearBrightness);
    float farBrightness = t->GetValueFloat(eICE_KEY_BRIGHTNESS_FAR);
    mInfoList->AddFormattedItem(mFormatFar, farBrightness);
    mInfoList->Render();
}
