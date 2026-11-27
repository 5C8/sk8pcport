// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelPostModulate: the ICE channel that overrides the presentation's NIS near and far post-modulate
/// during a scene.

#include "iceuserchannelpostmodulate.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the post-modulate channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A741A0
ICEUserChannelPostModulate::ICEUserChannelPostModulate()
: mTypeID(eICE_CHANNEL_POST_MODULATE),
  mFormatNear("Near:  %.2f"),
  mFormatFar("Far:  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("PostModulate"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A742D8
ICEUserChannelPostModulate::~ICEUserChannelPostModulate()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6F250
void ICEUserChannelPostModulate::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's near/far override is on, its near and far post-modulate replace the
         presentation's ICE NIS values; otherwise those return to their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6F258
void ICEUserChannelPostModulate::UpdateFrameEnd(ICETake *t, float dT)
{
    // The post-effect channels have no override interval of their own: they share the near/far one.
    if (t->GetValueInt(eICE_INTERVAL_NEAR_FAR_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEPostModulateNear(t->GetValueFloat(eICE_KEY_POST_MODULATE_NEAR));
        postfx.SetICEPostModulateFar(t->GetValueFloat(eICE_KEY_POST_MODULATE_FAR));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEPostModulateNear();
        postfx.ResetICEPostModulateFar();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the near/far override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6F300
const ICE::Vector4 *ICEUserChannelPostModulate::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_NEAR_FAR_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the post-modulate channel has no stepped values.
  \return  0.
*/
// 0x82A6F3C0
unsigned int ICEUserChannelPostModulate::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the post-modulate channel has none.
  \return  NULL.
*/
// 0x82A6F3D0
const char *ICEUserChannelPostModulate::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6F3E0
void ICEUserChannelPostModulate::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current near and far post-modulate.
  \param t  The take.
*/
// 0x82A6F400
void ICEUserChannelPostModulate::RenderUI(ICETake *t)
{
    float nearModulate = t->GetValueFloat(eICE_KEY_POST_MODULATE_NEAR);
    float farModulate = t->GetValueFloat(eICE_KEY_POST_MODULATE_FAR);
    mInfoList->Clear();
    mInfoList->AddFormattedItem(mFormatNear, nearModulate);
    mInfoList->AddFormattedItem(mFormatFar, farModulate);
    mInfoList->Render();
}
