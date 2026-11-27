// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::HookManager::JuiceHookManager: the game's telemetry (Juice) hook manager. Logging is filtered by
/// group, channel and level; it records events, assets, stats, challenge, online and frame-time data.

#ifndef JUICE_JUICEHOOKMANAGER_H
#define JUICE_JUICEHOOKMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "eathread/eathread_rwmutex.h"
#include "command/commanddata.h"
#include "inireader.h"
#include "rw/math/vpu/vector3.h"
#include "score/trickpattern.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

class cMsgWorldPainter_KeyChange;
namespace xcore {

class StopWatch;

} // namespace xcore

namespace Juice {
namespace HookManager {

namespace JuiceChannels {

/// Channels of Juice logging, one per game subsystem (AI, Apt, animation, assets, audio, camera, challenge, FMV/NIS,
/// data, debug, front end, ms per frame, localization, living world, Lua, metrics, online, physics, Plasma, render,
/// simulation, state, system).
enum eJuiceChannel
{
    kAI = 0,
    kAPT = 1,
    kANIM = 2,
    kASSET = 3,
    kAUDIO = 4,
    kCAMERA = 5,
    kCHALLENGE = 6,
    kFMV_NIS = 7,
    kDATA = 8,
    kDEBUG = 9,
    kDEFAULT = 10,
    kFE = 11,
    kMS_PER_FRAME = 12,
    kLOCALIZATION = 13,
    kJUICE = 14,
    kLIVINGWORLD = 15,
    kLUA = 16,
    kMETRICS = 17,
    kONLINE = 18,
    kPHYSICS = 19,
    kPLASMA = 20,
    kRENDER = 21,
    kSIMULATION = 22,
    kSTATE = 23,
    kSYSTEM = 24,
    kNUMCHANNELS = 25,
};

} // namespace JuiceChannels

namespace JuiceGroups {

/// Groups of Juice logging, one per kind of record (asserts, asset coverage, define and set with their version
/// variants, events, global stats, log text, stats, TTY logging, tracker).
enum eJuiceGroup
{
    kASSERTS = 0,
    kASSET_COVERAGE = 1,
    kASSET_DEFINE = 2,
    kASSET_SET = 3,
    kASSET_VERSION_COVERAGE = 4,
    kASSET_VERSION_DEFINE = 5,
    kASSET_VERSION_SET = 6,
    kEVENTS = 7,
    kGLOBALSTATS = 8,
    kLOGTEXT = 9,
    kSTATS = 10,
    kTTY_LOGGING = 11,
    kTRACKER = 12,
    kNUMGROUPS = 13,
};

} // namespace JuiceGroups

namespace JuiceLevels {

/// Detail levels of Juice logging: enabled, level 2, level 3, max level.
enum eJuiceLevel
{
    kENABLED = 1,
    kLEVEL2 = 2,
    kLEVEL3 = 3,
    kMAXLEVEL = 4,
};

} // namespace JuiceLevels

/// The kind of living-world entity NpcLogging and VehicleLogging report.
enum eLivingWorldTracked
{
    kNPC = 0,
    kVechicle = 1,
    kCount = 2,
};

/// Hooks of the Juice game-metrics tool: sends events, assets, stats, challenge, online and
/// frame-time data to the Juice connection, filtered by group, channel and level.
class JuiceHookManager
{
public:
    /// The three frame-time thresholds (low, medium, high) of the simulation-thread events.
    enum eJuiceSimFPSThresholds
    {
        kSimLow = 0,
        kSimMedium = 1,
        kSimHigh = 2,
        kNumSimFPSEvents = 3,
    };

    /// The three frame-time thresholds (low, medium, high) of the presentation-thread events.
    enum eJuicePresFPSThresholds
    {
        kPresLow = 0,
        kPresMedium = 1,
        kPresHigh = 2,
        kNumPresFPSEvents = 3,
    };

private:
    static const int STR_LEN;
    static const unsigned int TIME_LOG_SAMPLE_SIZE;
    static const unsigned int TIME_BETWEEN_MIN_MAX_SPF_SAMPLE;
    float mPresTimeThresholds;
    float mSimTimeThresholds;
    rw::math::vpu::Vector3 mLoggedPresCoord;
    rw::math::vpu::Vector3 mLoggedSimCoord;
    char mPresEventString[50];
    char mSimEventString[50];
    unsigned int mPresTimeLogCount;
    unsigned int mSimTimeLogCount;
    double mPresTimeSum;
    double mSimTimeSum;
    bool mEnableGetSpfEvents_Pres;
    bool mEnableGetSpfEvents_Sim;
    unsigned int mPresThreadEventLogPeriod;
    unsigned int mSimThreadEventLogPeriod;
    float mPresMaxTime;
    float mSimMaxTime;
    float mPresMinTime;
    float mSimMinTime;
    char mSpfEventDescription_Pres[128];
    char mSpfEventDescription_Sim[128];
    int mWorldDistrict;
    Hermes::SmartHandle juiceWorldPainterMessageHandler;
    EA::Thread::RWMutex mDynamicMutex;

public:
    JuiceHookManager();

