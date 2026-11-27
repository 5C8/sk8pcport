// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::HookManager::JuiceHookManager: the game's hooks into the Juice metrics tool. Each hook is
/// filtered by its group, channel and level, then sent to the Juice connection as an event, asset
/// hit, stat, tracker, assert or memory report; also the per-thread frame-time metrics.

#include "juicehookmanager.h"

#include "inireader.h"
#include "be/be.h"
#include "be/be_game.h"
#include "challenge/stategraph/activity.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/eventsys/messages/cmsgworldpainter_keychange.h"
#include "juicecore/juicecore.h"
#include "net/NetUtil.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "presentation/presentation.h"
#include "presentation/skater/skaterpresentation.h"
#include "rw/core/stdc/string.h"
#include "rw/core/timer/detail/inlines.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "util/WorldPainter/layerman.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

#include <sstream>
#include <string>
#include <string.h>
#include <xtl.h>

namespace EA {
namespace Allocator {

/// Fills pReturnAddressArray with the caller's return addresses (EAAllocator's call stack
/// reader, not in this tree); returns how many it wrote.
unsigned int GetCallStack(void *pReturnAddressArray[], unsigned int nReturnAddressArrayCapacity);

} // namespace Allocator
} // namespace EA

typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;

namespace Juice {
namespace HookManager {

// The names the asserts of the level setters spell the enum namespaces with.
namespace JUICE_HOOK_GROUP = JuiceGroups;
namespace JUICE_HOOK_CHANNEL = JuiceChannels;
namespace JUICE_HOOK_LEVEL = JuiceLevels;

const int JuiceHookManager::STR_LEN = 128;
const unsigned int JuiceHookManager::TIME_LOG_SAMPLE_SIZE = 100;
const unsigned int JuiceHookManager::TIME_BETWEEN_MIN_MAX_SPF_SAMPLE = 3000;

// Start value of the per-sample minimum frame times.
#define JUICE_MIN_TIME_START 9999.9f

/**
  \brief Sets the frame-time limits and clears the frame-time statistics; registers
         LogOutOfMemoryStats as the allocator's failure callback.
*/
// 0x82AA64F8
JuiceHookManager::JuiceHookManager()
{
    mEnableGetSpfEvents_Sim = false;
    mSimTimeLogCount = 0;
    mSimTimeSum = 0.0;
    mSimThreadEventLogPeriod = 0;
    mSpfEventDescription_Sim[0] = '\0';
    mEnableGetSpfEvents_Pres = false;
    mPresTimeLogCount = 0;
    mPresTimeSum = 0.0;
    mPresThreadEventLogPeriod = 0;
    mSpfEventDescription_Pres[0] = '\0';
    mWorldDistrict = 0;
    mSimTimeThresholds = 0.01666f; // seconds: 60 frames a second
    mSimMaxTime = 0.0f;
    mPresMaxTime = 0.0f;
    mSimMinTime = JUICE_MIN_TIME_START;
    mPresMinTime = JUICE_MIN_TIME_START;
    mPresTimeThresholds = 0.03333f; // seconds: 30 frames a second
    XAllocatorSingleton::Get().SetAllocFailureFunction(JuiceHookManager::LogOutOfMemoryStats, this);
}

/// The members (the world painter handler, the mutex) clean up after themselves.
// 0x82A9BC28
JuiceHookManager::~JuiceHookManager()
{
}

/**
  \brief The level of a group's channel: hooks of that group and channel are sent when their
         level is at most this.
*/
// 0x82A96A48
int JuiceHookManager::GetHookLevel(JuiceGroups::eJuiceGroup group, JuiceChannels::eJuiceChannel channel) const
{
    // A temporary: the read lock is taken and released at once, before the level is read.
    EA::Thread::AutoRWMutex(const_cast<EA::Thread::RWMutex &>(mDynamicMutex), EA::Thread::RWMutex::kLockTypeRead);
    return JuiceHook::Instance()->mJuiceChannels[group][channel];
}

/// Sets the level of one channel of one group.
// 0x82A96AC8
void JuiceHookManager::SetHookLevel(JuiceGroups::eJuiceGroup group, JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level)
{
#line 142
    XCORE_ASSERT((int)group < JUICE_HOOK_GROUP::kNUMGROUPS);
    XCORE_ASSERT((int)channel < JUICE_HOOK_CHANNEL::kNUMCHANNELS);
    XCORE_ASSERT((int)level < JUICE_HOOK_LEVEL::kMAXLEVEL);

    EA::Thread::AutoRWMutex(mDynamicMutex, EA::Thread::RWMutex::kLockTypeWrite);
    JuiceHook::Instance()->mJuiceChannels[group][channel] = level;
}

/// Sets the level of every channel of a group.
// 0x82A96BC0
void JuiceHookManager::SetHookLevelsByGroup(JuiceGroups::eJuiceGroup group, JuiceLevels::eJuiceLevel level)
{
#line 156
    XCORE_ASSERT((int)group < JUICE_HOOK_GROUP::kNUMGROUPS);
    XCORE_ASSERT((int)level < JUICE_HOOK_LEVEL::kMAXLEVEL);

    EA::Thread::AutoRWMutex(mDynamicMutex, EA::Thread::RWMutex::kLockTypeWrite);
    for (int channel = 0; channel < JuiceChannels::kNUMCHANNELS; ++channel)
    {
        JuiceHook::Instance()->mJuiceChannels[group][channel] = level;
    }
}

/// Sets the level of a channel in every group.
// 0x82A96CA8
void JuiceHookManager::SetHookLevelsByChannel(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level)
{
#line 171
    XCORE_ASSERT((int)channel < JUICE_HOOK_CHANNEL::kNUMCHANNELS);
    XCORE_ASSERT((int)level < JUICE_HOOK_LEVEL::kMAXLEVEL);

    EA::Thread::AutoRWMutex(mDynamicMutex, EA::Thread::RWMutex::kLockTypeWrite);
    for (int group = 0; group < JuiceGroups::kNUMGROUPS; ++group)
    {
        JuiceHook::Instance()->mJuiceChannels[group][channel] = level;
    }
}

/**
  \brief Sends a game event at a position (coordinates "x;z;y").
  \param channel        The hook's channel.
  \param level          The hook's level: sent when the group's channel level is at least this.
  \param category       Event category.
  \param event          Event name.
  \param outcomeString  Outcome.
  \param intValue       Integer result.
  \param floatResult    Float result.
  \param stringResult   String result.
  \param imageName      The map image the coordinates are on.
  \param position       Where the event happened.
  \param group          The hook's group.
*/
// 0x82A96D90
void JuiceHookManager::JuiceDynamicEvent(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, rw::math::vpu::Vector3 position, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        char coords[64];
        rw::core::stdc::Snprintf(coords, sizeof(coords), "%.2f;%.2f;%.2f", static_cast<float>(position.GetX()), static_cast<float>(position.GetZ()), static_cast<float>(position.GetY()));
        JuiceHook::Instance()->GameEvent(category, event, outcomeString, intValue, floatResult, stringResult, imageName, coords);
    }
}

/// Sends a game event from a position to a target (coordinates "x;z;y;x;z;y").
// 0x82A96EF0
void JuiceHookManager::JuiceDynamicEvent(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, rw::math::vpu::Vector3 position, rw::math::vpu::Vector3 target, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        char coords[128];
        rw::core::stdc::Snprintf(coords, sizeof(coords), "%.2f;%.2f;%.2f;%.2f;%.2f;%.2f",
            static_cast<float>(position.GetX()), static_cast<float>(position.GetZ()), static_cast<float>(position.GetY()),
            static_cast<float>(target.GetX()), static_cast<float>(target.GetZ()), static_cast<float>(target.GetY()));
        JuiceHook::Instance()->GameEvent(category, event, outcomeString, intValue, floatResult, stringResult, imageName, coords);
    }
}

