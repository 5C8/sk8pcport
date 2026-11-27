// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelPostQuantise: the ICE channel that overrides the presentation's NIS near and far post-quantise
/// during a scene.

#include "iceuserchannelpostquantise.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the post-quantise channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A74340
ICEUserChannelPostQuantise::ICEUserChannelPostQuantise()
: mTypeID(eICE_CHANNEL_POST_QUANTISE),
  mFormatNear("Near:  %.2f"),
  mFormatFar("Far:  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("PostQuantise"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A74478
ICEUserChannelPostQuantise::~ICEUserChannelPostQuantise()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6F4D8
void ICEUserChannelPostQuantise::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's near/far override is on, its near and far post-quantise replace the
         presentation's ICE NIS values; otherwise those return to their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6F4E0
void ICEUserChannelPostQuantise::UpdateFrameEnd(ICETake *t, float dT)
{
    // The post-effect channels have no override interval of their own: they share the near/far one.
    if (t->GetValueInt(eICE_INTERVAL_NEAR_FAR_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEPostQuantiseNear(t->GetValueFloat(eICE_KEY_POST_QUANTISE_NEAR));
        postfx.SetICEPostQuantiseFar(t->GetValueFloat(eICE_KEY_POST_QUANTISE_FAR));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEPostQuantiseNear();
        postfx.ResetICEPostQuantiseFar();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the near/far override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6F588
const ICE::Vector4 *ICEUserChannelPostQuantise::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_NEAR_FAR_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the post-quantise channel has no stepped values.
  \return  0.
*/
// 0x82A6F648
unsigned int ICEUserChannelPostQuantise::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the post-quantise channel has none.
  \return  NULL.
*/
// 0x82A6F658
const char *ICEUserChannelPostQuantise::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6F668
void ICEUserChannelPostQuantise::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current near and far post-quantise.
  \param t  The take.
*/
// 0x82A6F688
void ICEUserChannelPostQuantise::RenderUI(ICETake *t)
{
    float nearQuantise = t->GetValueFloat(eICE_KEY_POST_QUANTISE_NEAR);
    float farQuantise = t->GetValueFloat(eICE_KEY_POST_QUANTISE_FAR);
    mInfoList->Clear();
    mInfoList->AddFormattedItem(mFormatNear, nearQuantise);
    mInfoList->AddFormattedItem(mFormatFar, farQuantise);
    mInfoList->Render();
}
