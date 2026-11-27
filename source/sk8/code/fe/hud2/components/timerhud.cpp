// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::HUD::TimerHUD: the HUD readout of the active mission's timer (race countdowns, elapsed time) or of the
/// distance to the follow-me mission's leader.

#include "timerhud.h"

#include "be/missions/be_followmemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/localize/languagemanager.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"

namespace Sk8 {
namespace HUD {

/// The front-end manager singleton (sets the HUD screen's state).
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;
/// The simulation singleton (owns the challenge system).
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

/// Screen states the timer HUD's Apt screen understands (FrontEndManager::SetScreenState; no PDB enum).
enum
{
    kTimerScreenState_Show = 1,
    kTimerScreenState_Hide = 2,
    kTimerScreenState_Refresh = 3,
    kTimerScreenState_LowTimeStart = 4,     ///< The time left dropped to TIMERHUD_LOW_TIME or below.
    kTimerScreenState_LowTimeEnd = 5,       ///< The time left rose above TIMERHUD_LOW_TIME again.
};

enum
{
    /// Updates between two readings of the timer or distance.
    kUpdateFrames = 5
};

/// Seconds left at and below which the timer shows red and the screen is told time is running out (a macro: a const
/// float would be loaded from its own storage at /Od, where the binary loads the literal).
#define TIMERHUD_LOW_TIME 5.0f

/// Fraction of the follow-me mission's maximum distance above which the distance shows red.
#define TIMERHUD_FAR_DISTANCE_FRACTION 0.6f

/// Localized string labels (hashes) UpdateTime formats the seconds of an under-a-minute timer with; their text
/// lives in the language data, not in the binary (MissionCmdTranslator::sMethod_GetTimerHUDText uses the same).
enum
{
    kLabel_TimerSecondsUnderTen = 0xFCD52836,
    kLabel_TimerSeconds = 0x0B896F95
};

// 0x8382F630
/**
  \brief Creates the timer HUD on its Apt screen, in time mode, drawn white.
*/
TimerHUD::TimerHUD()
: AptHUDComponent(Sk8::FE::eSk8FEScreenState_TimerHUD), mTicks(0), mTime(0.0f), mMode(eTimerMode_Time), mColour(eTimerColour_White)
{
    mTimeBuffer[0] = 0;
}

// 0x8382F6B8
/**
  \brief Shows (after clearing the readout) or hides the loaded screen; nothing happens while it is not loaded or
         already in that state.
  \param show  true to show the screen, false to hide it.
*/
void TimerHUD::Show(bool show)
{
    if (mLoadState != eHUDLoadState_Loaded)
        return;

    if (mVisible == show)
        return;

    if (show)
    {
        Clear();
        TheFrontEndManager::Instance().SetScreenState(mScreenId, kTimerScreenState_Show);
    }
    else
    {
        TheFrontEndManager::Instance().SetScreenState(mScreenId, kTimerScreenState_Hide);
    }

    mVisible = show;
}

// 0x8382F778
/**
  \brief Tells the visible screen to redraw its contents.
*/
void TimerHUD::Refresh()
{
    if (mVisible)
        TheFrontEndManager::Instance().SetScreenState(mScreenId, kTimerScreenState_Refresh);
}

// 0x8382F7C8
/**
  \brief Resets the readout to "#" in white and refreshes the screen.
*/
void TimerHUD::Clear()
{
    mTime = 0.0f;
    rw::core::stdc::Snprintf(mTimeBuffer, sizeof(mTimeBuffer), "#");
    mColour = eTimerColour_White;
    Refresh();
}

// 0x8382F838
/**
  \brief Formats the distance to the follow-me mission's leader; red when it is more than TIMERHUD_FAR_DISTANCE_FRACTION of
         the mission's maximum distance.
*/
void TimerHUD::UpdateDistance()
{
    float distance = Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetDistance();
    int maxDistance = Sk8::BE::MissionBackEndManager::GetFollowMeMission()->GetMaxDistance();

    float percentage = 0.0f;
    // Binary quirk, kept: the test lets a maximum distance of 0 through (a float division by zero).
    if (maxDistance >= 0)
        percentage = distance / (float)maxDistance;

    if (percentage > TIMERHUD_FAR_DISTANCE_FRACTION)
        mColour = eTimerColour_Red;
    else
        mColour = eTimerColour_White;

    Sk8::FE::LanguageManager::FormatDistance(mTimeBuffer, distance);

    Refresh();
}

// 0x8382F910
/**
  \brief Formats the active mission's time: a race's challenge or expiring time, otherwise the mission's own clock
         (seconds under a minute through a localized label), drawn red at TIMERHUD_LOW_TIME or less. Refreshes the screen
         when the readout changed.
*/
void TimerHUD::UpdateTime()
{
    if (Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        mTime = 0.0f;
        return;
    }

    float time = 0.0f;
    bool needsRefresh = false;
    int hours, minutes, seconds;
    int milliseconds = 0;
    Sk8::BE::BaseMissionBackEnd *missionBE = Sk8::BE::MissionBackEndManager::GetActiveMission();
    Sk8::Challenge::eChallengeTypes challengeType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();

    // Races time through the challenge status.
    if (challengeType == Sk8::Challenge::eChallengeTypes_DeathRace || challengeType == Sk8::Challenge::eChallengeTypes_SpotRace)
    {
        Sk8::Challenge::cChallengeStatus &cs = SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus();

        if (Sk8::BE::MissionBackEndManager::IsOnlineMission() && cs.GetExpiringTime() < 0.0f)
        {
            time = cs.GetChallengeTime();
            missionBE->GetTimeFromFloat(time, hours, minutes, seconds, milliseconds, false);
            EA::Localizer::LocalizerManager::FormatTime(mTimeBuffer, minutes, seconds, milliseconds, true, EA::Localizer::eTIMER_FORMAT_FLAG_NONE);
        }
        else
        {
            // Binary quirk, kept: the expiring time is converted but never formatted into mTimeBuffer.
            time = cs.GetExpiringTime();
            missionBE->GetTimeFromFloat(time, hours, minutes, seconds, milliseconds, true);
        }

        needsRefresh = true;
    }
    else
    {
        time = missionBE->GetTickCount();
        missionBE->GetTimeFromFloat(time, hours, minutes, seconds, milliseconds, true);

        EA::Localizer::LocalizerManager::FormatTime(mTimeBuffer, minutes, seconds, milliseconds, true,
            EA::Localizer::eTIMER_FORMAT_FLAG_SHOW_UNUSED_DIGITS | EA::Localizer::eTIMER_FORMAT_FLAG_DONT_SHOW_MS);

        if (minutes == 0)
        {
            // Under a minute: show the seconds through a localized label, from the formatted time without its
            // first character.
            char buf2[16];

            if (seconds < 10)
            {
                EA::Localizer::LocalizerManager::FormatString(buf2, kLabel_TimerSecondsUnderTen, &mTimeBuffer[1]);
            }
            else
            {
                EA::Localizer::LocalizerManager::FormatString(buf2, kLabel_TimerSeconds, &mTimeBuffer[1]);
            }

            rw::core::stdc::Snprintf(mTimeBuffer, sizeof(mTimeBuffer), "%s", buf2);
        }

        // The shown whole seconds changed.
        if (rw::math::vpu::Ceil(time) != rw::math::vpu::Ceil(mTime))
        {
            needsRefresh = true;
        }

        if (time <= TIMERHUD_LOW_TIME && mTime > TIMERHUD_LOW_TIME)
            TheFrontEndManager::Instance().SetScreenState(mScreenId, kTimerScreenState_LowTimeStart);
        else if (mTime <= TIMERHUD_LOW_TIME && time > TIMERHUD_LOW_TIME)
            TheFrontEndManager::Instance().SetScreenState(mScreenId, kTimerScreenState_LowTimeEnd);

        mTime = time;

        if (mTime <= TIMERHUD_LOW_TIME)
        {
            mColour = eTimerColour_Red;
        }
        else
        {
            mColour = eTimerColour_White;
        }
    }

    if (needsRefresh)
        Refresh();
}

// 0x8382FC80
/**
  \brief Every kUpdateFrames updates, reads the timer or the distance, as the mode says.
  \param dT  Frame time (unused).
*/
void TimerHUD::Update(unsigned int dT)
{
    ++mTicks;

    if (mTicks < kUpdateFrames)
        return;

    mTicks = 0;

    switch (mMode)
    {
    case eTimerMode_Time:
        UpdateTime();
        break;

    case eTimerMode_Distance:
        UpdateDistance();
        break;
    }
}

} // namespace HUD
} // namespace Sk8