/// Sends a game event at (x, y, z) (coordinates "x;z;y").
// 0x82A970A0
void JuiceHookManager::JuiceDynamicEvent(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, float x, float y, float z, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        char coords[64];
        rw::core::stdc::Snprintf(coords, sizeof(coords), "%.2f;%.2f;%.2f", x, z, y);
        JuiceHook::Instance()->GameEvent(category, event, outcomeString, intValue, floatResult, stringResult, imageName, coords);
    }
}

/// Sends a game event with ready-made coordinates.
// 0x82A971F0
void JuiceHookManager::JuiceDynamicEvent(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, const char *coordinates, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        JuiceHook::Instance()->GameEvent(category, event, outcomeString, intValue, floatResult, stringResult, imageName, coordinates);
    }
}

/// Counts one hit of an asset.
// 0x82A972E0
void JuiceHookManager::JuiceDynamicAsset(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        JuiceHook::Instance()->AssetHit(category, name, "", 1);
    }
}

/// Counts hits hits of an asset.
// 0x82A973A8
void JuiceHookManager::JuiceDynamicAssetMultiSet(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, int hits, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        JuiceHook::Instance()->AssetHit(category, name, "", hits);
    }
}

/// Declares an asset (no hit).
// 0x82A97478
void JuiceHookManager::JuiceDynamicAssetDefine(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        JuiceHook::Instance()->AssetHit(category, name, "", 0);
    }
}

/// Counts one hit of a version of an asset.
// 0x82A97540
void JuiceHookManager::JuiceDynamicVersionedAsset(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *version, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        JuiceHook::Instance()->AssetHit(category, name, version, 1);
    }
}

/// Counts times hits of a version of an asset.
// 0x82A97608
void JuiceHookManager::JuiceDynamicVersionedAssetMultiSet(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *version, int times, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        JuiceHook::Instance()->AssetHit(category, name, version, times);
    }
}

/// Declares a version of an asset (no hit).
// 0x82A976D0
void JuiceHookManager::JuiceDynamicVersionedAssetDefine(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *version, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        JuiceHook::Instance()->AssetHit(category, name, version, 0);
    }
}

/// Formatted output to Juice: compiled out in this build.
// 0x82A97798
void JuiceHookManager::JuiceDynamicPrintf(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *format, ...)
{
}

/// Sends an assert, then an "ASSERT" error with the current call stack.
// 0x82A977A0
void JuiceHookManager::JuiceDynamicLogAssert(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, int lineNumber, const char *functionName, const char *fileName, const char *condition, const char *message, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        char assertString[] = "ASSERT";
        JuiceHook::Instance()->AssertLog(lineNumber, functionName, fileName, condition, message);

        void *pStackLevels[32] = { NULL };
        const unsigned int stackLevelCount = EA::Allocator::GetCallStack(pStackLevels, 32);
        JuiceHook::Instance()->ErrorLog(assertString, stackLevelCount, reinterpret_cast<unsigned int *>(pStackLevels));
    }
}

/// Sends a line of text.
// 0x82A97908
void JuiceHookManager::JuiceDynamicLogText(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *text, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        JuiceHook::Instance()->LogText(text);
    }
}

/// Logs a global (whole-game) integer stat: gamelevel is LEVEL5 or above.
// 0x82A979B8
void JuiceHookManager::JuiceDynamicLogGlobalStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const int val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
#line 472
        XCORE_ASSERT(gamelevel >= Juice::LEVEL5);
        JuiceHook::Instance()->LogStat(gamelevel, category, name, val);
    }
}

/// Logs a global (whole-game) float stat: gamelevel is LEVEL5 or above.
// 0x82A97AA8
void JuiceHookManager::JuiceDynamicLogGlobalStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const float val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
#line 489
        XCORE_ASSERT(gamelevel >= Juice::LEVEL5);
        JuiceHook::Instance()->LogStat(gamelevel, category, name, val);
    }
}

/// Logs a global (whole-game) string stat: gamelevel is LEVEL5 or above.
// 0x82A97BA8
void JuiceHookManager::JuiceDynamicLogGlobalStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
#line 506
        XCORE_ASSERT(gamelevel >= Juice::LEVEL5);
        JuiceHook::Instance()->LogStat(gamelevel, category, name, val);
    }
}

/// Logs an integer stat of the current game: gamelevel is LEVEL4 or below.
// 0x82A97C98
void JuiceHookManager::JuiceDynamicLogGameStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, Juice::GameLevel gamelevel, const char *category, const char *name, const int val, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
#line 530
        XCORE_ASSERT(gamelevel <= Juice::LEVEL4);
        JuiceHook::Instance()->LogStat(gamelevel, category, name, val);
    }
}

/// Logs a float stat of the current game: gamelevel is LEVEL4 or below.
// 0x82A97D88
void JuiceHookManager::JuiceDynamicLogGameStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const float val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
#line 547
        XCORE_ASSERT(gamelevel <= Juice::LEVEL4);
        JuiceHook::Instance()->LogStat(gamelevel, category, name, val);
    }
}

/// Logs a string stat of the current game: gamelevel is LEVEL4 or below.
// 0x82A97E88
void JuiceHookManager::JuiceDynamicLogGameStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
#line 564
        XCORE_ASSERT(gamelevel <= Juice::LEVEL4);
        JuiceHook::Instance()->LogStat(gamelevel, category, name, val);
    }
}

