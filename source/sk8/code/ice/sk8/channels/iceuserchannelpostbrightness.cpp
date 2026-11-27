// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelPostBrightness: the ICE channel that overrides the presentation's NIS near and far post-brightness
/// during a scene.

#include "iceuserchannelpostbrightness.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the post-brightness channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A744E0
ICEUserChannelPostBrightness::ICEUserChannelPostBrightness()
: mTypeID(eICE_CHANNEL_POST_BRIGHTNESS),
  mFormatNear("Near:  %.2f"),
  mFormatFar("Far:  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("PostBrightness"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A74618
ICEUserChannelPostBrightness::~ICEUserChannelPostBrightness()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6F760
void ICEUserChannelPostBrightness::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's near/far override is on, its near and far post-brightness replace the
         presentation's ICE NIS values; otherwise those return to their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6F768
void ICEUserChannelPostBrightness::UpdateFrameEnd(ICETake *t, float dT)
{
    // The post-effect channels have no override interval of their own: they share the near/far one.
    if (t->GetValueInt(eICE_INTERVAL_NEAR_FAR_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEPostBrightnessNear(t->GetValueFloat(eICE_KEY_POST_BRIGHTNESS_NEAR));
        postfx.SetICEPostBrightnessFar(t->GetValueFloat(eICE_KEY_POST_BRIGHTNESS_FAR));
    }
    else
    {
        // ResetICEPostBrightnessFar restores the far value from the near default (as the binary does).
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEPostBrightnessNear();
        postfx.ResetICEPostBrightnessFar();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the near/far override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6F808
const ICE::Vector4 *ICEUserChannelPostBrightness::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_NEAR_FAR_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the post-brightness channel has no stepped values.
  \return  0.
*/
// 0x82A6F8C8
unsigned int ICEUserChannelPostBrightness::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the post-brightness channel has none.
  \return  NULL.
*/
// 0x82A6F8D8
const char *ICEUserChannelPostBrightness::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6F8E8
void ICEUserChannelPostBrightness::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current near and far post-brightness.
  \param t  The take.
*/
// 0x82A6F908
void ICEUserChannelPostBrightness::RenderUI(ICETake *t)
{
    float nearBrightness = t->GetValueFloat(eICE_KEY_POST_BRIGHTNESS_NEAR);
    float farBrightness = t->GetValueFloat(eICE_KEY_POST_BRIGHTNESS_FAR);
    mInfoList->Clear();
    mInfoList->AddFormattedItem(mFormatNear, nearBrightness);
    mInfoList->AddFormattedItem(mFormatFar, farBrightness);
    mInfoList->Render();
}
