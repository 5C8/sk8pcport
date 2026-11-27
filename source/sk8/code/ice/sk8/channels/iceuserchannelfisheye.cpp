// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelFishEye: the ICE channel that overrides the presentation's fisheye warp during a scene.

#include "iceuserchannelfisheye.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the fisheye channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A734F8
ICEUserChannelFishEye::ICEUserChannelFishEye()
: mTypeID(eICE_CHANNEL_FISHEYE),
  mFormatHorizontal("Horizonal:  %.2f"),
  mFormatVertical("Vertical:  %.2f"),
  mFormatMult("Multiplier:  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("FishEye"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A73638
ICEUserChannelFishEye::~ICEUserChannelFishEye()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6DA28
void ICEUserChannelFishEye::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's fisheye override is on, its horizontal and vertical adjust ratios and
         warp multiplier replace the presentation's ICE fisheye values; otherwise those return to their defaults.
         Either way the dependent fisheye values are then recalculated from the warp multiplier.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6DA30
void ICEUserChannelFishEye::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_FISHEYE_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICEFishEyeHorizontal(t->GetValueFloat(eICE_KEY_FISHEYE_HORIZONTAL));
        postfx.SetICEFishEyeVertical(t->GetValueFloat(eICE_KEY_FISHEYE_VERTICAL));
        postfx.SetICEFishEyeMultiplier(t->GetValueFloat(eICE_KEY_FISHEYE_MULTIPLIER));
        postfx.CalcFishEye();
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICEFishEyeHorizontal();
        postfx.ResetICEFishEyeVertical();
        postfx.ResetICEFishEyeMultiplier();
        postfx.CalcFishEye();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6DBE0
const ICE::Vector4 *ICEUserChannelFishEye::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_FISHEYE_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the fisheye channel has no stepped values.
  \return  0.
*/
// 0x82A6DCA0
unsigned int ICEUserChannelFishEye::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the fisheye channel has none.
  \return  NULL.
*/
// 0x82A6DCB0
const char *ICEUserChannelFishEye::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6DCC0
void ICEUserChannelFishEye::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current horizontal and vertical ratios and warp multiplier.
  \param t  The take.
*/
// 0x82A6DCE0
void ICEUserChannelFishEye::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float horizontal = t->GetValueFloat(eICE_KEY_FISHEYE_HORIZONTAL);
    mInfoList->AddFormattedItem(mFormatHorizontal, horizontal);
    float vertical = t->GetValueFloat(eICE_KEY_FISHEYE_VERTICAL);
    mInfoList->AddFormattedItem(mFormatVertical, vertical);
    float multiplier = t->GetValueFloat(eICE_KEY_FISHEYE_MULTIPLIER);
    mInfoList->AddFormattedItem(mFormatMult, multiplier);
    mInfoList->Render();
}