/// Sends a tracked object at a position (coordinates "x;z;y").
// 0x82A97F78
void JuiceHookManager::JuiceDynamicVisualizationTracker(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *objectTracker, const char *additionalInformation, const char *imageName, rw::math::vpu::Vector3 pos, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        char coords[64];
        rw::core::stdc::Snprintf(coords, sizeof(coords), "%.2f;%.2f;%.2f", static_cast<float>(pos.GetX()), static_cast<float>(pos.GetZ()), static_cast<float>(pos.GetY()));
        JuiceHook::Instance()->GameTracker(objectTracker, additionalInformation, imageName, coords);
    }
}

/// Sends a tracked object with ready-made coordinates.
// 0x82A980B0
void JuiceHookManager::JuiceDynamicVisualizationTracker(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *objectTracker, const char *additionalInformation, const char *imageName, const char *coords, JuiceGroups::eJuiceGroup group)
{
    if (GetHookLevel(group, channel) >= level)
    {
        JuiceHook::Instance()->GameTracker(objectTracker, additionalInformation, imageName, coords);
    }
}

/**
  \brief Presentation-thread frame-time metrics, called each frame while Juice is connected:
         reports a frame slower than the limit (once per skater move of more than 3 units), and,
         when enabled, the average of each TIME_LOG_SAMPLE_SIZE frames and the minimum and
         maximum frame time every TIME_BETWEEN_MIN_MAX_SPF_SAMPLE milliseconds.
  \param dT  The frame time (seconds).
*/
// 0x82AA09B0
void JuiceHookManager::PresThreadTimeLogging(float dT)
{
    if (JuiceHook::Instance()->IsConnected())
    {
        Sk8::SkaterPresentation &skaterPresentation = Sk8::Presentation::Get()->GetSkaterPresentation();
        rw::math::vpu::Vector3 position(-9999.9f, -9999.9f, -9999.9f);
        const unsigned int localPlayerIndex = skaterPresentation.GetLocalPlayerIndex();
        if (localPlayerIndex != -1)
        {
            position = skaterPresentation.GetHipsPos(localPlayerIndex);
        }

        if (dT > mPresTimeThresholds && VectorChanged(mLoggedPresCoord, position))
        {
            rw::core::stdc::Snprintf(mPresEventString, sizeof(mPresEventString), "Pres Update exceeds %.4f sec", mPresTimeThresholds);
            mLoggedPresCoord = position;
            JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kMS_PER_FRAME, JuiceLevels::kENABLED, "PresUpdateDuration", mPresEventString, "", 0, dT, "", "WorldMap", position, JuiceGroups::kEVENTS);
        }

        if (mEnableGetSpfEvents_Pres)
        {
            if (mPresTimeLogCount >= TIME_LOG_SAMPLE_SIZE)
            {
                const float averageTime = static_cast<float>(mPresTimeSum * 0.01);
                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kMS_PER_FRAME, JuiceLevels::kENABLED, "PresUpdateMetrics", "Average", mSpfEventDescription_Pres, 0, averageTime, "", "WorldMap", position, JuiceGroups::kEVENTS);
                mPresTimeLogCount = 0;
                mPresTimeSum = 0.0;
            }
            else
            {
                ++mPresTimeLogCount;
                mPresTimeSum = dT + mPresTimeSum;
            }

            mPresMaxTime = rw::math::fpu::Max(mPresMaxTime, dT);
            mPresMinTime = rw::math::fpu::Min(mPresMinTime, dT);

            // mPresThreadEventLogPeriod holds the time of the last minimum/maximum report.
            if (JuiceHook::Instance()->GetCurrentSystemTime() - mPresThreadEventLogPeriod > TIME_BETWEEN_MIN_MAX_SPF_SAMPLE)
            {
                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kMS_PER_FRAME, JuiceLevels::kENABLED, "PresUpdateMetrics", "Min", mSpfEventDescription_Pres, 0, mPresMinTime, "", "WorldMap", position, JuiceGroups::kEVENTS);
                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kMS_PER_FRAME, JuiceLevels::kENABLED, "PresUpdateMetrics", "Max", mSpfEventDescription_Pres, 0, mPresMaxTime, "", "WorldMap", position, JuiceGroups::kEVENTS);
                mPresThreadEventLogPeriod = JuiceHook::Instance()->GetCurrentSystemTime();
                mPresMaxTime = 0.0f;
                mPresMinTime = JUICE_MIN_TIME_START;
            }
        }
    }
}

/// Starts timing a simulation frame.
// 0x82A9BC88
void JuiceHookManager::SimThreadTimeLoggingStart(xcore::StopWatch *stopWatch)
{
    stopWatch->Restart();
}

/**
  \brief Simulation-thread frame-time metrics, at the end of each simulation frame timed by
         stopWatch: as PresThreadTimeLogging, at the local skater's position and with the online
         player counts on a slow frame; frames of 5 ms or less are not sampled.
*/
// 0x82AA0DD0
void JuiceHookManager::SimThreadTimeLoggingEnd(xcore::StopWatch *stopWatch)
{
    if (JuiceHook::Instance()->IsConnected())
    {
        const float elapsedTime = stopWatch->GetElapsedTimeFloat();

        rw::math::vpu::Vector3 position(-9999.9f, -9999.9f, -9999.9f);
        if (Sk8::TheSimulation::Get().GetSkaterManager().GetLocal() != NULL)
        {
            position = Sk8::TheSimulation::Get().GetSkaterManager().GetLocal()->GetPosition();
        }

        if (elapsedTime > mSimTimeThresholds && VectorChanged(mLoggedSimCoord, position))
        {
            rw::core::stdc::Snprintf(mSimEventString, sizeof(mSimEventString), "Sim Update exceeds %.4f sec", mSimTimeThresholds);
            mLoggedSimCoord = position;

            char onlineInfo[64];
            if (Sk8::Net::GetGame() != NULL)
            {
                const unsigned int participants = Sk8::Net::GetGame()->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_PARTICIPANT);
                const unsigned int observers = Sk8::Net::GetGame()->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_OBSERVER);
                rw::core::stdc::Snprintf(onlineInfo, sizeof(onlineInfo), "Participants_%u_Observers_%u", participants, observers);
            }
            else
            {
                onlineInfo[0] = '\0';
            }

            JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kMS_PER_FRAME, JuiceLevels::kENABLED, "SimUpdateDuration", mSimEventString, "", 0, elapsedTime, onlineInfo, "WorldMap", position, JuiceGroups::kEVENTS);
        }

        if (mEnableGetSpfEvents_Sim && elapsedTime > 0.005f)
        {
            if (mSimTimeLogCount >= TIME_LOG_SAMPLE_SIZE)
            {
                const float averageTime = static_cast<float>(mSimTimeSum * 0.01);
                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kMS_PER_FRAME, JuiceLevels::kENABLED, "SimUpdateMetrics", "Average", mSpfEventDescription_Sim, 0, averageTime, "", "WorldMap", position, JuiceGroups::kEVENTS);
                mSimTimeLogCount = 0;
                mSimTimeSum = 0.0;
            }
            else
            {
                ++mSimTimeLogCount;
                mSimTimeSum = elapsedTime + mSimTimeSum;
            }

            mSimMaxTime = rw::math::fpu::Max(mSimMaxTime, elapsedTime);
            mSimMinTime = rw::math::fpu::Min(mSimMinTime, elapsedTime);

            // mSimThreadEventLogPeriod holds the time of the last minimum/maximum report.
            const float timeSinceReport = static_cast<float>(JuiceHook::Instance()->GetCurrentSystemTime() - mSimThreadEventLogPeriod);
            if (timeSinceReport > TIME_BETWEEN_MIN_MAX_SPF_SAMPLE)
            {
                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kMS_PER_FRAME, JuiceLevels::kENABLED, "SimUpdateMetrics", "Min", mSpfEventDescription_Sim, 0, mSimMinTime, "", "WorldMap", position, JuiceGroups::kEVENTS);
                JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kMS_PER_FRAME, JuiceLevels::kENABLED, "SimUpdateMetrics", "Max", mSpfEventDescription_Sim, 0, mSimMaxTime, "", "WorldMap", position, JuiceGroups::kEVENTS);
                mSimThreadEventLogPeriod = JuiceHook::Instance()->GetCurrentSystemTime();
                mSimMaxTime = 0.0f;
                mSimMinTime = JUICE_MIN_TIME_START;
            }
        }
    }
}

