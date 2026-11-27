// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The music system's chase mode: chase triggers from the AI chasers and the chase music state update.

#include "musicsystem.h"
#include "path/ipathtoreal.h"
#include "rw/audio/core/system.h"

#include <string.h>

// The prints report the original source lines (#line before each).

namespace Sk8 {
namespace Audio {

/// PathLib events of the game map's chase music (named for their use).
enum
{
    kChaseEventBegin = 0x237ED89,
    kChaseEventCaught = 0x2945272,
    kChaseEventEnd = 0x2B9B8F8,     ///< played on an escape and at the end of a chase
    kChaseControlBegin = 26         ///< the stream controller value a chase starts with
};

/**
  \brief Takes a chase trigger: updates the chase request (stage, cool-down) of the target state.
         Only used while the environment music plays (the default mode); a chase starts with
         CHASE_BEGIN.
  \param trigger      Chase stage or event.
  \param change       1 when the stage starts, 0 when it ends (CHASE_COOLDOWN takes both).
  \param triggerName  Name of the trigger (debugging, unused).
*/
// 0x828D1480
void MusicSystem::ChaseTrigger(MusicSystem::eChaseTrigger trigger, int change, const char *triggerName)
{
    if (!kEnableMusic)
        return;

    RecordTrigger(MUSIC_CHASE, trigger);

    if (mDefaultMode == MUSIC_NONE || mDefaultMode != MUSIC_ENVIRONMENT)
        return;
    if (mTargetState.mMode != MUSIC_CHASE && trigger != CHASE_BEGIN)
        return;

    MusicChaseData chaseData;
    chaseData.Init();
    if (mTargetState.mMode == MUSIC_CHASE)
        chaseData = mTargetState.mStateData.chase;

    if ((change == 1 || trigger == CHASE_COOLDOWN) && change != 0)
    {
        switch (trigger)
        {
        case CHASE_BEGIN:
            if (chaseData.trigger == CHASE_MAX)
            {
                chaseData.trigger = CHASE_BEGIN;
                chaseData.cooldown = false;
                chaseData.gluemode = false;
            }
            break;
        case CHASE_CHASING:
            chaseData.cooldown = false;
            chaseData.trigger = CHASE_CHASING;
            break;
        case CHASE_CLOSEBEHIND:
            chaseData.cooldown = false;
            chaseData.trigger = CHASE_CLOSEBEHIND;
            break;
        case CHASE_COOLDOWN:
            chaseData.gluemode = false;
            chaseData.cooldown = change == 1;
            break;
        case CHASE_END:
            // A chase that was caught or escaped keeps that ending.
            if (chaseData.trigger != CHASE_CAUGHT && chaseData.trigger != CHASE_ESCAPE)
                chaseData.trigger = CHASE_END;
            break;
        case CHASE_CAUGHT:
        case CHASE_ESCAPE:
            chaseData.trigger = trigger;
            break;
        default:
            break;
        }

        if (chaseData.trigger == CHASE_MAX)
            return;

        if (mCurrentState.mMode == MUSIC_CHASE && mTargetState.mMode == MUSIC_CHASE &&
            mCurrentState.mStateData.chase.Equals(chaseData))
        {
            return;
        }

        mTargetState.SetMode(MUSIC_CHASE);
        mStateReady = false;
        mTargetState.mStateData.chase = chaseData;
    }
}

/**
  \brief Moves the chase music towards the target chase request: starts the chase stream, plays
         the caught/escape/end events and sets the stream intensity from the cool-down and glue
         modes. Some time after a chase ended, waits for the stream to stop and resets the music.
  \return true when the state was updated, false while waiting for the stream to stop.
*/
// 0x828DEA00
bool MusicSystem::UpdateChaseState()
{
    MusicChaseData currentState = mCurrentState.mStateData.chase;
    MusicChaseData targetState = mTargetState.mStateData.chase;

    const double now = rw::audio::core::System::GetInstance()->GetTime();
    const double timeSinceChaseEnd = now - mLastChaseEndTime;

    // mLastChaseEndTime is 0 (the difference is the time itself) until a chase ended.
    if (timeSinceChaseEnd < now && timeSinceChaseEnd > 3.5)
    {
        // Done once the stream stopped (no node playing).
        if (mCurrentNodeID < 0)
        {
#line 121
            XCORE_PRINT("AudioMusic", "[MUSIC] CHASE MUSIC DONE\n");
            mCurrentState.mMode = MUSIC_INIT;
            mTargetState.mMode = MUSIC_INIT;
            MusicTrigger(ALL_RESET);
            mLastChaseEndTime = 0.0;
            mStateReady = false;
            return true;
        }

        return false;
    }

    if (!currentState.Equals(targetState))
    {
        char reportbuf[512] = "";
        currentState.Compare(targetState, reportbuf);
#line 137
        XCORE_PRINT("AudioMusic", "[MUSIC] UpdateChaseState because %s\n", reportbuf);
    }

    char caseName[32] = "";

    if (targetState.trigger != currentState.trigger)
    {
        switch (targetState.trigger)
        {
        case CHASE_CHASING:
        {
#line 155
            XCORE_PRINT("AudioMusic", "[MUSIC] INIT CHASE\n");
            ResetStream();
            char variable[] = "chaser";
            PATH_setnamedvalue(kMusicAllPathTracks, variable, 0);
            MapStreamChannels(mpStreamImp, STEREO_NORMAL);
            PATH_control(kMusicTrackGame, kChaseControlBegin);
            PATH_event(kMusicTrackGame, kChaseEventBegin);
            strcpy(caseName, "START_CHASE\n");
            break;
        }
        case CHASE_CAUGHT:
            PATH_event(kMusicTrackGame, kChaseEventCaught);
            mLastChaseEndTime = rw::audio::core::System::GetInstance()->GetTime();
            strcpy(caseName, "CAUGHT\n");
            break;
        case CHASE_ESCAPE:
            PATH_event(kMusicTrackGame, kChaseEventEnd);
            mLastChaseEndTime = rw::audio::core::System::GetInstance()->GetTime();
            strcpy(caseName, "ESCAPE\n");
            break;
        case CHASE_END:
            PATH_event(kMusicTrackGame, kChaseEventEnd);
            mLastChaseEndTime = rw::audio::core::System::GetInstance()->GetTime();
            strcpy(caseName, "END_CHASE\n");
            break;
        default:
            break;
        }
    }

    // Intensity level: 0 while cooling down, 2 in glue mode, else 1; levels above 0 take the
    // stream controller value from the tweaks' chase thresholds.
    int intensityLevel = 1;
    if (targetState.cooldown)
        intensityLevel = 0;
    if (targetState.gluemode)
        intensityLevel = 2;

    unsigned int controlValue = 1;
    if (intensityLevel > 0)
        controlValue = mMusicTweaks.chase_intensity_thresholds(intensityLevel - 1) + 1;

    if (caseName[0] != '\0')
    {
#line 208
        XCORE_PRINT("AudioMusic", "[MUSIC] %s, cooldown=%d, gluemode=%d\n", caseName, targetState.cooldown, targetState.gluemode);
    }

    if (targetState.cooldown != currentState.cooldown || targetState.gluemode != currentState.gluemode)
        PATH_control(kMusicTrackGame, controlValue);

    mStateReady = true;
    DebugOverlayPrint2D(300, 40, 80, false, "MUSIC-Chase : cooldown=%d, gluemode=%d", targetState.cooldown, targetState.gluemode);
    return true;
}

} // namespace Audio
} // namespace Sk8
