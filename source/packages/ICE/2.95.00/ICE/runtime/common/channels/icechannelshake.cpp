// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE shake channel: construction, the camera-shake info list shown in the editor and the channel-handler stubs.

#include "icechannelshake.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "ICE/runtime/user/plugins/iceuserelements.h"

/**
  \brief Creates the shake channel handler (hidden by default) with its icon, its info list line formats and its
         editor info list.
*/
// 0x8393A798
ICEChannelShake::ICEChannelShake()
: mTypeID(eICE_CHANNEL_SHAKE),
  mFormatShake("Shake  %s"),
  mFormatAmpl("Ampl  %.2f"),
  mFormatFreq("Freq  %.2f"),
  mIconTexture(ICE::eIconChnlShake),
  mIconLabel("Shake"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x8393A898
ICEChannelShake::~ICEChannelShake()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Per-frame update before the take is evaluated: the shake channel has nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x83936DD0
void ICEChannelShake::UpdateFrameBegin(ICETake *t, float dT)
{
}

/**
  \brief Per-frame update after the take is evaluated: the shake channel has nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x83936DD8
void ICEChannelShake::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Timeline fill colour of an interval: the shake channel draws none.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             NULL.
*/
// 0x83936DE0
const ICE::Vector4 *ICEChannelShake::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    return NULL;
}

/**
  \brief Steps an interval value: the shake channel has no interval values.
  \param sceneHash     Hash of the scene.
  \param elementIndex  Element being edited.
  \param currentValue  Current value.
  \param inc           Step direction.
  \return              0.
*/
// 0x83936DE8
unsigned int ICEChannelShake::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    return 0;
}

/**
  \brief Display label of an interval value: the shake channel has none.
  \param sceneHash      Hash of the scene.
  \param elementIndex   Element being shown.
  \param intervalValue  Value of the interval.
  \return               NULL.
*/
// 0x83936DF0
const char *ICEChannelShake::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    return NULL;
}

/**
  \brief Puts the channel's icon and label on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x83936DF8
void ICEChannelShake::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the channel's editor info list: the take's current shake type, amplitude and frequency.
  \param t  The take being edited.
*/
// 0x8393A8E8
void ICEChannelShake::RenderUI(ICETake *t)
{
    mInfoList->Clear();

    float amplitude = t->GetValueFloat(eICE_KEY_SHAKE_AMPLITUDE);
    float frequency = t->GetValueFloat(eICE_KEY_SHAKE_FREQUENCY);

    // The shake type line is left out when the value is not a known type.
    int shakeType = t->GetValueInt(eICE_INTERVAL_SHAKE_TYPE);
    if (shakeType >= 0 && shakeType < eICE_NUM_SHAKE_TYPES)
        mInfoList->AddFormattedItem(mFormatShake, ICEShakeTypeNames[shakeType]);
    mInfoList->AddFormattedItem(mFormatAmpl, amplitude);
    mInfoList->AddFormattedItem(mFormatFreq, frequency);
    mInfoList->Render();
}
