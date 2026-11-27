// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelMotionBlur: the ICE channel that overrides the post effects' motion blur during a scene.

#include "iceuserchannelmotionblur.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the motion blur channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A72E60
ICEUserChannelMotionBlur::ICEUserChannelMotionBlur()
: mTypeID(eICE_CHANNEL_MOTION_BLUR),
  mFormatValue("Value %.2f"),
  mFormatObjectApply("ObjectApply %s"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("MotionBlur"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A72F98
ICEUserChannelMotionBlur::~ICEUserChannelMotionBlur()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6D010
void ICEUserChannelMotionBlur::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: inside a motion blur override interval passes the take's motion blur value and object apply
         flag to the post effects, otherwise restores their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6D018
void ICEUserChannelMotionBlur::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_MOTION_BLUR_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEMotionBlurValue(t->GetValueFloat(eICE_KEY_MOTION_BLUR_VALUE));
        // The binary tests the flag unsigned (subfic/subfe), as in GetFillColor and RenderUI.
        postfx.SetICEMotionBlurObjectApply((unsigned int)t->GetValueInt(eICE_INTERVAL_MOTION_BLUR_OBJECTAPPLY) > 0);
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEMotionBlurValue();
        postfx.ResetICEMotionBlurObjectApply();
    }
}

/**
  \brief Timeline fill colour of an interval: orange inside a motion blur override interval.
  \param t            The take.
  \param interval     Interval index (0xFFFF: none).
  \param highlighted  The interval is highlighted.
  \return             The colour, or NULL for no fill.
*/
// 0x82A6D0D0
const ICE::Vector4 *ICEUserChannelMotionBlur::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_MOTION_BLUR_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the motion blur channel has no stepped values.
  \return  0.
*/
// 0x82A6D190
unsigned int ICEUserChannelMotionBlur::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the motion blur channel has none.
  \return  NULL.
*/
// 0x82A6D1A0
const char *ICEUserChannelMotionBlur::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6D1B0
void ICEUserChannelMotionBlur::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's motion blur value and object apply flag.
  \param t  The take.
*/
// 0x82A6D1D0
void ICEUserChannelMotionBlur::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float value = t->GetValueFloat(eICE_KEY_MOTION_BLUR_VALUE);
    mInfoList->AddFormattedItem(mFormatValue, value);
    mInfoList->AddFormattedItem(mFormatObjectApply, (unsigned int)t->GetValueInt(eICE_INTERVAL_MOTION_BLUR_OBJECTAPPLY) != 0 ? "true" : "false");
    mInfoList->Render();
}
