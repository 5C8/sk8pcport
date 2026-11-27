// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE main channel: construction, the camera info list shown in the editor and the channel-handler stubs.

#include "icechannelmain.h"

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/interfaces/iicecamera.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"

/**
  \brief Creates the main channel handler with its icon, its info list line formats and its editor info list.
*/
// 0x8393AA38
ICEChannelMain::ICEChannelMain()
: mTypeID(eICE_CHANNEL_MAIN),
  mFormatCamera("Camera (%.1f %.1f %.1f) %.1f"),
  mFormatLook("Look  %.1f  %.1f  %.1f"),
  mFormatEye("Eye   %.1f  %.1f  %.1f"),
  mFormatDutch("Dutch  %.1f"),
  mFormatLens("Lens  %.1fmm"),
  mIconTexture(ICE::eIconChnlMain),
  mIconLabel("Main"),
  mInfoList(NULL)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x8393AB28
ICEChannelMain::~ICEChannelMain()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Per-frame update before the take is evaluated: the main channel has nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x83936E10
void ICEChannelMain::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief Per-frame update after the take is evaluated: the main channel has nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x83936E18
void ICEChannelMain::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Timeline fill colour of an interval: the main channel draws none.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             NULL.
*/
// 0x83936E20
const ICE::Vector4 *ICEChannelMain::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    return NULL;
}

/**
  \brief Steps an interval value: the main channel has no interval values.
  \param sceneHash     Hash of the scene.
  \param elementIndex  Element being edited.
  \param currentValue  Current value.
  \param inc           Step direction.
  \return              0.
*/
// 0x83936E28
unsigned int ICEChannelMain::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the main channel has none.
  \param sceneHash      Hash of the scene.
  \param elementIndex   Element being shown.
  \param intervalValue  Value of the interval.
  \return               NULL.
*/
// 0x83936E30
const char *ICEChannelMain::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Puts the channel's icon and label on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x83936E38
void ICEChannelMain::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the channel's editor info list: the live camera (position and heading), then the take's
         current look-at point, eye point, dutch angle and lens length.
  \param t  The take being edited.
*/
// 0x8393AB78
void ICEChannelMain::RenderUI(ICETake *t)
{
    mInfoList->Clear();

    float eyeX = t->GetValueFloat(eICE_KEY_EYE_X);
    float eyeY = t->GetValueFloat(eICE_KEY_EYE_Y);
    float eyeZ = t->GetValueFloat(eICE_KEY_EYE_Z);
    float lookX = t->GetValueFloat(eICE_KEY_LOOK_X);
    float lookY = t->GetValueFloat(eICE_KEY_LOOK_Y);
    float lookZ = t->GetValueFloat(eICE_KEY_LOOK_Z);

    // The camera line shows where the game camera really is, which can differ from the take's values.
    ICECameraMover *cameraMover = TheICEManager.GetCameraMover();
    if (cameraMover != NULL)
    {
        ICECamera *camera = cameraMover->GetCamera();
        if (camera != NULL)
        {
            const ICE::Vector3 *position = camera->GetPosition();
            const ICE::Vector3 *direction = camera->GetDirection();
            if (position != NULL && direction != NULL)
            {
                // Heading: the angle of the view direction in the x/y plane, converted from 16-bit angle
                // units (65536 per turn) to degrees. Written out rather than as ICE::AngToDeg: the
                // binary converts the ATan result directly (AngToDeg's ushort parameter adds a copy).
                mInfoList->AddFormattedItem(mFormatCamera, position->x, position->y, position->z,
                                            ICE::IntToFloat(ICE::ATan(direction->x, direction->y)) * (360.0f / 65536.0f));
            }
        }
    }

    mInfoList->AddFormattedItem(mFormatLook, lookX, lookY, lookZ);
    mInfoList->AddFormattedItem(mFormatEye, eyeX, eyeY, eyeZ);
    // The dutch (roll) angle is stored in revolutions.
    mInfoList->AddFormattedItem(mFormatDutch, ICE::RevToDeg(t->GetValueFloat(eICE_KEY_DUTCH)));
    mInfoList->AddFormattedItem(mFormatLens, t->GetValueFloat(eICE_KEY_LENS_LENGTH));
    mInfoList->Render();
}
