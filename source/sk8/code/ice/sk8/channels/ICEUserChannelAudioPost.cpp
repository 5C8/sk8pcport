// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelAudioPost: the ICE channel that queues and plays the NIS post audio as a scene's take reaches its
/// intervals. Laid out compactly so FireEvent's XCORE_PRINT calls sit on the lines the binary passes as __LINE__.

#include "iceuserchannelaudiopost.h"
#include "audio/audiosystem.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "rw/core/string.h"

/// Editor names of the eICEAudioPostCmds commands.
const char *gICEAudioPostCmds[3] = { "None", "Queue", "Play" };

/**
  \brief Creates the post audio channel handler (hidden, no interval reached yet) with its editor info list.
*/
// 0x82A74CC0
ICEUserChannelAudioPost::ICEUserChannelAudioPost()
: mPreviousInterval(0xFFFF), mIsTakeChange(false), mTypeID(eICE_CHANNEL_AUDIO_POST), mIconTexture(ICE::eIconNoTexture),
  mIconLabel("AudioPost"), mInfoList(NULL), mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A74DE0
ICEUserChannelAudioPost::~ICEUserChannelAudioPost()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief A take is set up: no interval has been reached yet.
*/
// 0x82A70638
void ICEUserChannelAudioPost::OnTakeSetup()
{
    mPreviousInterval = 0xFFFF;
    mIsTakeChange = false;
}

/**
  \brief A take starts: no interval has been reached yet.
*/
// 0x82A70658
void ICEUserChannelAudioPost::OnTakeStart()
{
    mPreviousInterval = 0xFFFF;
    mIsTakeChange = false;
}

/**
  \brief The take changed: the first interval reached is skipped (its event belongs to the previous take).
*/
// 0x82A70678
void ICEUserChannelAudioPost::OnTakeChange()
{
    mPreviousInterval = 0xFFFF;
    mIsTakeChange = true;
}

/**
  \brief Start of a frame: while the active scene plays, fires every interval the take entered since the last frame.
*/
// 0x82A79740
void ICEUserChannelAudioPost::UpdateFrameBegin(ICETake *t, float dT)
{
    ICEScene *scene = TheICESceneManager->GetActiveScene();
    if (scene != NULL && scene->IsPlaying() && t != NULL)
    {
        unsigned short currentInterval = t->GetCurrentInterval(eICE_CHANNEL_AUDIO_POST);
        if (currentInterval != 0xFFFF)
        {
            if (mPreviousInterval == 0xFFFF)
            {
                if (mIsTakeChange)
                {
                    mPreviousInterval = currentInterval;
                    mIsTakeChange = false;
                }
                else
                {
                    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_AUDIO_POST_CMD, t->GetCurrentInterval(eICE_CHANNEL_AUDIO_POST));
                    unsigned int id = t->GetValueInt(eICE_INTERVAL_AUDIO_POST_ID, currentInterval);
                    FireEvent(cmd, id);
                    mPreviousInterval = currentInterval;
                }
            }
            else
            {
                for (unsigned short interval = mPreviousInterval + 1; interval <= currentInterval; ++interval)
                {
                    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_AUDIO_POST_CMD, interval);
                    unsigned int id = t->GetValueInt(eICE_INTERVAL_AUDIO_POST_ID, interval);
                    FireEvent(cmd, id);
                }
                mPreviousInterval = currentInterval;
            }
        }
    }
}

/**
  \brief End of a frame: nothing to do.
*/
// 0x82A70698
void ICEUserChannelAudioPost::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Timeline fill colour of an interval: orange when it holds a command.
  \return  OrangeBright or OrangeDark (highlighted or not), NULL for no take, no interval or command None.
*/
// 0x82A706A0
const ICE::Vector4 *ICEUserChannelAudioPost::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_AUDIO_POST_CMD, interval) == eICE_AUDIO_POST_CMD_NONE)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value in the editor: the command wraps through the eICEAudioPostCmds, the id is free.
  \return  The new value, 0 for other elements.
*/
// 0x82A70760
unsigned int ICEUserChannelAudioPost::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    unsigned int value;
    if (elementIndex == eICE_INTERVAL_AUDIO_POST_CMD)
    {
        value = ICE::SignedMod(currentValue + inc, eICE_NUM_AUDIO_POST_CMD);
        if (value > eICE_AUDIO_POST_CMD_PLAY)
            value = 0;
    }
    else if (elementIndex == eICE_INTERVAL_AUDIO_POST_ID)
        value = currentValue + inc;
    else
        value = 0;
    return value;
}

/**
  \brief Display label of an interval value: the command's name or the post audio id.
  \return  The label ("NONE" for an unknown command or element).
*/
// 0x82A707D0
const char *ICEUserChannelAudioPost::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    static char val[32];
    if (elementIndex == eICE_INTERVAL_AUDIO_POST_CMD)
    {
        if (intervalValue < eICE_NUM_AUDIO_POST_CMD)
            return gICEAudioPostCmds[intervalValue];
        return "NONE";
    }
    else if (elementIndex == eICE_INTERVAL_AUDIO_POST_ID)
    {
        RwSnprintf(val, sizeof(val), "%d", intervalValue);
        return val;
    }
    return "NONE";
}

/**
  \brief Sets the channel's icon on its timeline bar.
*/
// 0x82A708C0
void ICEUserChannelAudioPost::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the current interval's command and post audio id.
*/
// 0x82A708E0
void ICEUserChannelAudioPost::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_AUDIO_POST_CMD);
    if (cmd < eICE_NUM_AUDIO_POST_CMD)
    {
        int id = t->GetValueInt(eICE_INTERVAL_AUDIO_POST_ID);
        mInfoList->AddFormattedItem("cmd %s", gICEAudioPostCmds[cmd]);
        mInfoList->AddFormattedItem("id %d", id);
    }
    mInfoList->Render();
}

/**
  \brief Runs an interval's command: Queue queues the NIS post audio id, Play plays what was queued.
*/
// 0x82A78560
void ICEUserChannelAudioPost::FireEvent(unsigned int cmd, unsigned int id)
{
    if (cmd == eICE_AUDIO_POST_CMD_QUEUE)
    {
        XCORE_PRINT("Scene", "[Scene] QueueNISPost %d\n", id);
        SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::Get().QueueNISPost(id);
    }
    else if (cmd == eICE_AUDIO_POST_CMD_PLAY)
    {
        XCORE_PRINT("Scene", "[Scene] PlayNISPost\n");
        SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::Get().PlayNISPost();
    }
}