/**
  \brief Switches the presentation-thread average/minimum/maximum metrics on or off.
  \param enable       Nonzero to switch them on.
  \param description  The outcome string the metric events carry.
*/
// 0x82A98178
void JuiceHookManager::SetEnableTimeLogging_Pres(int enable, const char *description)
{
    mPresMaxTime = 0.0f;
    mPresMinTime = JUICE_MIN_TIME_START;
    mEnableGetSpfEvents_Pres = enable != 0;
    rw::core::stdc::Snprintf(mSpfEventDescription_Pres, sizeof(mSpfEventDescription_Pres), "%s", description);
}

/// Switches the simulation-thread average/minimum/maximum metrics on or off.
// 0x82A981D0
void JuiceHookManager::SetEnableTimeLogging_Sim(int enable, const char *description)
{
    mSimMaxTime = 0.0f;
    mSimMinTime = JUICE_MIN_TIME_START;
    mEnableGetSpfEvents_Sim = enable != 0;
    rw::core::stdc::Snprintf(mSpfEventDescription_Sim, sizeof(mSpfEventDescription_Sim), "%s", description);
}

/// Whether the two positions differ by more than 3 units on any axis.
// 0x82A9BD10
bool JuiceHookManager::VectorChanged(rw::math::vpu::Vector3 pos1, rw::math::vpu::Vector3 pos2)
{
    const rw::math::vpu::Vector3 difference = pos1 - pos2;
    if (rw::math::vpu::Abs(difference.GetX()) > 3.0f || rw::math::vpu::Abs(difference.GetY()) > 3.0f || rw::math::vpu::Abs(difference.GetZ()) > 3.0f)
    {
        return true;
    }

    return false;
}

/// Reports the start of an offline challenge (by its name, "unknown" without one).
// 0x82AA1348
void JuiceHookManager::StartOfflineChallenge(const ChallengeRuntime::cActivity *activity)
{
    if (JuiceHook::Instance()->IsConnected())
    {
        const char *challengeName;
        if (activity != NULL)
        {
            challengeName = activity->Name();
        }
        else
        {
            challengeName = "unknown";
        }

        JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kCHALLENGE, JuiceLevels::kENABLED, "Challenge", challengeName, "START", 0, 0.0f, "NOT_USED", "", "", JuiceGroups::kEVENTS);
    }
}

/// Reports a won challenge.
// 0x82AA1480
void JuiceHookManager::WinChallengeLogging(const ChallengeRuntime::cActivity *activity)
{
    if (JuiceHook::Instance()->IsConnected())
    {
        const char *challengeName;
        if (activity != NULL)
        {
            challengeName = activity->Name();
        }
        else
        {
            challengeName = "unknown";
        }

        JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kCHALLENGE, JuiceLevels::kENABLED, "Challenge", challengeName, "WIN", 0, 0.0f, "NOT_USED", "", "", JuiceGroups::kEVENTS);
    }
}

/// Reports a lost challenge.
// 0x82AA15B8
void JuiceHookManager::LoseChallengeLogging(const ChallengeRuntime::cActivity *activity)
{
    if (JuiceHook::Instance()->IsConnected())
    {
        const char *challengeName;
        if (activity != NULL)
        {
            challengeName = activity->Name();
        }
        else
        {
            challengeName = "unknown";
        }

        JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kCHALLENGE, JuiceLevels::kENABLED, "Challenge", challengeName, "LOSE", 0, 0.0f, "NOT_USED", "", "", JuiceGroups::kEVENTS);
    }
}

/// Reports the start of an online challenge, by the debug name of its challenges collection.
// 0x82AA16F0
void JuiceHookManager::StartOnlineChallenge(const unsigned __int64 challengeKey)
{
    if (JuiceHook::Instance()->IsConnected())
    {
        Attrib::Gen::challenges challengeInfo(challengeKey, 0);
        if (challengeInfo.GetBase().IsValid())
        {
            JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kONLINE, JuiceLevels::kENABLED, "Challenge_Online", challengeInfo.DebugName(), "START", 0, 0.0f, "NOT_USED", "", "", JuiceGroups::kEVENTS);
#line 965
            XCORE_PRINT("Juice", "Juice Log Online Challenge Start: %s\n", challengeInfo.DebugName());
        }
    }
}

/// Reports the end of an online challenge with the player's rank.
// 0x82AA18D0
void JuiceHookManager::FinishOnlineChallenge(const unsigned __int64 challengeKey, const int localPlayerRank)
{
    if (JuiceHook::Instance()->IsConnected())
    {
        Attrib::Gen::challenges challengeInfo(challengeKey, 0);
        if (challengeInfo.GetBase().IsValid())
        {
            JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kONLINE, JuiceLevels::kENABLED, "Challenge_Online", challengeInfo.DebugName(), "FINISH", localPlayerRank, 0.0f, "NOT_USED", "", "", JuiceGroups::kEVENTS);
#line 983
            XCORE_PRINT("Juice", "Juice Log Online Challenge Finish: %s; Rank: %d\n", challengeInfo.DebugName(), localPlayerRank);
        }
    }
}

