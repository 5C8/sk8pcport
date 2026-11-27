// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelSaturate: the ICE channel that overrides the presentation's near and far NIS saturation intensities during a scene.

#include "iceuserchannelsaturate.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the saturate channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A73D80
ICEUserChannelSaturate::ICEUserChannelSaturate()
: mTypeID(eICE_CHANNEL_SATURATE),
  mFormatNear("Near:  %.2f"),
  mFormatFar("Far:  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Saturate"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A73EB8
ICEUserChannelSaturate::~ICEUserChannelSaturate()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6E9C8
void ICEUserChannelSaturate::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's saturate override is on, its near and far intensities replace the
         presentation's NIS saturation intensities; otherwise those return to their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6E9D0
void ICEUserChannelSaturate::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_SATURATE_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICESaturateIntensityNear(t->GetValueFloat(eICE_KEY_SATURATE_NEAR));
        postfx.SetICESaturateIntensityFar(t->GetValueFloat(eICE_KEY_SATURATE_FAR));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICESaturateIntensityNear();
        postfx.ResetICESaturateIntensityFar();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6EA78
const ICE::Vector4 *ICEUserChannelSaturate::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_SATURATE_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the saturate channel has no stepped values.
  \return  0.
*/
// 0x82A6EB38
unsigned int ICEUserChannelSaturate::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the saturate channel has none.
  \return  NULL.
*/
// 0x82A6EB48
const char *ICEUserChannelSaturate::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6EB58
void ICEUserChannelSaturate::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current near and far saturation intensities.
  \param t  The take.
*/
// 0x82A6EB78
void ICEUserChannelSaturate::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float nearSaturation = t->GetValueFloat(eICE_KEY_SATURATE_NEAR);
    mInfoList->AddFormattedItem(mFormatNear, nearSaturation);
    float farSaturation = t->GetValueFloat(eICE_KEY_SATURATE_FAR);
    mInfoList->AddFormattedItem(mFormatFar, farSaturation);
    mInfoList->Render();
}
