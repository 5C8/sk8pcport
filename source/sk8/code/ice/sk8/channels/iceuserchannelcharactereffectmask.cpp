// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelCharacterEffectMask: the ICE channel that overrides the presentation's character effect mask value
/// during a scene.

#include "iceuserchannelcharactereffectmask.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"

/**
  \brief Creates the character effect mask channel handler (hidden) with its info list line format and its editor
         info list.
*/
// 0x82A74680
ICEUserChannelCharacterEffectMask::ICEUserChannelCharacterEffectMask()
: mTypeID(eICE_CHANNEL_CHARACTER_EFFECT_MASK),
  mFormatValue("Value  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("CharacterEffectMask"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A747B0
ICEUserChannelCharacterEffectMask::~ICEUserChannelCharacterEffectMask()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6F9E0
void ICEUserChannelCharacterEffectMask::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's override is on, its mask value replaces the presentation's ICE character
         effect mask value; otherwise that returns to its default.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6F9E8
void ICEUserChannelCharacterEffectMask::UpdateFrameEnd(ICETake *t, float dT)
{
    if (t->GetValueInt(eICE_INTERVAL_CHARACTER_EFFECT_MASK_OVERRIDE) != 0)
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.SetICECharacterEffectMaskValue(t->GetValueFloat(eICE_KEY_CHARACTER_EFFECT_MASK_VALUE));
    }
    else
    {
        Sk8::PostfxPresentation &postfx = Sk8::Presentation::Get()->GetPostfxPresentation();
        postfx.ResetICECharacterEffectMaskValue();
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6FA80
const ICE::Vector4 *ICEUserChannelCharacterEffectMask::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF ||
        (unsigned int)t->GetValueInt(eICE_INTERVAL_CHARACTER_EFFECT_MASK_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the character effect mask channel has no stepped values.
  \return  0.
*/
// 0x82A6FB40
unsigned int ICEUserChannelCharacterEffectMask::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the character effect mask channel has none.
  \return  NULL.
*/
// 0x82A6FB50
const char *ICEUserChannelCharacterEffectMask::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6FB60
void ICEUserChannelCharacterEffectMask::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current character effect mask value.
  \param t  The take.
*/
// 0x82A6FB80
void ICEUserChannelCharacterEffectMask::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float maskValue = t->GetValueFloat(eICE_KEY_CHARACTER_EFFECT_MASK_VALUE);
    mInfoList->AddFormattedItem(mFormatValue, maskValue);
    mInfoList->Render();
}