/// Reports the start of a party-play challenge.
// 0x82AA1AA0
void JuiceHookManager::StartPartyPlayChallenge(const ChallengeRuntime::cActivity *activity)
{
    if (JuiceHook::Instance()->IsConnected())
    {
        const char *challengeName;
        if (activity != NULL)
        {
            challengeName = activity->Name();
        }
        else
        {
            challengeName = "unknown";
        }

        JuiceHookManagerSingleton::Get().JuiceDynamicEvent(JuiceChannels::kCHALLENGE, JuiceLevels::kENABLED, "Challenge_PartyPlay", challengeName, "START", 0, 0.0f, "NOT_USED", "", "", JuiceGroups::kEVENTS);
    }
}

/// Counts the language in use as a "Language" asset.
// 0x82A98228
void JuiceHookManager::LogLanguage(const char *languageName)
{
    if (GetHookLevel(JuiceGroups::kASSET_COVERAGE, JuiceChannels::kASSET) >= JuiceLevels::kENABLED)
    {
        JuiceHook::Instance()->AssetHit("Language", languageName, "", 1);
    }
}

/// Counts a played movie (FMV), played to its end or interrupted.
// 0x82AA6630
void JuiceHookManager::FmvLogging(const char *filename, bool isPlayedToCompletion)
{
    FmvNisLogging_Helper(JuiceLevels::kENABLED, JuiceChannels::kFMV_NIS, JuiceGroups::kASSET_COVERAGE, filename, isPlayedToCompletion, "FMV");
}

/// Counts a played in-game cut-scene (NIS), played to its end or interrupted.
// 0x82AA6658
void JuiceHookManager::NisLogging(const char *filename, bool isPlayedToCompletion)
{
    FmvNisLogging_Helper(JuiceLevels::kENABLED, JuiceChannels::kFMV_NIS, JuiceGroups::kASSET_COVERAGE, filename, isPlayedToCompletion, "NIS");
}

/// Counts an FMV or NIS asset as "<file>_PlayedToEnd" or "<file>_Interrupted".
// 0x82AA1BD8
void JuiceHookManager::FmvNisLogging_Helper(JuiceLevels::eJuiceLevel hookLevel, JuiceChannels::eJuiceChannel juiceChannel, JuiceGroups::eJuiceGroup juiceGroup, const char *filename, bool isPlayedToCompletion, const char *coverageType) const
{
    if (JuiceHook::Instance()->IsConnected() && JuiceHookManagerSingleton::Get().GetHookLevel(juiceGroup, juiceChannel) >= hookLevel)
    {
        char summary[128];
        if (isPlayedToCompletion)
        {
            rw::core::stdc::Snprintf(summary, sizeof(summary), "%s_PlayedToEnd", filename);
        }
        else
        {
            rw::core::stdc::Snprintf(summary, sizeof(summary), "%s_Interrupted", filename);
        }

        JuiceHook::Instance()->AssetHit(coverageType, summary, "", 1);
    }
}

/// Reports spawned pedestrians.
// 0x82AA6680
void JuiceHookManager::NpcLogging(int numPedestrians)
{
    LivingWorldLoggingHelper(numPedestrians, kNPC);
}

/// Reports spawned vehicles.
// 0x82AA6690
void JuiceHookManager::VehicleLogging(int numVehicles)
{
    LivingWorldLoggingHelper(numVehicles, kVechicle);
}

/**
  \brief Reports numEntity spawned pedestrians or vehicles at the local skater's board, with the
         track ("Track_<world file without extension>") and the district.
*/
// 0x82AA1D38
void JuiceHookManager::LivingWorldLoggingHelper(int numEntity, eLivingWorldTracked entityType)
{
    if (JuiceHook::Instance()->IsConnected() && JuiceHookManagerSingleton::Get().GetHookLevel(JuiceGroups::kSTATS, JuiceChannels::kLIVINGWORLD) >= JuiceLevels::kLEVEL2 && numEntity > 0)
    {
        char hookInfo[64];
        char tmphookInfo[64];
        char coords[64];
        char district[64];

        // As shipped, "%s" takes hookInfo, which is not written yet; the world file is an
        // extra argument the format ignores.
        Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
        rw::core::stdc::Snprintf(tmphookInfo, sizeof(tmphookInfo), "%s", hookInfo, gameBackEnd->GetGameInfo().worldFile);

        char *extension = strrchr(tmphookInfo, '.');
        if (extension != NULL)
        {
            *extension = '\0';
        }

        strrchr(tmphookInfo, '\\');

        rw::core::stdc::Snprintf(hookInfo, sizeof(hookInfo), "Track_%s", tmphookInfo);
        rw::core::stdc::Snprintf(district, sizeof(district), "District_%d", mWorldDistrict);

        const Sk8::Actor *localSkater = Sk8::TheSimulation::Get().GetSkaterManager().GetLocal();
        if (localSkater != NULL)
        {
            const rw::math::vpu::Vector3 deckPosition = localSkater->GetPhysOut()->GetSkateboardReckoning()->GetDeckPosition();
            rw::core::stdc::Snprintf(coords, sizeof(coords), "%.2f;%.2f;%.2f", static_cast<float>(deckPosition.GetX()), static_cast<float>(deckPosition.GetZ()), static_cast<float>(deckPosition.GetY()));

            switch (entityType)
            {
            case kNPC:
                JuiceHook::Instance()->GameEvent("LivingWorld", "Spawn_NPC", hookInfo, numEntity, 0.0f, district, "WorldMap", coords);
                break;
            case kVechicle:
                JuiceHook::Instance()->GameEvent("LivingWorld", "Spawn_Vehicle", hookInfo, numEntity, 0.0f, district, "WorldMap", coords);
                break;
            }
        }
    }
}

/// Reports a collision with a pedestrian (knocked down or standing) at position.
// 0x82AA2048
void JuiceHookManager::PedestrianCollision(Sk8::ePedCollisionForce force, rw::math::vpu::Vector3 position)
{
    if (JuiceHook::Instance()->IsConnected() && JuiceHookManagerSingleton::Get().GetHookLevel(JuiceGroups::kEVENTS, JuiceChannels::kLIVINGWORLD) >= JuiceLevels::kENABLED)
    {
        char coords[64];
        rw::core::stdc::Snprintf(coords, sizeof(coords), "%.2f;%.2f;%.2f", static_cast<float>(position.GetX()), static_cast<float>(position.GetZ()), static_cast<float>(position.GetY()));

        switch (force)
        {
        case Sk8::ePedCollisionForce_Knockdown:
            JuiceHook::Instance()->GameEvent("LivingWorld", "PedestrianCollision", "Knockdown", 0, 0.0f, "", "WorldMap", coords);
            break;
        case Sk8::ePedCollisionForce_Standing:
            JuiceHook::Instance()->GameEvent("LivingWorld", "PedestrianCollision", "Standing", 0, 0.0f, "", "WorldMap", coords);
            break;
        default:
            JuiceHook::Instance()->GameEvent("LivingWorld", "PedestrianCollision", "ERROR", 0, 0.0f, "unknown_ped_collision_type", "WorldMap", coords);
            break;
        }
    }
}

