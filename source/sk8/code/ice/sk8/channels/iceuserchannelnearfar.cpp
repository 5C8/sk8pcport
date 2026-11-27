// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelNearFar: the ICE channel that overrides the distances over which the post effects blend from their
/// near to their far settings.

#include "iceuserchannelnearfar.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the near/far channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A738A0
ICEUserChannelNearFar::ICEUserChannelNearFar()
: mTypeID(eICE_CHANNEL_NEAR_FAR),
  mFormatNear("Near:  %.2f"),
  mFormatFar("Far:  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("NearFar"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A739D8
ICEUserChannelNearFar::~ICEUserChannelNearFar()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6E200
void ICEUserChannelNearFar::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: inside a near/far override interval passes the take's interpolation near and far distances
         to the post effects as the start and end of the far blend, otherwise restores their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6E208
void ICEUserChannelNearFar::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_NEAR_FAR_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEInterpolationFarStart(t->GetValueFloat(eICE_KEY_INTERPOLATION_NEAR));
        postfx.SetICEInterpolationFarEnd(t->GetValueFloat(eICE_KEY_INTERPOLATION_FAR));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEInterpolationFarStart();
        postfx.ResetICEInterpolationFarEnd();
    }
}

/**
  \brief Timeline fill colour of an interval: orange inside a near/far override interval.
  \param t            The take.
  \param interval     Interval index (0xFFFF: none).
  \param highlighted  The interval is highlighted.
  \return             The colour, or NULL for no fill.
*/
// 0x82A6E2B0
const ICE::Vector4 *ICEUserChannelNearFar::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_NEAR_FAR_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the near/far channel has no stepped values.
  \return  0.
*/
// 0x82A6E370
unsigned int ICEUserChannelNearFar::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the near/far channel has none.
  \return  NULL.
*/
// 0x82A6E380
const char *ICEUserChannelNearFar::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6E390
void ICEUserChannelNearFar::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's interpolation near and far distances.
  \param t  The take.
*/
// 0x82A6E3B0
void ICEUserChannelNearFar::RenderUI(ICETake *t)
{
    // Both values are read before the list is cleared, far first.
    float farDistance = t->GetValueFloat(eICE_KEY_INTERPOLATION_FAR);
    float nearDistance = t->GetValueFloat(eICE_KEY_INTERPOLATION_NEAR);
    mInfoList->Clear();
    mInfoList->AddFormattedItem(mFormatNear, nearDistance);
    mInfoList->AddFormattedItem(mFormatFar, farDistance);
    mInfoList->Render();
}
