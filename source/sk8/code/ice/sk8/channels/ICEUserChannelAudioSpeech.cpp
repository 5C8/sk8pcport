// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelAudioSpeech: the ICE channel that queues and plays NIS character speech as a scene's take reaches its
/// intervals. Laid out compactly so FireEvent's XCORE_PRINT calls sit on the lines the binary passes as __LINE__.

#include "iceuserchannelaudiospeech.h"
#include "audio/audiosystem.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "rw/core/string.h"

/// Editor names of the eICEAudioSpeechCmds commands.
const char *gICEAudioSpeechCmds[3] = { "None", "Queue", "Play" };

/// Editor names of the speaking characters, indexed by Sk8::Audio::eSk8Characters.
const char *gICEAudioSpeechCharacters[42] = {
    "Player", "Ladd", "Rodriquez", "Duffy", "Cole", "Dill", "Caroll", "Gonzales", "Way", "Haslam", "Chalmers",
    "Gallant", "Mackay", "Smith", "Kennedy", "Hsu", "Dyrdek", "Boykin", "Rattray", "Boulala", "Busenitz", "Joel",
    "Fabio", "Eric", "Shingo", "Slappy", "Freeway", "Sammy", "MikeHawk", "Photographer1", "Photographer2",
    "CameraMan", "Announcer", "ESPN", "Post", "Unknown", "TeenMale1", "TeenMale2", "TeenMale3", "TeenFemale1",
    "TeenFemale2", "TeenFemale3"
};

/**
  \brief Creates the speech channel handler (hidden, no interval reached yet) with its editor info list.
*/
// 0x82A74B38
ICEUserChannelAudioSpeech::ICEUserChannelAudioSpeech()
: mPreviousInterval(0xFFFF), mIsTakeChange(false), mTypeID(eICE_CHANNEL_AUDIO_SPEECH), mIconTexture(ICE::eIconNoTexture),
  mIconLabel("AudioSpeech"), mInfoList(NULL), mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A74C58
ICEUserChannelAudioSpeech::~ICEUserChannelAudioSpeech()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief A take is set up: no interval has been reached yet.
*/
// 0x82A70248
void ICEUserChannelAudioSpeech::OnTakeSetup()
{
    mPreviousInterval = 0xFFFF;
    mIsTakeChange = false;
}

/**
  \brief A take starts: no interval has been reached yet.
*/
// 0x82A70268
void ICEUserChannelAudioSpeech::OnTakeStart()
{
    mPreviousInterval = 0xFFFF;
    mIsTakeChange = false;
}

/**
  \brief The take changed: the first interval reached is skipped (its event belongs to the previous take).
*/
// 0x82A70288
void ICEUserChannelAudioSpeech::OnTakeChange()
{
    mPreviousInterval = 0xFFFF;
    mIsTakeChange = true;
}

/**
  \brief Start of a frame: while the active scene plays, fires every interval the take entered since the last frame.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A79578
void ICEUserChannelAudioSpeech::UpdateFrameBegin(ICETake *t, float dT)
{
    ICEScene *scene = TheICESceneManager->GetActiveScene();
    if (scene != NULL && scene->IsPlaying() && t != NULL)
    {
        unsigned short currentInterval = t->GetCurrentInterval(eICE_CHANNEL_AUDIO_SPEECH);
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
                    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_CMD, t->GetCurrentInterval(eICE_CHANNEL_AUDIO_SPEECH));
                    unsigned int character = t->GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_CHARACTER, currentInterval);
                    unsigned int id = t->GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_ID, currentInterval);
                    FireEvent(cmd, character, id);
                    mPreviousInterval = currentInterval;
                }
            }
            else
            {
                for (unsigned short interval = mPreviousInterval + 1; interval <= currentInterval; ++interval)
                {
                    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_CMD, interval);
                    unsigned int character = t->GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_CHARACTER, interval);
                    unsigned int id = t->GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_ID, interval);
                    FireEvent(cmd, character, id);
                }
                mPreviousInterval = currentInterval;
            }
        }
    }
}

/**
  \brief End of a frame: nothing to do.
*/
// 0x82A702A8
void ICEUserChannelAudioSpeech::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Timeline fill colour of an interval: orange when it holds a command.
  \return  OrangeBright or OrangeDark (highlighted or not), NULL for no take, no interval or command None.
