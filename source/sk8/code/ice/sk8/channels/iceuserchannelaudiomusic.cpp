// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelAudioMusic: the ICE channel that queues and plays NIS music as a scene's take reaches its intervals.

#include "iceuserchannelaudiomusic.h"

#include "audio/audiosystem.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "rw/core/string.h"

/// Editor names of the eICEAudioMusicCmds commands.
const char *gICEAudioMusicCmds[3] = { "None", "Queue", "Play" };

/**
  \brief Creates the music channel handler (hidden, no interval reached yet) with its editor info list.
*/
// 0x82A749A8
ICEUserChannelAudioMusic::ICEUserChannelAudioMusic()
: mPreviousInterval(0xFFFF),
  mIsTakeChange(false),
  mTypeID(eICE_CHANNEL_AUDIO_MUSIC),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("AudioMusic"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A74AD0
ICEUserChannelAudioMusic::~ICEUserChannelAudioMusic()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief A take starts: no interval has been reached yet.
*/
// 0x82A6FF20
void ICEUserChannelAudioMusic::OnTakeStart()
{
    mPreviousInterval = 0xFFFF;
}

/**
  \brief The take changed: no interval has been reached yet, and the first one reached is skipped (its event
         belongs to the previous take).
*/
// 0x82A6FF30
void ICEUserChannelAudioMusic::OnTakeChange()
{
    mPreviousInterval = 0xFFFF;
    mIsTakeChange = true;
}

/**
  \brief Start of a frame: while the active scene plays, fires the event of every interval the take entered since
         the last frame.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A793E8
void ICEUserChannelAudioMusic::UpdateFrameBegin(ICETake *t, float dT)
{
    ICEScene *scene = TheICESceneManager->GetActiveScene();
    if (scene != NULL && scene->IsPlaying() && t != NULL)
    {
        unsigned short currentInterval = t->GetCurrentInterval(eICE_CHANNEL_AUDIO_MUSIC);
        if (currentInterval != 0xFFFF)
        {
            if (mPreviousInterval == 0xFFFF)
            {
                if (mIsTakeChange)
                {
                    // First interval after a take change: only remember it.
                    mPreviousInterval = currentInterval;
                    mIsTakeChange = false;
                }
                else
                {
                    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_AUDIO_MUSIC_CMD, t->GetCurrentInterval(eICE_CHANNEL_AUDIO_MUSIC));
                    unsigned int id = t->GetValueInt(eICE_INTERVAL_AUDIO_MUSIC_ID, currentInterval);
                    FireEvent(cmd, id);
                    mPreviousInterval = currentInterval;
                }
            }
            else
            {
                // Fire every interval passed since the last frame, in order.
                for (unsigned short interval = mPreviousInterval + 1; interval <= currentInterval; ++interval)
                {
                    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_AUDIO_MUSIC_CMD, interval);
                    unsigned int id = t->GetValueInt(eICE_INTERVAL_AUDIO_MUSIC_ID, interval);
                    FireEvent(cmd, id);
                }

                mPreviousInterval = currentInterval;
            }
        }
    }
}

/**
  \brief End of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6FF50
void ICEUserChannelAudioMusic::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Timeline fill colour of an interval: orange when it holds a command.
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or command None.
*/
// 0x82A6FF58
const ICE::Vector4 *ICEUserChannelAudioMusic::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_AUDIO_MUSIC_CMD, interval) == eICE_AUDIO_MUSIC_CMD_NONE)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value in the editor: the command wraps through the eICEAudioMusicCmds, the id is
         stepped freely.
  \param sceneHash     Hash of the scene.
  \param elementIndex  Element being edited.
  \param currentValue  Current value.
  \param inc           Step.
  \return              The new value, 0 for other elements.
*/
// 0x82A70018
unsigned int ICEUserChannelAudioMusic::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    unsigned int value;
    if (elementIndex == eICE_INTERVAL_AUDIO_MUSIC_CMD)
    {
        // The command wraps around.
        value = ICE::SignedMod(currentValue + inc, eICE_NUM_AUDIO_MUSIC_CMD);
        if (value > eICE_AUDIO_MUSIC_CMD_PLAY)
            value = 0;
    }
    else if (elementIndex == eICE_INTERVAL_AUDIO_MUSIC_ID)
        value = currentValue + inc;
    else
        value = 0;

    return value;
}

/**
  \brief Display label of an interval value: the command's name or the music id.
  \param sceneHash      Hash of the scene.
  \param elementIndex   Element shown.
  \param intervalValue  The value.
  \return               The label ("NONE" for an unknown command or element).
*/
// 0x82A70088
const char *ICEUserChannelAudioMusic::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    static char val[32];

    if (elementIndex == eICE_INTERVAL_AUDIO_MUSIC_CMD)
    {
        if (intervalValue < eICE_NUM_AUDIO_MUSIC_CMD)
            return gICEAudioMusicCmds[intervalValue];
        return "NONE";
    }
    else if (elementIndex == eICE_INTERVAL_AUDIO_MUSIC_ID)
    {
        RwSnprintf(val, sizeof(val), "%d", intervalValue);
        return val;
    }

    return "NONE";
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A70178
void ICEUserChannelAudioMusic::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the current interval's command and music id.
  \param t  The take.
*/
// 0x82A70198
void ICEUserChannelAudioMusic::RenderUI(ICETake *t)
{
    mInfoList->Clear();

    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_AUDIO_MUSIC_CMD);
    if (cmd < eICE_NUM_AUDIO_MUSIC_CMD)
    {
        int id = t->GetValueInt(eICE_INTERVAL_AUDIO_MUSIC_ID);
        mInfoList->AddFormattedItem("cmd %s", gICEAudioMusicCmds[cmd]);
        mInfoList->AddFormattedItem("id %d", id);
    }

    mInfoList->Render();
}

/**
  \brief Runs an interval's command: Queue queues the NIS music track, Play plays it.
  \param cmd  The eICEAudioMusicCmds command.
  \param id   The music id.
*/
// 0x82A781F8
void ICEUserChannelAudioMusic::FireEvent(unsigned int cmd, unsigned int id)
{
    if (cmd == eICE_AUDIO_MUSIC_CMD_QUEUE)
        SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::Get().QueueNISMusic(id);
    else if (cmd == eICE_AUDIO_MUSIC_CMD_PLAY)
        SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::Get().PlayNISMusic(id);
}
