// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::HUD::TestComponent: a debug HUD screen that shows the total time played, refreshed once a second.

#include "testcomponent.h"

#include "be/be_stats.h"
#include "fe/fe.h"

namespace Sk8 {
namespace HUD {

/// The front-end manager singleton (sets the HUD screen's state).
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;

/// Screen states the test HUD's Apt screen understands (FrontEndManager::SetScreenState; no PDB enum).
enum
{
    kTestScreenState_Show = 1,
    kTestScreenState_Hide = 2,
    kTestScreenState_Refresh = 3,
};

enum
{
    /// Milliseconds between two updates of the shown time.
    kUpdateInterval = 1000
};

// 0x83829D38
/**
  \brief Creates the test HUD on its Apt screen with no time shown yet.
*/
TestComponent::TestComponent()
: AptHUDComponent(Sk8::FE::eSk8FEScreenState_TestHUD), mTicks(0), mTime(0.0f)
{
    mTimeBuffer[0] = 0;
}

// 0x83829DA8
/**
  \brief Shows or hides the loaded screen; nothing happens while it is not loaded or already in that state.
  \param show  true to show the screen, false to hide it.
*/
void TestComponent::Show(bool show)
{
    if (mLoadState != eHUDLoadState_Loaded)
        return;

    if (mVisible == show)
        return;

    if (show)
        TheFrontEndManager::Instance().SetScreenState(mScreenId, kTestScreenState_Show);
    else
        TheFrontEndManager::Instance().SetScreenState(mScreenId, kTestScreenState_Hide);

    mVisible = show;
}

// 0x83829E50
/**
  \brief Tells the visible screen to redraw its contents.
*/
void TestComponent::Refresh()
{
    if (mVisible)
        TheFrontEndManager::Instance().SetScreenState(mScreenId, kTestScreenState_Refresh);
}

// 0x83829EA0
/**
  \brief Nothing to clear.
*/
void TestComponent::Clear()
{
}

// 0x83829EA8
/**
  \brief Adds the frame time; once a second reads the total time played from the stats back end, formats it and
         refreshes the screen.
  \param dT  Frame time in milliseconds.
*/
void TestComponent::Update(unsigned int dT)
{
    mTicks += dT;

    if (mTicks < kUpdateInterval)
        return;

    const Sk8::BE::StatsBackEnd *statsBackEnd = (const Sk8::BE::StatsBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_STATS);
    mTime = statsBackEnd->GetStatsData(Sk8::BE::StatsBackEnd::eStatistic_Time_Played);

    LocalizeTime(mTime);

    mTicks -= kUpdateInterval;

    Refresh();
}

// 0x83829F58
/**
  \brief Formats a time as hours, minutes, seconds and hundredths into mTimeBuffer.
  \param time  Time in seconds; negative times show as 0.
*/
void TestComponent::LocalizeTime(float time)
{
    if (time < 0.0f)
    {
        time = 0.0f;
    }

    int hours = (int)(time / 3600.0f);
    int minutes = (int)(time / 60.0f - (float)(hours * 60));
    int seconds = (int)(time - (float)(hours * 60 * 60) - (float)(minutes * 60));
    int milliseconds = (int)((time - (float)(int)time) * 100.0f);

    // "milliseconds" are the hundredths FormatTime takes.
    EA::Localizer::LocalizerManager::FormatTime(mTimeBuffer, hours, minutes, seconds, milliseconds, false, EA::Localizer::eTIMER_FORMAT_FLAG_NONE);
}

} // namespace HUD
} // namespace Sk8
