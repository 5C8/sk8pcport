// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE sim (time) channel: construction, the time-scale info list shown in the editor and the channel-handler stubs.

#include "icechannelsim.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"

/**
  \brief Creates the sim channel handler (hidden by default) with its icon and its editor info list.
*/
// 0x8393A600
ICEChannelSim::ICEChannelSim()
: mTypeID(eICE_CHANNEL_TIME),
  mFormat("Sim  %d"),
  mIconTexture(ICE::eIconChnlTime),
  mIconLabel("Sim"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x8393A6F0
ICEChannelSim::~ICEChannelSim()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Per-frame update before the take is evaluated: the sim channel has nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x83936D90
void ICEChannelSim::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief Per-frame update after the take is evaluated: the sim channel has nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x83936D98
void ICEChannelSim::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Timeline fill colour of an interval: the sim channel draws none.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             NULL.
*/
// 0x83936DA0
const ICE::Vector4 *ICEChannelSim::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    return NULL;
}

/**
  \brief Steps an interval value: the sim channel has no interval values.
  \param sceneHash     Hash of the scene.
  \param elementIndex  Element being edited.
  \param currentValue  Current value.
  \param inc           Step direction.
  \return              0.
*/
// 0x83936DA8
unsigned int ICEChannelSim::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the sim channel has none.
  \param sceneHash      Hash of the scene.
  \param elementIndex   Element being shown.
  \param intervalValue  Value of the interval.
  \return               NULL.
*/
// 0x83936DB0
const char *ICEChannelSim::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Puts the channel's icon and label on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x83936DB8
void ICEChannelSim::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the channel's editor info list: the take's current time scale.
  \param t  The take being edited.
*/
// 0x8393A740
void ICEChannelSim::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    mInfoList->AddFormattedItem(mFormat, t->GetValueInt(eICE_KEY_TIME_SCALE));
    mInfoList->Render();
}