/**
  \brief Reports each heap's available memory and the small block allocator's use, as
         Memory_Metrics events, to MemAvail.txt on the Juice host and to the TTY.
  \param description      What the report is for (the event name).
  \param memMetricsLogId  The report's ID (the events' coordinates "<id>;0.00;0.00").
*/
// 0x82AA22E8
void JuiceHookManager::LogMemAvail(const char *description, int memMetricsLogId)
{
    char logId[64];
    char heapMaxSize[64];
    char juiceString[1028];
    const char *imageName = "NONE";

    rw::core::stdc::Snprintf(logId, sizeof(logId), "%.2f;0.00;0.00", static_cast<float>(memMetricsLogId));

    const unsigned int numHeaps = XAllocatorSingleton::Get().GetNumHeaps();
    const int juiceFileHandle = JuiceHook::Instance()->RemoteFileOpen("MemAvail.txt", 1, 1);
    JuiceHook::Instance()->RemoteFileWrite(juiceFileHandle, strlen(description), const_cast<char *>(description));
#line 1210
    XCORE_PRINT("Juice", description);

    for (unsigned int heapIndex = 0; heapIndex < numHeaps; ++heapIndex)
    {
        const xcore::tHeapInfo *heapInfo = XAllocatorSingleton::Get().GetHeapInfo(heapIndex);
        const unsigned int heapSizeKB = heapInfo->mHeapSize >> 10;
        const unsigned int availableKB = (heapInfo->mHeapSize - heapInfo->mAllocSize) >> 10;

        rw::core::stdc::Snprintf(heapMaxSize, sizeof(heapMaxSize), "%d", heapSizeKB);
        rw::core::stdc::Snprintf(juiceString, sizeof(juiceString), "\n\t %s\n\t\t MemUsage:%d\n\t\t HeapMaxSize:%d\n\n", heapInfo->mName, availableKB, heapSizeKB);
        JuiceHook::Instance()->GameEvent("Memory_Metrics", description, heapInfo->mName, availableKB, 0.0f, heapMaxSize, imageName, logId);
        JuiceHook::Instance()->RemoteFileWrite(juiceFileHandle, strlen(juiceString), juiceString);
#line 1224
        XCORE_PRINT("Juice", juiceString);
    }

    const unsigned int smallBlockUsageKB = (XAllocatorSingleton::Get().GetSmallBlockTotalSizeReserved() - XAllocatorSingleton::Get().GetSmallBlockAllocs()) >> 10;
    const float fragmentation = static_cast<float>((XAllocatorSingleton::Get().GetSmallBlockTotalSizeReserved() - XAllocatorSingleton::Get().GetSmallBlockAllocs()) >> 10);
    const unsigned int smallBlockSizeKB = XAllocatorSingleton::Get().GetSmallBlockTotalSizeReserved() >> 10;

    rw::core::stdc::Snprintf(heapMaxSize, sizeof(heapMaxSize), "%d", smallBlockSizeKB);
    rw::core::stdc::Snprintf(juiceString, sizeof(juiceString), "\t SmallBlock\n\t\t MemUsage:%d\n\t\t Fragmentation:%.2f\n\t\t HeapMaxSize:%d\n", smallBlockUsageKB, fragmentation, smallBlockSizeKB);
    JuiceHook::Instance()->GameEvent("Memory_Metrics", description, "SmallBlock", smallBlockUsageKB, fragmentation, heapMaxSize, imageName, logId);
    JuiceHook::Instance()->RemoteFileWrite(juiceFileHandle, strlen(juiceString), juiceString);
#line 1238
    XCORE_PRINT("Juice", juiceString);

    JuiceHook::Instance()->RemoteFileClose(juiceFileHandle);
}