*/
// 0x82A702B0
const ICE::Vector4 *ICEUserChannelAudioSpeech::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_CMD, interval) == eICE_AUDIO_SPEECH_CMD_NONE)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value in the editor: the command and the character wrap around, the speech id is free.
  \return  The new value, 0 for other elements.
*/
// 0x82A70370
unsigned int ICEUserChannelAudioSpeech::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    unsigned int value;
    if (elementIndex == eICE_INTERVAL_AUDIO_SPEECH_CMD)
    {
        value = ICE::SignedMod(currentValue + inc, eICE_NUM_AUDIO_SPEECH_CMD);
        if (value > eICE_AUDIO_SPEECH_CMD_PLAY)
            value = 0;
    }
    else if (elementIndex == eICE_INTERVAL_AUDIO_SPEECH_ID)
        value = currentValue + inc;
    else if (elementIndex == eICE_INTERVAL_AUDIO_SPEECH_CHARACTER)
    {
        value = ICE::SignedMod(currentValue + inc, Sk8::Audio::eSk8Character_Max);
        if (value > Sk8::Audio::eSk8Character_Max - 1)
            value = 0;
    }
    else
        value = 0;

    return value;
}

/**
  \brief Display label of an interval value: the command's or character's name, or the speech id.
  \return  The label ("NONE" for an unknown command, character or element).
*/
// 0x82A70408
const char *ICEUserChannelAudioSpeech::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    static char val[32];
    if (elementIndex == eICE_INTERVAL_AUDIO_SPEECH_CMD)
    {
        if (intervalValue < eICE_NUM_AUDIO_SPEECH_CMD)
            return gICEAudioSpeechCmds[intervalValue];
        return "NONE";
    }
    else if (elementIndex == eICE_INTERVAL_AUDIO_SPEECH_ID)
    {
        RwSnprintf(val, sizeof(val), "%d", intervalValue);
        return val;
    }
    else if (elementIndex == eICE_INTERVAL_AUDIO_SPEECH_CHARACTER)
    {
        if (intervalValue < Sk8::Audio::eSk8Character_Max)
            return gICEAudioSpeechCharacters[intervalValue];
        return "NONE";
    }

    return "NONE";
}

/**
  \brief Sets the channel's icon on its timeline bar.
*/
// 0x82A70568
void ICEUserChannelAudioSpeech::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the current interval's command and speech id.
*/
// 0x82A70588
void ICEUserChannelAudioSpeech::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_CMD);
    if (cmd < eICE_NUM_AUDIO_SPEECH_CMD)
    {
        int id = t->GetValueInt(eICE_INTERVAL_AUDIO_SPEECH_ID);
        mInfoList->AddFormattedItem("cmd %s", gICEAudioSpeechCmds[cmd]);
        mInfoList->AddFormattedItem("id %d", id);
    }
    mInfoList->Render();
}

/**
  \brief Runs an interval's command: Queue queues the character's speech line, Play plays it.
  \param cmd        The eICEAudioSpeechCmds command.
  \param character  The speaking Sk8::Audio::eSk8Characters character.
  \param id         The speech id.
*/
// 0x82A78378
void ICEUserChannelAudioSpeech::FireEvent(unsigned int cmd, unsigned int character, unsigned int id)
{
    if (cmd == eICE_AUDIO_SPEECH_CMD_QUEUE)
    {
        XCORE_PRINT("Scene", "[Scene] QueueNISSpeech %d %d\n", character, id);
        SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::Get().QueueNISSpeech((Sk8::Audio::eSk8Characters)character, id);
    }
    else if (cmd == eICE_AUDIO_SPEECH_CMD_PLAY)
    {
        XCORE_PRINT("Scene", "[Scene] PlayNISSpeech %d %d\n", character, id);
        SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::Get().PlayNISSpeech((Sk8::Audio::eSk8Characters)character, id);
    }
}
