// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelTonemap: the ICE channel that overrides the presentation's tone map value during a scene.

#include "iceuserchanneltonemap.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the tone map channel handler (hidden) with its info list line format and its editor info list.
*/
// 0x82A72CC8
ICEUserChannelTonemap::ICEUserChannelTonemap()
: mTypeID(eICE_CHANNEL_TONEMAP),
  mFormatValue("Value %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Tonemap"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A72DF8
ICEUserChannelTonemap::~ICEUserChannelTonemap()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6CDF8
void ICEUserChannelTonemap::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's tone map override is on, its value replaces the presentation's ICE tone
         map value; otherwise that returns to its default.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6CE00
void ICEUserChannelTonemap::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_TONEMAP_OVERRIDE) != 0)
        Sk8::Presentation::Get()->GetPostfxPresentation().SetICETonemapValue(t->GetValueFloat(eICE_KEY_TONEMAP_VALUE));
    else
        Sk8::Presentation::Get()->GetPostfxPresentation().ResetICETonemapValue();
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6CE98
const ICE::Vector4 *ICEUserChannelTonemap::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_TONEMAP_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the tone map channel has no stepped values.
  \return  0.
*/
// 0x82A6CF58
unsigned int ICEUserChannelTonemap::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the tone map channel has none.
  \return  NULL.
*/
// 0x82A6CF68
const char *ICEUserChannelTonemap::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6CF78
void ICEUserChannelTonemap::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor UI: the take's current tone map value.
  \param t  The take.
*/
// 0x82A6CF98
void ICEUserChannelTonemap::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float value = t->GetValueFloat(eICE_KEY_TONEMAP_VALUE);
    mInfoList->AddFormattedItem(mFormatValue, value);
    mInfoList->Render();
}
