// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelLetterBox: the ICE channel that draws the camera's letter box bars during a scene.

#include "iceuserchannelletterbox.h"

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
  \brief Creates the letter box channel handler (hidden; full bars are 1/8 of the screen height) with its info list
         line format and its editor info list.
*/
// 0x82A72B28
ICEUserChannelLetterBox::ICEUserChannelLetterBox()
: mLetterBoxHeight(0.125f),
  mTypeID(eICE_CHANNEL_LETTERBOX),
  mFormat("lBox  %d"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("LBox"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A72C60
ICEUserChannelLetterBox::~ICEUserChannelLetterBox()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Removes the letter box from the game's ICE camera.
*/
// 0x82A6CC28
void ICEUserChannelLetterBox::Init()
{
    if (TheICEManager.GetCameraMover() != NULL)
    {
        // The camera mover's camera is always the game's User_ICECamera.
        User_ICECamera *camera = static_cast<User_ICECamera *>(TheICEManager.GetCameraMover()->GetCamera());
        if (camera != NULL)
            camera->SetLetterBox(0.0f);
    }
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6CC78
void ICEUserChannelLetterBox::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: sets the camera's letter box to the take's letter box percentage (clamped to 0..1) of the
         full bar height.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6CC80
void ICEUserChannelLetterBox::UpdateFrameEnd(ICETake *t, float dT)
{
    User_ICECamera *camera = static_cast<User_ICECamera *>(TheICEManager.GetCameraMover()->GetCamera());
    if (camera != NULL)
    {
        float letterBox = t->GetValueFloat(eICE_KEY_LETTERBOX);
        float amount = ICE::Clamp(letterBox * 0.01f, 0.0f, 1.0f);
        camera->SetLetterBox(mLetterBoxHeight * amount);
    }
}

/**
  \brief Timeline fill colour of an interval: the letter box channel has no intervals to colour.
  \return  NULL.
*/
// 0x82A6CD38
const ICE::Vector4 *ICEUserChannelLetterBox::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    return NULL;
}

/**
  \brief Steps an interval value: the letter box channel has no stepped values.
  \return  0.
*/
// 0x82A6CD48
unsigned int ICEUserChannelLetterBox::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the letter box channel has none.
  \return  NULL.
*/
// 0x82A6CD58
const char *ICEUserChannelLetterBox::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6CD68
void ICEUserChannelLetterBox::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's letter box percentage.
  \param t  The take.
*/
// 0x82A6CD88
void ICEUserChannelLetterBox::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    int letterBox = t->GetValueInt(eICE_KEY_LETTERBOX);
    mInfoList->AddFormattedItem(mFormat, letterBox);
    mInfoList->Render();
}
