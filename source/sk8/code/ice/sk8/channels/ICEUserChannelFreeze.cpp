// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelFreeze: the ICE channel whose intervals freeze the scene player (for a number of frames or for
/// good), trigger the photo shot and killable notifications, or jump the active scene to a frame.

#include "iceuserchannelfreeze.h"

#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgnischallengenotify.h"
#include "generated/eventsys/messages/cmsgnisfeevent.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "rw/core/string.h"
#include "scene/isceneplayer.h"
#include "scene/scenemanager.h"
#include "sim/sim.h"

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

/// Length of one ICE frame in seconds (ICE takes count frames at 30 per second).
#define ICE_SECONDS_PER_FRAME (1.0f / 30.0f)

enum
{
    /// cMsgNISFEEvent id of the photo shot: the "Take_Photo" entry of gICEOverlayNames.
    kNISFEEventTakePhoto = 63,
    /// cMsgNISChallengeNotify notification id: the skater may now be killed (bailed) in the NIS.
    kNISNotificationKillable = 3,
};

/// Editor names of the eICEFreezeCmds commands.
const char *gICEFreezeCmds[8] = { "None", "Timeout", "Permanent", "Owned", "PhotoShot", "PhotoDisplay", "Killable", "Jump" };

/**
  \brief Creates the freeze channel handler (hidden, no interval reached yet) with its editor info list.
*/
// 0x82A74E48
ICEUserChannelFreeze::ICEUserChannelFreeze()
: mPreviousInterval(0xFFFF), mIsTakeChange(false), mTypeID(eICE_CHANNEL_FREEZE), mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Freeze"), mInfoList(NULL), mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A74F70
ICEUserChannelFreeze::~ICEUserChannelFreeze()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief A take starts: no interval has been reached yet.
*/
// 0x82A70990
void ICEUserChannelFreeze::OnTakeStart()
{
    mPreviousInterval = 0xFFFF;
}

/**
  \brief The take changed: the first interval reached is skipped (its event belongs to the previous take).
*/
// 0x82A709A0
void ICEUserChannelFreeze::OnTakeChange()
{
    mPreviousInterval = 0xFFFF;
    mIsTakeChange = true;
}

/**
  \brief Start of a frame: while the active scene plays, fires every interval the take entered since the last frame.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A7A688
void ICEUserChannelFreeze::UpdateFrameBegin(ICETake *t, float dT)
{
    ICEScene *scene = TheICESceneManager->GetActiveScene();
    if (scene != NULL && scene->IsPlaying() && t != NULL)
    {
        unsigned short currentInterval = t->GetCurrentInterval(eICE_CHANNEL_FREEZE);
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
                    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_FREEZE_CMD, t->GetCurrentInterval(eICE_CHANNEL_FREEZE));
                    unsigned int frames = t->GetValueInt(eICE_INTERVAL_FREEZE_TIME, currentInterval);
                    FireEvent(cmd, frames);
                    mPreviousInterval = currentInterval;
                }
            }
            else
            {
                for (unsigned short interval = mPreviousInterval + 1; interval <= currentInterval; ++interval)
                {
                    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_FREEZE_CMD, interval);
                    unsigned int frames = t->GetValueInt(eICE_INTERVAL_FREEZE_TIME, interval);
                    FireEvent(cmd, frames);
                }
                mPreviousInterval = currentInterval;
            }
        }
    }
}

/**
  \brief End of a frame: nothing to do.
*/
// 0x82A709C0
void ICEUserChannelFreeze::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Timeline fill colour of an interval: orange when it holds a command.
  \return  OrangeBright or OrangeDark (highlighted or not), NULL for no take, no interval or command None.
*/
// 0x82A709C8
const ICE::Vector4 *ICEUserChannelFreeze::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_FREEZE_CMD, interval) == eICE_FREEZE_CMD_NONE)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an interval value in the editor: the command wraps through the eICEFreezeCmds, the frame count is free.
  \return  The new value, 0 for other elements.
*/
// 0x82A70A88
unsigned int ICEUserChannelFreeze::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    unsigned int value;
    if (elementIndex == eICE_INTERVAL_FREEZE_CMD)
    {
        value = ICE::SignedMod(currentValue + inc, eICE_NUM_FREEZE_CMD);
        if (value > eICE_FREEZE_CMD_JUMP)
            value = 0;
    }
    else if (elementIndex == eICE_INTERVAL_FREEZE_TIME)
        value = currentValue + inc;
    else
        value = 0;
    return value;
}

