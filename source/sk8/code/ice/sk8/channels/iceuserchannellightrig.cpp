// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelLightRig: the ICE channel that passes the take's light rig direction and intensity modifiers to the
/// presentation's light rig.

#include "iceuserchannellightrig.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"
#include "presentation/lightrig/lightrigpresentation.h"

/**
  \brief Creates the light rig channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A72968
ICEUserChannelLightRig::ICEUserChannelLightRig()
: mTypeID(eICE_CHANNEL_LIGHT_RIG),
  mFormatDirU("DirU  %f"),
  mFormatDirV("DirV  %f"),
  mFormatKeyIntensity("KeyIntensity  %f"),
  mFormatSecIntensity("SecIntensity  %f"),
  mFormatFillIntensity("FillIntensity  %f"),
  mFormatRimIntensity("RimIntensity  %f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("LightRig"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A72AC0
ICEUserChannelLightRig::~ICEUserChannelLightRig()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Nothing to set up.
*/
// 0x82A6C900
void ICEUserChannelLightRig::Init()
{
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6C908
void ICEUserChannelLightRig::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: passes the take's light direction (u, v) and key, secondary, fill and rim intensity
         multipliers to the presentation's ICE light rig modifiers.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6C910
void ICEUserChannelLightRig::UpdateFrameEnd(ICETake *t, float dT)
{
    Sk8::LightRigPresentation &lightRig = Sk8::Presentation::Get()->GetLightRigPresentation();

    float dirU = t->GetValueFloat(eICE_KEY_LIGHT_RIG_DIR_U);
    float dirV = t->GetValueFloat(eICE_KEY_LIGHT_RIG_DIR_V);
    float keyIntensity = t->GetValueFloat(eICE_KEY_LIGHT_RIG_KEY_INTENSITY);
    float secIntensity = t->GetValueFloat(eICE_KEY_LIGHT_RIG_SEC_INTENSITY);
    float fillIntensity = t->GetValueFloat(eICE_KEY_LIGHT_RIG_FILL_INTENSITY);
    float rimIntensity = t->GetValueFloat(eICE_KEY_LIGHT_RIG_RIM_INTENSITY);

    lightRig.SetICELightDirModifier(dirU, dirV);
    lightRig.SetICELightKeyIntensityMultiplier(keyIntensity);
    lightRig.SetICELightSecIntensityMultiplier(secIntensity);
    lightRig.SetICELightFillIntensityMultiplier(fillIntensity);
    lightRig.SetICELightRimIntensityMultiplier(rimIntensity);
}

/**
  \brief Timeline fill colour of an interval: the light rig channel has no intervals to colour.
  \return  NULL.
*/
// 0x82A6CA38
const ICE::Vector4 *ICEUserChannelLightRig::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    return NULL;
}

/**
  \brief Steps an interval value: the light rig channel has no stepped values.
  \return  0.
*/
// 0x82A6CA48
unsigned int ICEUserChannelLightRig::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the light rig channel has none.
  \return  NULL.
*/
// 0x82A6CA58
const char *ICEUserChannelLightRig::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6CA68
void ICEUserChannelLightRig::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's six light rig values.
  \param t  The take.
*/
// 0x82A6CA88
void ICEUserChannelLightRig::RenderUI(ICETake *t)
{
    mInfoList->Clear();

    float dirU = t->GetValueFloat(eICE_KEY_LIGHT_RIG_DIR_U);
    float dirV = t->GetValueFloat(eICE_KEY_LIGHT_RIG_DIR_V);
    float keyIntensity = t->GetValueFloat(eICE_KEY_LIGHT_RIG_KEY_INTENSITY);
    float secIntensity = t->GetValueFloat(eICE_KEY_LIGHT_RIG_SEC_INTENSITY);
    float fillIntensity = t->GetValueFloat(eICE_KEY_LIGHT_RIG_FILL_INTENSITY);
    float rimIntensity = t->GetValueFloat(eICE_KEY_LIGHT_RIG_RIM_INTENSITY);

    mInfoList->AddFormattedItem(mFormatDirU, dirU);
    mInfoList->AddFormattedItem(mFormatDirV, dirV);
    mInfoList->AddFormattedItem(mFormatKeyIntensity, keyIntensity);
    mInfoList->AddFormattedItem(mFormatSecIntensity, secIntensity);
    mInfoList->AddFormattedItem(mFormatFillIntensity, fillIntensity);
    mInfoList->AddFormattedItem(mFormatRimIntensity, rimIntensity);
    mInfoList->Render();
}
