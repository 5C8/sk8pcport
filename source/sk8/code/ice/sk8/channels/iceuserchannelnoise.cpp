// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelNoise: the ICE channel that drives the post effects' film noise (when the NIS noise console
/// variable is on).

#include "iceuserchannelnoise.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

static cVarBoolRef kNISNoiseEnabled("NIS", "kNISNoiseEnabled", "NIS Noise Enabled", false, NULL);

/**
  \brief Creates the noise channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A731A0
ICEUserChannelNoise::ICEUserChannelNoise()
: mTypeID(eICE_CHANNEL_NOISE),
  mFormatIntensity("Intensity %.2f"),
  mFormatScaleAmount("ScaleAmount %.2f %.2f"),
  mFormatScrollRate("ScrollRate %.2f"),
  mFormatScrollAmount("ScrollAmount %.2f %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Noise"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A732F0
ICEUserChannelNoise::~ICEUserChannelNoise()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6D4F8
void ICEUserChannelNoise::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: with kNISNoiseEnabled on, passes the take's noise intensity, scale, scroll rate and scroll
         amounts to the post effects (there is no override interval and no reset).
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6D500
void ICEUserChannelNoise::UpdateFrameEnd(ICETake *t, float dT)
{
    if (kNISNoiseEnabled)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICENoiseIntensity(t->GetValueFloat(eICE_KEY_NOISE_INTENSITY));
        postfx.SetICENoiseScaleX(t->GetValueFloat(eICE_KEY_NOISE_SCALEX));
        postfx.SetICENoiseScaleY(t->GetValueFloat(eICE_KEY_NOISE_SCALEY));
        postfx.SetICENoiseScrollRate(t->GetValueFloat(eICE_KEY_NOISE_SCROLLRATE));
        postfx.SetICENoiseScrollX(t->GetValueFloat(eICE_KEY_NOISE_SCROLLX));
        postfx.SetICENoiseScrollY(t->GetValueFloat(eICE_KEY_NOISE_SCROLLY));
    }
}

/**
  \brief Timeline fill colour of an interval: orange for every interval.
  \param t            The take.
  \param interval     Interval index (0xFFFF: none).
  \param highlighted  The interval is highlighted.
  \return             The colour, or NULL for no fill.
*/
// 0x82A6D5E0
const ICE::Vector4 *ICEUserChannelNoise::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the noise channel has no stepped values.
  \return  0.
*/
// 0x82A6D630
unsigned int ICEUserChannelNoise::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the noise channel has none.
  \return  NULL.
*/
// 0x82A6D640
const char *ICEUserChannelNoise::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6D650
void ICEUserChannelNoise::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's noise intensity, scale, scroll rate and scroll amounts.
  \param t  The take.
*/
// 0x82A6D670
void ICEUserChannelNoise::RenderUI(ICETake *t)
{
    mInfoList->Clear();

    float intensity = t->GetValueFloat(eICE_KEY_NOISE_INTENSITY);
    mInfoList->AddFormattedItem(mFormatIntensity, intensity);

    float scaleX = t->GetValueFloat(eICE_KEY_NOISE_SCALEX);
    float scaleY = t->GetValueFloat(eICE_KEY_NOISE_SCALEY);
    mInfoList->AddFormattedItem(mFormatScaleAmount, scaleX, scaleY);

    float scrollRate = t->GetValueFloat(eICE_KEY_NOISE_SCROLLRATE);
    mInfoList->AddFormattedItem(mFormatScrollRate, scrollRate);

    float scrollX = t->GetValueFloat(eICE_KEY_NOISE_SCROLLX);
    float scrollY = t->GetValueFloat(eICE_KEY_NOISE_SCROLLY);
    mInfoList->AddFormattedItem(mFormatScrollAmount, scrollX, scrollY);

    mInfoList->Render();
}