/**
  \brief Reports each memory category's use (total, limit, high water, heap, small block,
         physical, allocation count; KB) and the totals, as Memory_Metrics events (float result
         -1 for a category over its limit), to CategoryStats.csv on the Juice host and to the TTY.
  \param description      What the report is for (the event name).
  \param memMetricsLogId  The report's ID (the events' coordinates "<id>;0.00;0.00").
*/
// 0x82AA2860
void JuiceHookManager::LogCategoryStats(const char *description, int memMetricsLogId)
{
    char logId[64];
    char juiceString[1028];
    const char *imageName = "NONE";
    char *csvHeader = "Description,Category,TotalMem,MemLimit,HighWater,HeapSize,SmallBlock,PhysSize,NumAllocs\n";

    rw::core::stdc::Snprintf(logId, sizeof(logId), "%.2f;0.00;0.00", static_cast<float>(memMetricsLogId));

    unsigned int totalHeap = 0;
    unsigned int totalSmallBlock = 0;
    unsigned int totalGFX = 0;
    unsigned int totalLimit = 0;
    unsigned int totalHighWater = 0;
    int totalNum = 0;
    const unsigned int numCats = XAllocatorSingleton::Get().GetNumCategories();

    const int juiceFileHandle = JuiceHook::Instance()->RemoteFileOpen("CategoryStats.csv", 1, 1);
    JuiceHook::Instance()->RemoteFileWrite(juiceFileHandle, strlen(csvHeader), csvHeader);
#line 1276
    XCORE_PRINT("Juice", csvHeader);

    for (unsigned int categoryIndex = 0; categoryIndex < numCats; ++categoryIndex)
    {
        const xcore::tCategoryInfo *categoryInfo = XAllocatorSingleton::Get().GetCategoryInfo(xcore::MemCategoryID(categoryIndex));

        // mMemStats[0] is the heap memory, mMemStats[1] the physical (graphics) memory.
        const unsigned int heapSize = categoryInfo->mMemStats[0].mAllocSize;
        const unsigned int physSize = categoryInfo->mMemStats[1].mAllocSize;
        const unsigned int smallBlockSize = categoryInfo->mMemStatsSmallBlock.mAllocSize;
        const unsigned int totalMem = heapSize + physSize + smallBlockSize;
        const unsigned int highWater = categoryInfo->mMemStats[0].mHighWaterSize + categoryInfo->mMemStatsSmallBlock.mHighWaterSize + categoryInfo->mMemStats[1].mHighWaterSize;
        const int numAllocs = (categoryInfo->mMemStats[0].mNumAllocs - categoryInfo->mMemStats[0].mNumFrees)
                            + (categoryInfo->mMemStatsSmallBlock.mNumAllocs - categoryInfo->mMemStatsSmallBlock.mNumFrees)
                            + (categoryInfo->mMemStats[1].mNumAllocs - categoryInfo->mMemStats[1].mNumFrees);

        float overLimit = 0.0f;
        if (categoryInfo->mLimit != 0 && (totalMem > categoryInfo->mLimit || highWater > categoryInfo->mLimit))
        {
            overLimit = -1.0f;
        }

        const unsigned int totalMemKB = totalMem >> 10;
        const unsigned int limitKB = categoryInfo->mLimit >> 10;
        const unsigned int highWaterKB = highWater >> 10;
        const unsigned int heapSizeKB = heapSize >> 10;
        const unsigned int smallBlockSizeKB = smallBlockSize >> 10;
        const unsigned int physSizeKB = physSize >> 10;

        JuiceHook::Instance()->GameEvent("Memory_Metrics", description, categoryInfo->mName, totalMemKB, overLimit, "TotalMem", imageName, logId);
        JuiceHook::Instance()->GameEvent("Memory_Metrics", description, categoryInfo->mName, limitKB, overLimit, "MemLimit", imageName, logId);
        JuiceHook::Instance()->GameEvent("Memory_Metrics", description, categoryInfo->mName, highWaterKB, overLimit, "HighWater", imageName, logId);
        JuiceHook::Instance()->GameEvent("Memory_Metrics", description, categoryInfo->mName, heapSizeKB, overLimit, "HeapSize", imageName, logId);
        JuiceHook::Instance()->GameEvent("Memory_Metrics", description, categoryInfo->mName, smallBlockSizeKB, overLimit, "SmallBlock", imageName, logId);
        JuiceHook::Instance()->GameEvent("Memory_Metrics", description, categoryInfo->mName, physSizeKB, overLimit, "PhysSize", imageName, logId);
        JuiceHook::Instance()->GameEvent("Memory_Metrics", description, categoryInfo->mName, numAllocs, overLimit, "NumAllocs", imageName, logId);

        rw::core::stdc::Snprintf(juiceString, sizeof(juiceString), "%s,%s,%d,%d,%d,%d,%d,%d,%d\n", description, categoryInfo->mName, totalMemKB, limitKB, highWaterKB, heapSizeKB, smallBlockSizeKB, physSizeKB, numAllocs);
        JuiceHook::Instance()->RemoteFileWrite(juiceFileHandle, strlen(juiceString), juiceString);
#line 1321
        XCORE_PRINT("Juice", juiceString);

        totalHighWater += highWater;
        totalHeap += categoryInfo->mMemStats[0].mAllocSize;
        totalSmallBlock += categoryInfo->mMemStatsSmallBlock.mAllocSize;
        totalGFX += categoryInfo->mMemStats[1].mAllocSize;
        totalLimit += categoryInfo->mLimit;
        totalNum += numAllocs;
    }

    const unsigned int totalMemKB = (totalHeap + totalGFX + totalSmallBlock) >> 10;
    const unsigned int totalLimitKB = totalLimit >> 10;
    const unsigned int totalHighWaterKB = totalHighWater >> 10;
    const unsigned int totalHeapKB = totalHeap >> 10;
    const unsigned int totalSmallBlockKB = totalSmallBlock >> 10;
    const unsigned int totalGFXKB = totalGFX >> 10;

    JuiceHook::Instance()->GameEvent("Memory_Metrics", description, "Total", totalMemKB, 0.0f, "TotalMem", imageName, logId);
    JuiceHook::Instance()->GameEvent("Memory_Metrics", description, "Total", totalLimitKB, 0.0f, "MemLimit", imageName, logId);
    JuiceHook::Instance()->GameEvent("Memory_Metrics", description, "Total", totalHighWaterKB, 0.0f, "HighWater", imageName, logId);
    JuiceHook::Instance()->GameEvent("Memory_Metrics", description, "Total", totalHeapKB, 0.0f, "HeapSize", imageName, logId);
    JuiceHook::Instance()->GameEvent("Memory_Metrics", description, "Total", totalSmallBlockKB, 0.0f, "SmallBlock", imageName, logId);
    JuiceHook::Instance()->GameEvent("Memory_Metrics", description, "Total", totalGFXKB, 0.0f, "PhysSize", imageName, logId);
    JuiceHook::Instance()->GameEvent("Memory_Metrics", description, "Total", totalNum, 0.0f, "NumAllocs", imageName, logId);

    rw::core::stdc::Snprintf(juiceString, sizeof(juiceString), "%s,Total,%d,%d,%d,%d,%d,%d,%d\n\n", description, totalMemKB, totalLimitKB, totalHighWaterKB, totalHeapKB, totalSmallBlockKB, totalGFXKB, totalNum);
    JuiceHook::Instance()->RemoteFileWrite(juiceFileHandle, strlen(juiceString), juiceString);
#line 1352
    XCORE_PRINT("Juice", juiceString);

    JuiceHook::Instance()->RemoteFileClose(juiceFileHandle);
}

/**
  \brief The allocator's failure callback (registered by the constructor): reports the failed
         allocation, then the memory and category reports.
  \param pAllocFailureUser  The JuiceHookManager.
*/
// 0x82AA3248
void JuiceHookManager::LogOutOfMemoryStats(const char *allocatorName, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, unsigned int nMaxAvailable, void *pAllocFailureUser)
{
    const char *description = "Out of Memory";
    JuiceHook::Instance()->GameEvent("Memory_Metrics", description, allocatorName, nMallocRequestedSize, static_cast<float>(nAllocatorRequestedSize), "", "NONE", "");

    JuiceHookManager *hookManager = static_cast<JuiceHookManager *>(pAllocFailureUser);
    hookManager->LogMemAvail(description, -1);
    hookManager->LogCategoryStats(description, -2);
}

/// Reports a player joining the online game, with the participant and observer counts.
// 0x82AA3320
void JuiceHookManager::LogOnlinePlayerJoin(const char *playerName)
{
    if (JuiceHook::Instance()->IsConnected() && JuiceHookManagerSingleton::Get().GetHookLevel(JuiceGroups::kEVENTS, JuiceChannels::kONLINE) >= JuiceLevels::kENABLED)
    {
        char onlineInfo[64];
        if (Sk8::Net::GetGame() != NULL)
        {
            const unsigned int participants = Sk8::Net::GetGame()->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_PARTICIPANT);
            const unsigned int observers = Sk8::Net::GetGame()->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_OBSERVER);
            rw::core::stdc::Snprintf(onlineInfo, sizeof(onlineInfo), "Participants_%u_Observers_%u", participants, observers);
        }
        else
        {
            onlineInfo[0] = '\0';
        }

        JuiceHook::Instance()->GameEvent("Online", "Player_Join", playerName, 0, 0.0f, onlineInfo, "", "");
    }
}

