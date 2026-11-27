// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelContrast: the ICE channel that overrides the presentation's NIS near and far contrast (and their
/// midpoints) during a scene.

#include "iceuserchannelcontrast.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the contrast channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A73A40
ICEUserChannelContrast::ICEUserChannelContrast()
: mTypeID(eICE_CHANNEL_CONTRAST),
  mFormatNear("Near:  %.2f,  Midpoint:  %.2f"),
  mFormatFar("Far:  %.2f,  Midpoint:  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Contrast"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A73B78
ICEUserChannelContrast::~ICEUserChannelContrast()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6E470
void ICEUserChannelContrast::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's contrast override is on, its near and far contrast and midpoints replace
         the presentation's ICE NIS contrast values; otherwise those return to their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6E478
void ICEUserChannelContrast::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_CONTRAST_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEContrastNear(t->GetValueFloat(eICE_KEY_CONTRAST_NEAR));
        postfx.SetICEContrastMidpointNear(t->GetValueFloat(eICE_KEY_CONTRAST_NEAR_MIDPOINT));
        postfx.SetICEContrastFar(t->GetValueFloat(eICE_KEY_CONTRAST_FAR));
        postfx.SetICEContrastMidpointFar(t->GetValueFloat(eICE_KEY_CONTRAST_FAR_MIDPOINT));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEContrastNear();
        postfx.ResetICEContrastMidpointNear();
        postfx.ResetICEContrastFar();
        postfx.ResetICEContrastMidpointFar();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6E560
const ICE::Vector4 *ICEUserChannelContrast::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_CONTRAST_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the contrast channel has no stepped values.
  \return  0.
*/
// 0x82A6E620
unsigned int ICEUserChannelContrast::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the contrast channel has none.
  \return  NULL.
*/
// 0x82A6E630
const char *ICEUserChannelContrast::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6E640
void ICEUserChannelContrast::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current near and far contrast with their midpoints.
  \param t  The take.
*/
// 0x82A6E660
void ICEUserChannelContrast::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    // Each value is read into a local first: the binary reads contrast before midpoint (arguments would be
    // evaluated right to left).
    float nearContrast = t->GetValueFloat(eICE_KEY_CONTRAST_NEAR);
    float nearMidpoint = t->GetValueFloat(eICE_KEY_CONTRAST_NEAR_MIDPOINT);
    mInfoList->AddFormattedItem(mFormatNear, nearContrast, nearMidpoint);
    float farContrast = t->GetValueFloat(eICE_KEY_CONTRAST_FAR);
    float farMidpoint = t->GetValueFloat(eICE_KEY_CONTRAST_FAR_MIDPOINT);
    mInfoList->AddFormattedItem(mFormatFar, farContrast, farMidpoint);
    mInfoList->Render();
}