    ~JuiceHookManager();

    void SetHookLevel(JuiceGroups::eJuiceGroup group, JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level);

    void SetHookLevelsByGroup(JuiceGroups::eJuiceGroup group, JuiceLevels::eJuiceLevel level);

    void SetHookLevelsByChannel(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level);

    int GetHookLevel(JuiceGroups::eJuiceGroup group, JuiceChannels::eJuiceChannel channel) const;

    void ResetJuiceGameTick();

    float GetJuiceGameTick() const;

    void JuiceDynamicEvent(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, rw::math::vpu::Vector3 position, rw::math::vpu::Vector3 target, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicEvent(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, rw::math::vpu::Vector3 position, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicEvent(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, float x, float y, float z, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicEvent(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, const char *coordinates, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicAsset(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicAssetMultiSet(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, int hits, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicAssetDefine(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicVersionedAsset(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *version, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicVersionedAssetMultiSet(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *version, int times, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicVersionedAssetDefine(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *version, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicPrintf(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *format, ...);

    void JuiceDynamicLogAssert(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, int lineNumber, const char *functionName, const char *fileName, const char *condition, const char *message, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicLogText(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *text, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicLogGlobalStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicLogGlobalStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const float val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicLogGlobalStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const int val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicLogGameStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const char *val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicLogGameStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *category, const char *name, const float val, Juice::GameLevel gamelevel, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicLogGameStat(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, Juice::GameLevel gamelevel, const char *category, const char *name, const int val, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicVisualizationTracker(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *objectTracker, const char *additionalInformation, const char *imageName, const char *coords, JuiceGroups::eJuiceGroup group);

    void JuiceDynamicVisualizationTracker(JuiceChannels::eJuiceChannel channel, JuiceLevels::eJuiceLevel level, const char *objectTracker, const char *additionalInformation, const char *imageName, rw::math::vpu::Vector3 pos, JuiceGroups::eJuiceGroup group);

    void SfxLogging(const char *name);

    void MusicAssetLogging(const char *songInfo);

    void StartOfflineChallenge(const ChallengeRuntime::cActivity *activity);

    void WinChallengeLogging(const ChallengeRuntime::cActivity *activity);

    void LoseChallengeLogging(const ChallengeRuntime::cActivity *activity);

    void StartOnlineChallenge(const unsigned __int64 challengeKey);

    void FinishOnlineChallenge(const unsigned __int64 challengeKey, const int localPlayerRank);

    void StartPartyPlayChallenge(const ChallengeRuntime::cActivity *activity);

    void LogLanguage(const char *languageName);

    void FmvLogging(const char *filename, bool isPlayedToCompletion);

    void NisLogging(const char *filename, bool isPlayedToCompletion);

    void NpcLogging(int numPedestrians);

    void VehicleLogging(int numVehicles);

    void LivingWorldLoggingHelper(int numEntity, eLivingWorldTracked entityType);

    void PedestrianCollision(Sk8::ePedCollisionForce force, rw::math::vpu::Vector3 position);

    void LogMemAvail(const char *description, int memMetricsLogId);

    void LogCategoryStats(const char *description, int memMetricsLogId);

    static void LogOutOfMemoryStats(const char *allocatorName, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, unsigned int nMaxAvailable, void *pAllocFailureUser);

    void LogOnlinePlayerJoin(const char *playerName);

    void LogOnlinePlayerLeave(const char *playerName, int reason);

    void LogOnlinePhotoUploaded(const char *name);

    void LogOnlineVideoUploaded(const char *name);

    void PresThreadTimeLogging(float dT);

    void SimThreadTimeLoggingStart(xcore::StopWatch *stopWatch);

    void SimThreadTimeLoggingEnd(xcore::StopWatch *stopWatch);

    void SetEnableTimeLogging_Pres(int enable, const char *description);

    void SetEnableTimeLogging_Sim(int enable, const char *description);

    void AddJuiceWorldPainterKeyChangeMessageHandler();

    void JuiceWorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg);

    void CaCAssetIntoBELogging(int assetId);

    void LogReplayEvent();

    void LogPersonalBestInt(const char *category, int intValue);

    void LogPersonalBestFloat(const char *category, float floatValue);

    static const char *GetHookTypeCStr(Sk8::Score::ETrickType trick);

private:
    void FmvNisLogging_Helper(JuiceLevels::eJuiceLevel hookLevel, JuiceChannels::eJuiceChannel juiceChannel, JuiceGroups::eJuiceGroup juiceGroup, const char *filename, bool isPlayedToCompletion, const char *coverageType) const;

    bool VectorChanged(rw::math::vpu::Vector3 pos1, rw::math::vpu::Vector3 pos2);
};

} // namespace HookManager
} // namespace Juice

#endif // JUICE_JUICEHOOKMANAGER_H