/**
  \brief Display label of an interval value: the command's name or the frame count.
  \return  The label ("NONE" for an unknown command or element).
*/
// 0x82A70AF8
const char *ICEUserChannelFreeze::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    static char val[32];
    if (elementIndex == eICE_INTERVAL_FREEZE_CMD)
    {
        if (intervalValue < eICE_NUM_FREEZE_CMD)
            return gICEFreezeCmds[intervalValue];
        return "NONE";
    }
    else if (elementIndex == eICE_INTERVAL_FREEZE_TIME)
    {
        RwSnprintf(val, sizeof(val), "%d", intervalValue);
        return val;
    }
    return "NONE";
}

/**
  \brief Sets the channel's icon on its timeline bar.
*/
// 0x82A70BE8
void ICEUserChannelFreeze::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the current interval's command and frame count.
*/
// 0x82A70C08
void ICEUserChannelFreeze::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    unsigned int cmd = t->GetValueInt(eICE_INTERVAL_FREEZE_CMD);
    if (cmd < eICE_NUM_FREEZE_CMD)
    {
        int frames = t->GetValueInt(eICE_INTERVAL_FREEZE_TIME);
        mInfoList->AddFormattedItem("cmd %s", gICEFreezeCmds[cmd]);
        mInfoList->AddFormattedItem("frames %d", frames);
    }
    mInfoList->Render();
}

/**
  \brief Runs an interval's command.
  \param cmd     The eICEFreezeCmds command: Timeout and Owned freeze the scene player for frames frames (Timeout
                 also logs it), Permanent freezes it until something else resets it, PhotoShot freezes like Owned
                 while the player runs and tells the front end to take the photo, Killable tells the challenge
                 system (not in the editor), Jump moves the active scene to frame frames.
  \param frames  The interval's frame count (30 per second).
*/
// 0x82A798D0
#line 210
void ICEUserChannelFreeze::FireEvent(unsigned int cmd, unsigned int frames)
{
    if (cmd == eICE_FREEZE_CMD_TIMEOUT)
    {
        if (frames != 0)
        {
            Sk8::Scene::IScenePlayer *scenePlayer = SceneManagerSingleton::Get().Player();

            XCORE_ASSERT(scenePlayer);
            scenePlayer->SetFreezeTimeMult(0.0f);
            float seconds = frames * ICE_SECONDS_PER_FRAME;
            scenePlayer->SetFreezeResetCounter(seconds);
            XCORE_PRINT("Scene", "[Scene] Freezing for %f seconds\n", seconds);
        }
    }
    else if (cmd == eICE_FREEZE_CMD_PERMANENT)
    {
        Sk8::Scene::IScenePlayer *scenePlayer = SceneManagerSingleton::Get().Player();

        XCORE_ASSERT(scenePlayer);
        scenePlayer->SetFreezeTimeMult(0.0f);
        XCORE_PRINT("Scene", "[Scene] Freezing permanently\n");
    }
    else if (cmd == eICE_FREEZE_CMD_OWNED)
    {
        if (frames != 0)
        {
            Sk8::Scene::IScenePlayer *scenePlayer = SceneManagerSingleton::Get().Player();

            XCORE_ASSERT(scenePlayer);
            scenePlayer->SetFreezeTimeMult(0.0f);
            scenePlayer->SetFreezeResetCounter(frames * ICE_SECONDS_PER_FRAME);
        }
    }
    else if (cmd == eICE_FREEZE_CMD_PHOTO_SHOT)
    {
        Sk8::Scene::IScenePlayer *scenePlayer = SceneManagerSingleton::Get().Player();
        XCORE_ASSERT(scenePlayer);

        // Only while the player is running (not already frozen or paused).
        if (scenePlayer->GetDeltaTimeMult() > 0.0f)
        {
            if (frames != 0)
            {
                scenePlayer->SetFreezeTimeMult(0.0f);
                scenePlayer->SetFreezeResetCounter(frames * ICE_SECONDS_PER_FRAME);
            }

            cMsgNISFEEvent msg(kNISFEEventTakePhoto);
            FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);

#line 260
            XCORE_PRINT("Scene", "[Scene] Sent photo shot message\n");
        }
    }
    else if (cmd == eICE_FREEZE_CMD_PHOTO_DISPLAY)
    {
        // Nothing to do here.
    }
    else if (cmd == eICE_FREEZE_CMD_KILLABLE)
    {
        // The editor plays scenes outside the game: no challenge to tell.
        if (!TheICEManager.IsEditorOn())
        {
            cMsgNISChallengeNotify msg(kNISNotificationKillable);
            SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

#line 288
            XCORE_PRINT("Scene", "[Scene] Sent killable message\n");
        }
    }
    else if (cmd == eICE_FREEZE_CMD_JUMP)
    {
        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene != NULL)
            scene->SetTime(frames * ICE_SECONDS_PER_FRAME);
    }
}
