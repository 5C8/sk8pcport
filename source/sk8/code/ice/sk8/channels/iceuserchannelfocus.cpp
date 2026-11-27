// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelFocus: the ICE channel that drives the camera's depth of field from the take's aperture, focus
/// distance and lens length.

#include "iceuserchannelfocus.h"

#include "ice/sk8/iceusercamera.h"
#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/interfaces/iicecamera.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"

/**
  \brief Creates the focus channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A72180
ICEUserChannelFocus::ICEUserChannelFocus()
: mTypeID(eICE_CHANNEL_FOCUS),
  mFormatDOF0("f / %.0f  %.1fm"),
  mFormatDOF1("f / %.1f  %.1fm"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Focus"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A722B0
ICEUserChannelFocus::~ICEUserChannelFocus()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Switches the game's ICE camera's depth of field off.
*/
// 0x82A6B9B0
void ICEUserChannelFocus::Init()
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
// 0x82A6BA88
void ICEUserChannelFocus::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: computes the depth of field of the take's lens and passes it to the game's ICE camera.
         With an aperture number in 0..37 the near and far limits of acceptable sharpness come from the
         hyperfocal distance (circle of confusion 0.03 mm); the camera gets their midpoint as the focal distance
         (in metres), their spread as the depth of field, the lens magnification + 1 as the falloff and 3 as the
         maximum intensity. Without a valid aperture everything is 0 (no depth of field).
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6BA90
void ICEUserChannelFocus::UpdateFrameEnd(ICETake *t, float dT)
{
    User_ICECamera *camera = static_cast<User_ICECamera *>(TheICEManager.GetCameraMover()->GetCamera());
    if (camera != NULL)
    {
        float maxIntensity = 0.0f;
        float focalDistance = 0.0f;
        float depthOfField = 0.0f;
        float falloff = 0.0f;

        float aperture = t->GetValueFloat(eICE_KEY_APERTURE);
        if (aperture >= 0.0f && aperture < 37.0f)
        {
            // Lengths in millimetres: the focus distance is keyed in metres.
            float focusDistance = t->GetValueFloat(eICE_KEY_FOCAL_DISTANCE) * 1000.0f;
            float lensLength = t->GetValueFloat(eICE_KEY_LENS_LENGTH);

            // Focus at least 1 mm beyond the lens's focal length.
            if (focusDistance < lensLength + 1.0f)
                focusDistance = lensLength + 1.0f;

            float fStop = ICE::ConvertApertureNumberToFStop(aperture);
            float magnification = (lensLength / (focusDistance - lensLength)) * (lensLength / fStop);

            float hyperfocal = (lensLength * lensLength) / (fStop * 0.03f) + lensLength;
            float nearLimit = ((hyperfocal - lensLength) * focusDistance) / (hyperfocal + focusDistance - 2.0f * lensLength);

            // Focused at or beyond the hyperfocal distance the far limit is (practically) infinite.
            float farLimit = 100000000.0f;
            if (hyperfocal - focusDistance > 0.00000001f)
                farLimit = ((hyperfocal - lensLength) * focusDistance) / (hyperfocal - focusDistance);
            if (farLimit < nearLimit)
                farLimit = nearLimit + 1.0f;

            focalDistance = (farLimit + nearLimit) * 0.0005f;
            if (focalDistance < 0.0f)
                focalDistance = 0.0f;

            depthOfField = (farLimit - nearLimit) * 0.001f;
            if (depthOfField < 0.0f)
                depthOfField = 0.0f;

            falloff = magnification + 1.0f;
            maxIntensity = 3.0f;
        }

        camera->SetFocalDistance(focalDistance);
        camera->SetDepthOfField(depthOfField);
        camera->SetDOFFalloff(falloff);
        camera->SetDOFMaxIntensity(maxIntensity);
    }
}

/**
  \brief Timeline fill colour of an interval: the focus channel has no intervals to colour.
  \return  NULL.
*/
// 0x82A6BD08
const ICE::Vector4 *ICEUserChannelFocus::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    return NULL;
}

/**
  \brief Steps an interval value: the focus channel has no stepped values.
  \return  0.
*/
// 0x82A6BD18
unsigned int ICEUserChannelFocus::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the focus channel has none.
  \return  NULL.
*/
// 0x82A6BD28
const char *ICEUserChannelFocus::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6BD38
void ICEUserChannelFocus::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's f-stop (no decimals from f/10 up) and focus distance.
  \param t  The take.
*/
// 0x82A6BD58
void ICEUserChannelFocus::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    float fStop = ICE::ConvertApertureNumberToFStop(t->GetValueFloat(eICE_KEY_APERTURE));
    float focusDistance = t->GetValueFloat(eICE_KEY_FOCAL_DISTANCE);
    mInfoList->AddFormattedItem(fStop < 10.0f ? mFormatDOF1 : mFormatDOF0, fStop, focusDistance);
    mInfoList->Render();
}
