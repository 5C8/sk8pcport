// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelGreyscale: the ICE channel that overrides the presentation's near and far NIS greyscale amounts during a scene.

#include "iceuserchannelgreyscale.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the greyscale channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A73BE0
ICEUserChannelGreyscale::ICEUserChannelGreyscale()
: mTypeID(eICE_CHANNEL_GREYSCALE),
  mFormatNear("Near:  %.2f"),
  mFormatFar("Far:  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Greyscale"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A73D18
ICEUserChannelGreyscale::~ICEUserChannelGreyscale()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6E768
void ICEUserChannelGreyscale::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's greyscale override is on, its near and far amounts replace the
         presentation's NIS greyscale values; otherwise those return to their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6E770
void ICEUserChannelGreyscale::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_GREYSCALE_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEGreyscaleNear(t->GetValueFloat(eICE_KEY_GREYSCALE_NEAR));
        postfx.SetICEGreyscaleFar(t->GetValueFloat(eICE_KEY_GREYSCALE_FAR));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEGreyscaleNear();
        postfx.ResetICEGreyscaleFar();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6E818
const ICE::Vector4 *ICEUserChannelGreyscale::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_GREYSCALE_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the greyscale channel has no stepped values.
  \return  0.
*/
// 0x82A6E8D8
unsigned int ICEUserChannelGreyscale::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the greyscale channel has none.
  \return  NULL.
*/
// 0x82A6E8E8
const char *ICEUserChannelGreyscale::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6E8F8
void ICEUserChannelGreyscale::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current near and far greyscale amounts.
  \param t  The take.
*/
// 0x82A6E918
void ICEUserChannelGreyscale::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float nearGreyscale = t->GetValueFloat(eICE_KEY_GREYSCALE_NEAR);
    mInfoList->AddFormattedItem(mFormatNear, nearGreyscale);
    float farGreyscale = t->GetValueFloat(eICE_KEY_GREYSCALE_FAR);
    mInfoList->AddFormattedItem(mFormatFar, farGreyscale);
    mInfoList->Render();
}
