// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelLens: the ICE channel that sets the camera's field of view from the take's lens length and the
/// game camera's near clipping plane.

#include "iceuserchannellens.h"

#include "ice/sk8/iceusercamera.h"
#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/interfaces/iicecamera.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "presentation/presentation.h"
#include "presentation/PresentationObjects.h"

/**
  \brief Creates the lens channel handler (hidden) with its info list line formats and its editor info list.
*/
// 0x82A724B0
ICEUserChannelLens::ICEUserChannelLens()
: mTypeID(eICE_CHANNEL_LENS),
  mFormatLens("Lens %.3fmm"),
  mFormatNear("Near %.3f"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Lens"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A725E0
ICEUserChannelLens::~ICEUserChannelLens()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Switches the game's ICE camera's depth of field off (the same four calls as the focus channel's Init,
         here behind a camera mover check).
*/
// 0x82A6C2C8
void ICEUserChannelLens::Init()
{
    if (TheICEManager.GetCameraMover() != NULL)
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
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6C3B0
void ICEUserChannelLens::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: sets the camera's field of view from the take's lens length (the auxiliary lens length
         inside a lens override interval), clamped to the lens element's range, and the game camera's ICE near
         plane from the take's near clipping distance, clamped to its element's range (only when not negative).
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A72648
void ICEUserChannelLens::UpdateFrameEnd(ICETake *t, float dT)
{
    ICECamera *camera = TheICEManager.GetCameraMover()->GetCamera();
    Sk8::CameraPresentation *cameraPresentation = &Sk8::Presentation::Get()->GetCameraPresentation();

    if (camera != NULL && cameraPresentation != NULL)
    {
        float lens = t->GetValueFloat(eICE_KEY_LENS_LENGTH);
        if (t->GetValueInt(eICE_INTERVAL_LENS_OVERRIDE) != 0)
            lens = t->GetValueFloat(eICE_KEY_LENS_LENGTH_AUX);

        ICEElementDesc *lensDesc = TheICEElementManager.GetElementDescByID(eICE_KEY_LENS_LENGTH);
        lens = ICE::Clamp(lens, lensDesc->GetMinFloat(), lensDesc->GetMaxFloat());
        unsigned short fov = ICE::ConvertLensLengthToFovAngle(lens);
        camera->SetFieldOfView(fov);

        float nearPlane = t->GetValueFloat(eICE_KEY_CLIPPING_NEAR);
        ICEElementDesc *nearDesc = TheICEElementManager.GetElementDescByID(eICE_KEY_CLIPPING_NEAR);
        nearPlane = ICE::Clamp(nearPlane, nearDesc->GetMinFloat(), nearDesc->GetMaxFloat());

        if (nearPlane >= 0.0f)
            cameraPresentation->SetICENearPlane(nearPlane);
    }
}

/**
  \brief Timeline fill colour of an interval: orange inside a lens override interval.
  \param t            The take.
  \param interval     Interval index (0xFFFF: none).
  \param highlighted  The interval is highlighted.
  \return             The colour, or NULL for no fill.
*/
// 0x82A6C3B8
const ICE::Vector4 *ICEUserChannelLens::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_LENS_OVERRIDE, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the lens channel has no stepped values.
  \return  0.
*/
// 0x82A6C478
unsigned int ICEUserChannelLens::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the lens channel has none.
  \return  NULL.
*/
// 0x82A6C488
const char *ICEUserChannelLens::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6C498
void ICEUserChannelLens::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's near clipping distance and its lens length (the auxiliary one
         inside a lens override interval).
  \param t  The take.
*/
// 0x82A6C4B8
void ICEUserChannelLens::RenderUI(ICETake *t)
{
    mInfoList->Clear();

    float nearPlane = t->GetValueFloat(eICE_KEY_CLIPPING_NEAR);
    mInfoList->AddFormattedItem(mFormatNear, nearPlane);

    float lens = t->GetValueFloat(eICE_KEY_LENS_LENGTH);
    if (t->GetValueInt(eICE_INTERVAL_LENS_OVERRIDE) != 0)
        lens = t->GetValueFloat(eICE_KEY_LENS_LENGTH_AUX);
    mInfoList->AddFormattedItem(mFormatLens, lens);

    mInfoList->Render();
}
