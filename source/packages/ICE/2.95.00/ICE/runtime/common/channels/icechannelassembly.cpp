// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE assembly channel: construction, the editor info list and the channel-handler stubs.

#include "icechannelassembly.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"

/**
  \brief Creates the assembly channel handler with its icon and its editor info list.
*/
// 0x8393AF78
ICEChannelAssembly::ICEChannelAssembly()
: mTypeID(eICE_CHANNEL_ASSEMBLY),
  mFormat("Take%d (%d:%d) is Marked"),
  mIconTexture(ICE::eIconAssembly),
  mIconLabel("ASM"),
  mInfoList(NULL)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x8393B068
ICEChannelAssembly::~ICEChannelAssembly()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Per-frame update before the take is evaluated: the assembly channel has nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x83936E50
void ICEChannelAssembly::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief Per-frame update after the take is evaluated: the assembly channel has nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x83936E58
void ICEChannelAssembly::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Timeline fill colour of an interval: the assembly channel draws none.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             NULL.
*/
// 0x83936E60
const ICE::Vector4 *ICEChannelAssembly::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    return NULL;
}

/**
  \brief Steps an interval value: the assembly channel has no interval values.
  \param sceneHash     Hash of the scene.
  \param elementIndex  Element being edited.
  \param currentValue  Current value.
  \param inc           Step direction.
  \return              0.
*/
// 0x83936E68
unsigned int ICEChannelAssembly::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the assembly channel has none.
  \param sceneHash      Hash of the scene.
  \param elementIndex   Element being shown.
  \param intervalValue  Value of the interval.
  \return               NULL.
*/
// 0x83936E70
const char *ICEChannelAssembly::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Puts the channel's icon and label on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x83936E78
void ICEChannelAssembly::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the channel's editor info list (empty for the assembly channel).
  \param t  The take being edited.
*/
// 0x83936E90
void ICEChannelAssembly::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    mInfoList->Render();
}
