// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelBloom: the ICE channel that overrides the presentation's bloom threshold and intensity during a scene.

#include "iceuserchannelbloom.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the bloom channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A73000
ICEUserChannelBloom::ICEUserChannelBloom()
: mTypeID(eICE_CHANNEL_BLOOM),
  mFormatThreshold("Threshold  %.2f"),
  mFormatIntensity("Intensity %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Bloom"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A73138
ICEUserChannelBloom::~ICEUserChannelBloom()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6D298
void ICEUserChannelBloom::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's bloom override is on, its threshold and intensity replace the
         presentation's ICE bloom values; otherwise those return to their defaults.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6D2A0
void ICEUserChannelBloom::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_BLOOM_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEBloomThreshold(t->GetValueFloat(eICE_KEY_BLOOM_THRESHOLD));
        postfx.SetICEBloomIntensity(t->GetValueFloat(eICE_KEY_BLOOM_INTENSITY));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEBloomThreshold();
        postfx.ResetICEBloomIntensity();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6D348
const ICE::Vector4 *ICEUserChannelBloom::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_BLOOM_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the bloom channel has no stepped values.
  \return  0.
*/
// 0x82A6D408
unsigned int ICEUserChannelBloom::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the bloom channel has none.
  \return  NULL.
*/
// 0x82A6D418
const char *ICEUserChannelBloom::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6D428
void ICEUserChannelBloom::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current bloom threshold and intensity.
  \param t  The take.
*/
// 0x82A6D448
void ICEUserChannelBloom::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float threshold = t->GetValueFloat(eICE_KEY_BLOOM_THRESHOLD);
    mInfoList->AddFormattedItem(mFormatThreshold, threshold);
    float intensity = t->GetValueFloat(eICE_KEY_BLOOM_INTENSITY);
    mInfoList->AddFormattedItem(mFormatIntensity, intensity);
    mInfoList->Render();
}
