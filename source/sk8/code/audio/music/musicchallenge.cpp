// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The music system's challenge mode: challenge triggers and the race music state update (race
/// intensity from the local skater's rank and split time).

#include "musicsystem.h"
#include "path/ipathtoreal.h"
#include "presentation/presentation.h"
#include "rw/audio/core/system.h"
#include "sim/sim.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/challengestatus.h"

#include <string.h>

// The prints report the original source lines (#line before each).

namespace Sk8 {
namespace Audio {

/// PathLib events of the game map's race music (named for their use).
enum
{
    kRaceEventStart = 0x23BE42D,
    kRaceEventWin = 0x2C17631,
    kRaceEventLose = 0x288B48E,     ///< played on a loss and on an abort
    kRaceEventCrash = 0x2D6D1FF,    ///< the local skater wipes out
    kRaceEventRecover = 0x27E237B   ///< the local skater recovered from the wipeout
};

/**
  \brief Takes a challenge trigger. Only used while the environment music plays (the default mode)
         and no chase runs. A challenge with an id plays its own (environment) play list: the
         triggers stop, start, pause and fade that stream. Without an id (races) the trigger goes
         into the challenge request of the target state.
  \param trigger        Challenge stage.
  \param id             Play list of the challenge's music, 0 for the race music.
  \param challengeType  Type of the challenge (the environment identifier of its music).
*/
// 0x828DEF10
void MusicSystem::ChallengeTrigger(MusicSystem::eChallengeTrigger trigger, unsigned __int64 id, Sk8::Challenge::eChallengeTypes challengeType)
{
    if (!kEnableMusic)
        return;

    RecordTrigger(MUSIC_CHALLENGE, trigger);

    if (mCurrentState.mMode == MUSIC_CHASE || mDefaultMode != MUSIC_ENVIRONMENT)
        return;

    if (id != 0)
    {
        switch (trigger)
        {
        case CHALLENGE_COUNTDOWN:
            StopStream();
            mAllContestRoundsOver = false;
            break;
        case CHALLENGE_START:
            if (!mEnableMusic)
            {
                StopStream();
                mEnableMusic = true;
            }
            PATH_setvolume(kMusicTracksAll, 127);
            mbInNotifySphere = false;
            mAllContestRoundsOver = false;
            EnvironmentTrigger(ENV_QUAD, id, QUAD_FAKESURROUND, challengeType, -1);
            break;
        case CHALLENGE_ENDROUND:
            // Fade the four channels out over 15 seconds.
            if (PATH_lock("MusicSystem::ChallengeTrigger", kMusicPathLockWaitForever))
            {
                PATH_channelsvolumefade(kMusicTrackWorld, 0, 0, 15000, 1);
                PATH_channelsvolumefade(kMusicTrackWorld, 2, 0, 15000, 1);
                PATH_channelsvolumefade(kMusicTrackWorld, 1, 0, 15000, 1);
                PATH_channelsvolumefade(kMusicTrackWorld, 3, 0, 15000, 1);
                PATH_unlock();
            }
            break;
        case CHALLENGE_WIN:
        case CHALLENGE_LOSE:
            StopStream();
            break;
        case CHALLENGE_ABORT:
        case CHALLENGE_OVER:
            // A mega ramp contest has no further rounds.
            if (challengeType == Sk8::Challenge::eChallengeTypes_MegaRamp)
                mAllContestRoundsOver = true;
            if (!mAllContestRoundsOver)
                MusicTrigger(ALL_PAUSE);
            break;
        case CHALLENGE_EXIT:
            MusicTrigger(ALL_RESET);
            mAllContestRoundsOver = true;
            break;
        default:
            break;
        }
    }
    else
    {
        MusicChallengeData challengeData;
        challengeData.trigger = CHALLENGE_MAX;
        challengeData.id = -1;
        challengeData.inWipeout = false;
        challengeData.challengeOver = false;
        challengeData.intensity = 0;
        challengeData.resumenode = -1;

        // Outside the challenge mode only the countdown and the start begin a challenge.
        if (mTargetState.mMode == MUSIC_CHALLENGE)
            challengeData = mTargetState.mStateData.challenge;
        else if (trigger > CHALLENGE_START)
            return;

        challengeData.trigger = trigger;
        challengeData.id = static_cast<int>(id);

        if (mCurrentState.mMode != MUSIC_CHALLENGE || mTargetState.mMode != MUSIC_CHALLENGE ||
            !mCurrentState.mStateData.challenge.Equals(challengeData))
        {
            mTargetState.SetMode(MUSIC_CHALLENGE);
            mTargetState.mStateData.challenge = challengeData;
            mStateReady = false;
        }
    }
}

/**
  \brief Moves the race music towards the target challenge request: plays the stage events, the
         wipeout/recover events of the local skater, and sets the intensity from the race
         (winning, neck and neck, losing). After the race the music returns to the reset state once
         the stream stopped.
  \return true when the state was updated.
*/
// 0x828DF2A0
bool MusicSystem::UpdateChallengeState()
{
    static int raceIntensityWas = -1;
    static double sLastChallengePrintTime = 0.0;

    bool changed = false;

    if (mCurrentState.mStateData.challenge.id != mTargetState.mStateData.challenge.id)
    {
        char challengename[] = "racer";
        PATH_setnamedvalue(kMusicTrackGame, challengename, mTargetState.mStateData.challenge.id);
    }

    if (mCurrentState.mStateData.challenge.trigger != mTargetState.mStateData.challenge.trigger)
    {
        PATH_lock("MusicSystem::UpdateChallengeState", kMusicPathLockWaitForever);

        switch (mTargetState.mStateData.challenge.trigger)
        {
        case CHALLENGE_COUNTDOWN:
            kRaceIntensity.Set(6);
            mTargetState.mStateData.challenge.intensity = mMusicTweaks.race_intensity_thresholds(1) + 1;
            MapStreamChannels(mpStreamImp, STEREO_NORMAL);
            ResetStream();
            PATH_event(kMusicTrackGame, kRaceEventStart);
            PATH_unlock();
            break;
        case CHALLENGE_START:
            // Only when no node plays yet (the countdown already started it otherwise).
            if (mCurrentNodeID >= 0)
            {
                PATH_unlock();
                break;
            }
            MapStreamChannels(mpStreamImp, STEREO_NORMAL);
            ResetStream();
            PATH_event(kMusicTrackGame, kRaceEventStart);
            PATH_unlock();
            break;
        case CHALLENGE_WIN:
            PATH_event(kMusicTrackGame, kRaceEventWin);
            PATH_unlock();
            break;
        case CHALLENGE_LOSE:
        case CHALLENGE_ABORT:
            PATH_event(kMusicTrackGame, kRaceEventLose);
            PATH_unlock();
            break;
        case CHALLENGE_ENDROUND:
        case CHALLENGE_OVER:
            PATH_stop(kMusicTrackGame);
            PATH_unlock();
            break;
        default:
            PATH_unlock();
            break;
        }

        changed = true;
    }
    else
    {
        const AudioPresentation::SkaterData *localSkater = Presentation::Get()->GetAudioPresentation().GetLocalSkater();
        const bool inWipeout = localSkater != NULL ? localSkater->isWipingOut : false;

        if (inWipeout != mTargetState.mStateData.challenge.inWipeout && mTargetState.mStateData.challenge.trigger == CHALLENGE_START)
        {
            unsigned int event;
            if (inWipeout)
            {
#line 191
                XCORE_PRINT("AudioMusic", "[MUSIC][Race]  ... wipeout!\n");
                event = kRaceEventCrash;
            }
            else
            {
#line 196
                XCORE_PRINT("AudioMusic", "[MUSIC][Race]  ... recovered.\n");
                event = kRaceEventRecover;
            }

            PATH_event(kMusicTrackGame, event);
            mTargetState.mStateData.challenge.inWipeout = inWipeout;
            changed = true;
        }
    }

    // The race intensity console variable overrides the intensity when it changes.
    const int raceIntensity = kRaceIntensity;
    if (raceIntensityWas != raceIntensity)
    {
        raceIntensityWas = kRaceIntensity;
        mTargetState.mStateData.challenge.intensity = raceIntensity * 10 + 1;
    }

    // The race state is printed at most every half second.
    const bool print = rw::audio::core::System::GetInstance()->GetTime() - sLastChallengePrintTime > 0.5;
    if (print)
        sLastChallengePrintTime = rw::audio::core::System::GetInstance()->GetTime();

    if (mTargetState.mStateData.challenge.id == 0)
    {
        Challenge::cChallengeStatus &status = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();

        int rank = -1;
        float splitTime = 0.0f;
        float timeLeft = 0.0f;
        float closeness = 0.0f;
        const int localPlayerID = status.GetLocalPlayerID();

        for (int playerIndex = 0; playerIndex < status.GetNumSkaters(); ++playerIndex)
        {
            Challenge::SkaterInfo skater = status.GetSkaterInfo(playerIndex);

            if (localPlayerID == playerIndex)
            {
                rank = skater.GetRanking();
                splitTime = skater.GetSplitTime();
                timeLeft = skater.GetEstimatedTimeToFinish();
            }
            else if (skater.GetRanking() - 1 == rank && splitTime == 0.0f)
            {
                // The skater right behind the local one: how far ahead the local skater is.
                splitTime = -skater.GetSplitTime();
            }

            if (print)
            {
#line 287
                XCORE_PRINT("AudioMusic", "[MUSIC][Race] playerID %d rank=%d, splitTime=%f, timeLeft=%f, laps=%d time=%.2f, lastWayPoint=%d missed=%d\n", playerIndex, skater.GetRanking(), skater.GetSplitTime(), skater.GetEstimatedTimeToFinish(), skater.GetLapsCompleted(), skater.GetLapTime(), skater.GetLastWayPoint(), skater.GetWayPointMissed());
            }
        }

        // Closeness: the split time against the time left (0 when either is unknown).
        if (splitTime != 0.0f && timeLeft != 0.0f)
        {
            closeness = splitTime / timeLeft;
            if (closeness < 0.0f)
                closeness = -closeness;
        }

        char stateMsg[32] = "";

        if (rank == 0)
        {
            mTargetState.mStateData.challenge.intensity = mMusicTweaks.race_intensity_thresholds(1) + 1;
            strcpy(stateMsg, "winning");
        }
        else if (closeness < mMusicTweaks.musicTweaks().raceIsClose)
        {
            mTargetState.mStateData.challenge.intensity = mMusicTweaks.race_intensity_thresholds(0) + 1;
            strcpy(stateMsg, "neck & neck");
        }
        else
        {
            mTargetState.mStateData.challenge.intensity = 1;
            strcpy(stateMsg, "losing");
        }

        if (print)
        {
#line 324
            XCORE_PRINT("AudioMusic", "[MUSIC][Race] splitTime=%.2f, rank=d, timeLeft=%.2f, intensity=%d, closeness=%.2f\n", splitTime, rank, timeLeft, mTargetState.mStateData.challenge.intensity, closeness);
        }

        if (DebugOverlayPrint2D(300, 40, 80, false, "MUSIC/Race : Split-time  Rank  Time-left  Closeness  Intensity"))
        {
            // Overlay columns.
            static int splitX = 420;
            static int rankX = 490;
            static int timeLeftX = 540;
            static int closeX = 640;
            static int intensityX = 700;

            DebugOverlayPrint2D(splitX, 60, 90, true, "%2.2f", splitTime);
            DebugOverlayPrint2D(rankX, 60, 90, true, "%d", rank);
            DebugOverlayPrint2D(timeLeftX, 60, 90, true, "%2.2f", timeLeft);
            DebugOverlayPrint2D(closeX, 60, 90, true, "%.2f", closeness);
            DebugOverlayPrint2D(intensityX, 60, 90, true, "%d (%s)", mTargetState.mStateData.challenge.intensity, stateMsg);
        }
    }

    if (mTargetState.mStateData.challenge.intensity != mCurrentState.mStateData.challenge.intensity)
    {
        PATH_control(kMusicTrackGame, mTargetState.mStateData.challenge.intensity);
        changed = true;
    }

    // The race is over and the stream stopped: back to the reset state.
    if (mTargetState.mStateData.challenge.trigger >= CHALLENGE_WIN && mCurrentNodeID == -1)
    {
        PATH_control(kMusicTrackGame, 0);
        MusicTrigger(ALL_RESET);
        mStateReady = false;
        return false;
    }

    return changed;
}

} // namespace Audio
} // namespace Sk8