/// Reports a player leaving the online game (the float result is the reason).
// 0x82AA34E0
void JuiceHookManager::LogOnlinePlayerLeave(const char *playerName, int reason)
{
    if (JuiceHook::Instance()->IsConnected() && JuiceHookManagerSingleton::Get().GetHookLevel(JuiceGroups::kEVENTS, JuiceChannels::kONLINE) >= JuiceLevels::kENABLED)
    {
        char onlineInfo[64];
        if (Sk8::Net::GetGame() != NULL)
        {
            const unsigned int participants = Sk8::Net::GetGame()->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_PARTICIPANT);
            const unsigned int observers = Sk8::Net::GetGame()->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_OBSERVER);
            rw::core::stdc::Snprintf(onlineInfo, sizeof(onlineInfo), "Participants_%u_Observers_%u", participants, observers);
        }
        else
        {
            onlineInfo[0] = '\0';
        }

        JuiceHook::Instance()->GameEvent("Online", "Player_Leave", playerName, 0, static_cast<float>(reason), onlineInfo, "", "");
    }
}

/// Reports an uploaded photo (the name is not sent).
// 0x82A982D8
void JuiceHookManager::LogOnlinePhotoUploaded(const char *name)
{
    if (GetHookLevel(JuiceGroups::kASSET_COVERAGE, JuiceChannels::kASSET) >= JuiceLevels::kENABLED)
    {
        JuiceHook::Instance()->GameEvent("Online", "Photo_Uploaded", "", 0, 0.0f, "", "", "");
    }
}

/// Reports an uploaded video (the name is not sent).
// 0x82A983C0
void JuiceHookManager::LogOnlineVideoUploaded(const char *name)
{
    if (GetHookLevel(JuiceGroups::kASSET_COVERAGE, JuiceChannels::kASSET) >= JuiceLevels::kENABLED)
    {
        JuiceHook::Instance()->GameEvent("Online", "Video_Uploaded", "", 0, 0.0f, "", "", "");
    }
}

/// Counts a played sound effect, and the use of this hook.
// 0x82A984A8
void JuiceHookManager::SfxLogging(const char *name)
{
    if (GetHookLevel(JuiceGroups::kASSET_COVERAGE, JuiceChannels::kAUDIO) >= JuiceLevels::kLEVEL2)
    {
        JuiceHook::Instance()->AssetHit("AUDIO_SOUND_EFFECTS", name, "", 1);
        JuiceHook::Instance()->AssetHit("JUICE_TOOLS_USED", "SFX_ASSET_HOOK", "", 1);
    }
}

/// Counts a create-a-skater asset taken into the back end (by its ID as a decimal string).
// 0x82AC6430
void JuiceHookManager::CaCAssetIntoBELogging(int assetId)
{
    if (GetHookLevel(JuiceGroups::kASSET_COVERAGE, JuiceChannels::kASSET) >= JuiceLevels::kENABLED)
    {
        std::stringstream ss;
        std::string str;
        ss << assetId;
        ss >> str;
        JuiceHook::Instance()->AssetHit("CAC_ASSETS_INTO_BE", str.c_str(), "", 1);
    }
}

/// Reports a replay.
// 0x82AA36B8
void JuiceHookManager::LogReplayEvent()
{
    if (JuiceHook::Instance()->IsConnected() && JuiceHookManagerSingleton::Get().GetHookLevel(JuiceGroups::kEVENTS, JuiceChannels::kSTATE) >= JuiceLevels::kENABLED)
    {
        JuiceHook::Instance()->GameEvent("State", "Replay", "", 0, 0.0f, "", "", "");
    }
}

/// Reports an integer personal best of a category.
// 0x82AA37F8
void JuiceHookManager::LogPersonalBestInt(const char *category, int intValue)
{
    if (JuiceHook::Instance()->IsConnected() && JuiceHookManagerSingleton::Get().GetHookLevel(JuiceGroups::kEVENTS, JuiceChannels::kCHALLENGE) >= JuiceLevels::kENABLED)
    {
        JuiceHook::Instance()->GameEvent("State", "Personal Best", "", intValue, 0.0f, category, "", "");
    }
}

/// Reports a float personal best of a category.
// 0x82AA3940
void JuiceHookManager::LogPersonalBestFloat(const char *category, float floatValue)
{
    if (JuiceHook::Instance()->IsConnected() && JuiceHookManagerSingleton::Get().GetHookLevel(JuiceGroups::kEVENTS, JuiceChannels::kCHALLENGE) >= JuiceLevels::kENABLED)
    {
        JuiceHook::Instance()->GameEvent("State", "Personal Best", "", 0, floatValue, category, "", "");
    }
}

/// Counts a played song.
// 0x82A98590
void JuiceHookManager::MusicAssetLogging(const char *songInfo)
{
    if (GetHookLevel(JuiceGroups::kASSET_COVERAGE, JuiceChannels::kAUDIO) >= JuiceLevels::kENABLED)
    {
        JuiceHook::Instance()->AssetHit("AUDIO_SONG", songInfo, "", 1);
    }
}

/// Listens to the world painter's key changes (for the district the skater is in).
// 0x82AB7830
void JuiceHookManager::AddJuiceWorldPainterKeyChangeMessageHandler()
{
    juiceWorldPainterMessageHandler = Sk8::TheSimulation::Get().GetWorldPainter().GetBroadcaster().AddHandler(this, &JuiceHookManager::JuiceWorldPainterKeyChangeMessageHandler, 0);
}

/// Keeps the key of the districts layer as the current district.
// 0x82A98640
void JuiceHookManager::JuiceWorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg)
{
    if (msg.GetLayerID() == WorldPainter::eDistricts)
    {
        mWorldDistrict = static_cast<int>(msg.GetKey());
    }
}

/// The name of a trick type ("None" for the types without one).
// 0x82A98660
const char *JuiceHookManager::GetHookTypeCStr(Sk8::Score::ETrickType trick)
{
    switch (trick)
    {
    case Sk8::Score::eTrickTypeAir:
        return "Air";
    case Sk8::Score::eTrickTypeFlip:
        return "Flip";
    case Sk8::Score::eTrickTypeGap:
        return "Gap";
    case Sk8::Score::eTrickTypeGrab:
        return "Grab";
    case Sk8::Score::eTrickTypeGrind:
        return "Grind";
    case Sk8::Score::eTrickTypeInvert:
        return "Invert";
    case Sk8::Score::eTrickTypeManual:
        return "Manual";
    case Sk8::Score::eTrickTypeSlide:
        return "Slide";
    case Sk8::Score::eTrickTypeSpin:
        return "Spin";
    default:
        return "None";
    }
}

} // namespace HookManager
} // namespace Juice
