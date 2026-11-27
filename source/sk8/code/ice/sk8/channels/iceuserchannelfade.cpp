// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelFade: the ICE channel that fades the camera to a colour during a scene.

#include "iceuserchannelfade.h"

#include "ice/sk8/iceusercamera.h"
#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/interfaces/iicecamera.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "ICE/runtime/user/plugins/iceuserelements.h"

/**
  \brief Creates the fade channel handler (hidden) with its info list line format and its editor info list.
*/
// 0x82A727D8
ICEUserChannelFade::ICEUserChannelFade()
: mTypeID(eICE_CHANNEL_FADE),
  mFormat("Fade  %d"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Fade"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A72900
ICEUserChannelFade::~ICEUserChannelFade()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Clears any fade on the game's ICE camera (black at zero opacity).
*/
// 0x82A6C5A8
void ICEUserChannelFade::Init()
{
    ICECameraMover *cameraMover = TheICEManager.GetCameraMover();
    if (cameraMover != NULL)
    {
        // The camera mover's camera is always the game's User_ICECamera.
        User_ICECamera *camera = static_cast<User_ICECamera *>(cameraMover->GetCamera());
        if (camera != NULL)
            camera->SetFadeColor(0.0f, 0.0f, 0.0f, 0.0f);
    }
}

/**
  \brief Start of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6C608
void ICEUserChannelFade::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief End of a frame: fades the game's ICE camera to the take's fade colour at the take's fade amount (percent,
         clamped to 0..1). An unknown colour leaves the camera as it is.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6C610
void ICEUserChannelFade::UpdateFrameEnd(ICETake *t, float dT)
{
    User_ICECamera *camera = static_cast<User_ICECamera *>(TheICEManager.GetCameraMover()->GetCamera());
    if (camera != NULL)
    {
        float fade = t->GetValueFloat(eICE_KEY_FADE);
        float alpha = ICE::Clamp(fade * 0.01f, 0.0f, 1.0f);
        switch (t->GetValueInt(eICE_INTERVAL_FADE_TO_COLOR))
        {
            case eICE_FADE_TO_BLACK:
                camera->SetFadeColor(0.0f, 0.0f, 0.0f, alpha);
                break;
            case eICE_FADE_TO_WHITE:
                camera->SetFadeColor(1.0f, 1.0f, 1.0f, alpha);
                break;
            case eICE_FADE_TO_RED:
                camera->SetFadeColor(1.0f, 0.0f, 0.0f, alpha);
                break;
            case eICE_FADE_TO_GREEN:
                camera->SetFadeColor(0.0f, 1.0f, 0.0f, alpha);
                break;
            case eICE_FADE_TO_BLUE:
                camera->SetFadeColor(0.0f, 0.0f, 1.0f, alpha);
                break;
        }
    }
}

/**
  \brief Timeline fill colour of an interval: orange when it fades to any colour but black.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or black.
*/
// 0x82A6C790
const ICE::Vector4 *ICEUserChannelFade::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_FADE_TO_COLOR, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value: the fade channel has no stepped values.
  \return  0.
*/
// 0x82A6C850
unsigned int ICEUserChannelFade::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the fade channel has none.
  \return  NULL.
*/
// 0x82A6C860
const char *ICEUserChannelFade::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6C870
void ICEUserChannelFade::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the take's current fade amount.
  \param t  The take.
*/
// 0x82A6C890
void ICEUserChannelFade::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    mInfoList->AddFormattedItem(mFormat, t->GetValueInt(eICE_KEY_FADE));
    mInfoList->Render();
}
