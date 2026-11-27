// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelRawFocus: the ICE channel that drives the camera's depth of field directly from the take's keyed
/// near and far focus distances and blur values (no lens model, unlike ICEUserChannelFocus).

#include "iceuserchannelrawfocus.h"

#include "ice/sk8/iceusercamera.h"
#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/interfaces/iicecamera.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"

/**
  \brief Creates the raw focus channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A72318
ICEUserChannelRawFocus::ICEUserChannelRawFocus()
: mTypeID(eICE_CHANNEL_RAWFOCUS),
  mFormatFocus("Near  %.2f Far  %.2f"),
  mFormatBlur("Falloff  %.2f Intensity  %.2f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("RFocus"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A72448
ICEUserChannelRawFocus::~ICEUserChannelRawFocus()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Switches the game's ICE camera's depth of field off.
*/
// 0x82A6BE30
void ICEUserChannelRawFocus::Init()
{
    // The camera mover's camera is always the game's User_ICECamera.
    User_ICECamera *camera = static_cast<User_ICECamera *>(TheICEManager.GetCameraMover()->GetCamera());
    if (camera != NULL)
    {
        camera->SetDepthOfField(0.0f);
        camera->SetFocalDistance(0.0f);
        camera->SetDOFFalloff(0.0f);
        camera->SetDOFMaxIntensity(0.0f);
    }
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6BF08
void ICEUserChannelRawFocus::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: while the take's raw focus override is on, passes the game's ICE camera the midpoint of
         the keyed near and far focus as the focal distance, their spread as the depth of field, twice the keyed
         blur falloff and three times the keyed blur intensity.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6BF10
void ICEUserChannelRawFocus::UpdateFrameEnd(ICETake *t, float dT)
{
    User_ICECamera *camera = static_cast<User_ICECamera *>(TheICEManager.GetCameraMover()->GetCamera());
    if (camera != NULL && t->GetValueInt(eICE_INTERVAL_RAWFOCUS_OVERRIDE) != 0)
    {
        float nearFocus = t->GetValueFloat(eICE_KEY_NEAR_FOCUS);
        float farFocus = t->GetValueFloat(eICE_KEY_FAR_FOCUS);

        float focalDistance = (farFocus + nearFocus) * 0.5f;
        if (focalDistance < 0.0f)
            focalDistance = 0.0f;

        float depthOfField = farFocus - nearFocus;
        if (depthOfField < 0.0f)
            depthOfField = 0.0f;

        float falloff = t->GetValueFloat(eICE_KEY_BLUR_FALLOFF) * 2.0f;
        float maxIntensity = t->GetValueFloat(eICE_KEY_BLUR_INTENSITY) * 3.0f;

        camera->SetFocalDistance(focalDistance);
        camera->SetDepthOfField(depthOfField);
        camera->SetDOFFalloff(falloff);
        camera->SetDOFMaxIntensity(maxIntensity);
    }
}

/**
  \brief Timeline fill colour of an interval: orange while the raw focus override is on.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or override off.
*/
// 0x82A6C0C0
const ICE::Vector4 *ICEUserChannelRawFocus::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_RAWFOCUS_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the raw focus channel has no stepped values.
  \return  0.
*/
// 0x82A6C180
unsigned int ICEUserChannelRawFocus::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the raw focus channel has none.
  \return  NULL.
*/
// 0x82A6C190
const char *ICEUserChannelRawFocus::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6C1A0
void ICEUserChannelRawFocus::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's near and far focus, then its blur falloff and intensity.
  \param t  The take.
*/
// 0x82A6C1C0
void ICEUserChannelRawFocus::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float nearFocus = t->GetValueFloat(eICE_KEY_NEAR_FOCUS);
    float farFocus = t->GetValueFloat(eICE_KEY_FAR_FOCUS);
    mInfoList->AddFormattedItem(mFormatFocus, nearFocus, farFocus);
    float falloff = t->GetValueFloat(eICE_KEY_BLUR_FALLOFF);
    float intensity = t->GetValueFloat(eICE_KEY_BLUR_INTENSITY);
    mInfoList->AddFormattedItem(mFormatBlur, falloff, intensity);
    mInfoList->Render();
}
