// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CoverageManager and CoveragePoint: code coverage points, game statistics, events and tracker
/// entries reported to the Juice server.
///
/// Statistics are counted per game cycle: GameLevel 1-10 indexes mCurrentCycle (level - 1), each
/// stat carries the current cycle number of its level, and AdvanceCycle moves a level on (levels
/// up to LEVEL4 are nested cycles the server is told about). The server switches the reporting
/// areas (ASSETS, STATS, EVENTS) on and off through mFlagPointers, and caps the number of events
/// and tracker entries sent (mMaxEvents) when it switches EVENTS on.

#include "coverage/juicecoverage.h"
#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

/// Breaks into the debugger unless expr holds. The coverage range checks have this if/else form in
/// the binary, not the if (!(expr)) of JUICE_ASSERT.
#define COVERAGE_ASSERT(expr) if (expr) {} else DebugSystem::Break()

namespace Juice {

CoverageManager *(*CoverageManager::Activate)() = CoverageManager::InstanceFunction;

/// Type tags the server reads before a game statistic's value.
enum
{
    kStatTypeInt = 'i',
    kStatTypeString = 's',
    kStatTypeFloat = 'f'
};

/**
  \brief Returns the coverage manager, constructing it on first use.
*/
// 0x8371AA60
CoverageManager *CoverageManager::InstanceFunction()
{
    static CoverageManager coverageManagerInstance;
    return &coverageManagerInstance;
}

/**
  \brief Starts with every reporting area on, no event limit and every cycle at 1, and registers
         the manager in JuiceMgrAccess.
*/
// 0x8371AAD0
CoverageManager::CoverageManager()
: Processor(),
  mNextCoverageSlot(0),
  mAssetsEnabled(1),
  mStatsEnabled(1),
  mEventsEnabled(1),
  mGameTrackerEnabled(1),
  mMaxEvents(0xFFFFFFFF)   // no limit until the server sets one
{
    for (int i = 0; i < NUM_CYCLES; ++i)
        mCurrentCycle[i] = 1;

    mFlagPointers[ASSETS] = &CoverageManager::mAssetsEnabled;
    mFlagPointers[STATS] = &CoverageManager::mStatsEnabled;
    mFlagPointers[EVENTS] = &CoverageManager::mEventsEnabled;
    JuiceMgrAccess::pJuiceCoverageMgr = this;
}

/**
  \brief Records a new coverage point and announces it to the server (sent at once).
  \param point     The coverage point; its address identifies it to the server.
  \param function  The function it is in (sent relative to mMapFileOffset).
  \param gameArea  The game area it belongs to.
  \param file      Source file of the point.
  \param line      Source line of the point.
*/
// 0x8371ABC8
void CoverageManager::Register(CoveragePoint *point, const void *function, const unsigned char gameArea, const char *file, const int line)
{
    mCoveragePoints[mNextCoverageSlot++] = point;
    mCom->NewMsg(COVERAGE_POINT);
    mCom->PutInt((int)point);
    mCom->PutInt((int)function - mMapFileOffset);
    mCom->PutChar(gameArea);
    mCom->PutString(file);
    mCom->PutInt(line);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Counts a hit of a coverage point and reports it, while the manager is enabled.
*/
// 0x8371ACB0
void CoverageManager::SendHit(CoveragePoint *point)
{
    if (mEnabled)
    {
        ++point->mHitCount;
        mCom->NewMsg(COVERAGE_HIT);
        mCom->PutInt((int)point);
        mCom->EndMsg();
    }
}

/**
  \brief Reports an asset (category, name, version and hit count) while assets are switched on.
*/
// 0x8371AD28
void CoverageManager::SendAsset(const char *category, const char *name, const char *version, const int hits)
{
    if (mAssetsEnabled)
    {
        mCom->NewMsg(COVERAGE_VASSET_SET);
        mCom->PutString(category);
        mCom->PutString(name);
        mCom->PutString(version);
        mCom->PutInt(hits);
        mCom->EndMsg();
    }
}

/**
  \brief Reports an integer game statistic for the current cycle of a level, while statistics are
         switched on.
  \param level     The game cycle level the statistic belongs to (LEVEL1-GAME_CYCLE_NUM_CYCLES).
  \param category  Statistic category.
  \param name      Statistic name.
  \param val       The value.
*/
// 0x8371ADC8
void CoverageManager::SendGameStat(GameLevel level, const char *category, const char *name, const int val)
{
    int cycleLevel = level;

    if (mStatsEnabled && cycleLevel <= GAME_CYCLE_NUM_CYCLES)
    {
        mCom->NewMsg(COVERAGE_STAT);
        mCom->PutInt(cycleLevel);
        mCom->PutString(category);
        mCom->PutInt(mCurrentCycle[cycleLevel - 1]);
        int dataType = kStatTypeInt;
        mCom->PutChar(dataType);
        mCom->PutString(name);
        mCom->PutInt(val);
        mCom->EndMsg();
    }
}

/**
  \brief Reports a string game statistic; see the integer SendGameStat.
*/
// 0x8371AEB8
void CoverageManager::SendGameStat(GameLevel level, const char *category, const char *name, const char *val)
{
    int cycleLevel = level;

    if (mStatsEnabled && cycleLevel <= GAME_CYCLE_NUM_CYCLES)
    {
        mCom->NewMsg(COVERAGE_STAT);
        mCom->PutInt(cycleLevel);
        mCom->PutString(category);
        mCom->PutInt(mCurrentCycle[cycleLevel - 1]);
        int dataType = kStatTypeString;
        mCom->PutChar(dataType);
        mCom->PutString(name);
        mCom->PutString(val);
        mCom->EndMsg();
    }
}

/**
  \brief Reports a float game statistic; see the integer SendGameStat.
*/
// 0x8371AFA8
void CoverageManager::SendGameStat(GameLevel level, const char *category, const char *name, const float val)
{
    int cycleLevel = level;

    if (mStatsEnabled && cycleLevel <= GAME_CYCLE_NUM_CYCLES)
    {
        mCom->NewMsg(COVERAGE_STAT);
        mCom->PutInt(cycleLevel);
        mCom->PutString(category);
        mCom->PutInt(mCurrentCycle[cycleLevel - 1]);
        int dataType = kStatTypeFloat;
        mCom->PutChar(dataType);
        mCom->PutString(name);
        mCom->PutFloat(val);
        mCom->EndMsg();
    }
}

/**
  \brief Reports a game event with the current frame, while events are switched on and the
         server's event limit is not used up.
*/
// 0x8371B098
void CoverageManager::SendEvent(const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, const char *coordinates, float gameTime)
{
    if (mEventsEnabled && mMaxEvents != 0)
    {
        mCom->NewMsg(COVERAGE_EVENT);
        mCom->PutString(category);
        mCom->PutString(event);
        mCom->PutString(outcomeString);
        mCom->PutInt(intValue);
        mCom->PutFloat(floatResult);
        mCom->PutString(stringResult);
        mCom->PutString(imageName);
        mCom->PutString(coordinates);
        mCom->PutInt(JuiceHook::Instance()->GetFrame());
        mCom->PutFloat(gameTime);
        mCom->EndMsg();
        --mMaxEvents;
    }
}

/**
  \brief Reports a game tracker entry, while the tracker is on and the server's event limit is
         not used up.
*/
// 0x8371B1E0
void CoverageManager::SendTracker(const char *objectTracked, const char *additionalInfo, const char *imageName, const char *coordinates)
{
    if (mGameTrackerEnabled && mMaxEvents != 0)
    {
        mCom->NewMsg(GAME_TRACKER);
        mCom->PutString(objectTracked);
        mCom->PutString(additionalInfo);
        mCom->PutString(imageName);
        mCom->PutString(coordinates);
        // The image name goes out a second time, in the slot after the coordinates.
        mCom->PutString(imageName);
        mCom->EndMsg();
        --mMaxEvents;
    }
}

/**
  \brief Moves a level on to its next cycle; the server hears about the nested levels (up to
         LEVEL4) only.
*/
// 0x8371B2B0
void CoverageManager::AdvanceCycle(GameLevel level)
{
    int cycleLevel = level;

    if (mStatsEnabled && cycleLevel <= GAME_CYCLE_NUM_CYCLES)
    {
        if (cycleLevel <= LEVEL4)
        {
            mCom->NewMsg(COVERAGE_ADVANCE_CYCLE);
            mCom->PutInt(cycleLevel);
            mCom->EndMsg();
        }

        ++mCurrentCycle[cycleLevel - 1];
    }
}

/**
  \brief Starts a level's cycle count over at 1 (levels LEVEL4 and up only).
*/
// 0x8371B368
void CoverageManager::ResetCycle(GameLevel level)
{
    int cycleLevel = level;

    if (mStatsEnabled && cycleLevel <= GAME_CYCLE_NUM_CYCLES && cycleLevel >= LEVEL4)
        mCurrentCycle[cycleLevel - 1] = 1;
}

/**
  \brief Takes the communicator and tells the server the coverage manager is up.
*/
// 0x8371B3C0
void CoverageManager::Initialize(cJuiceCom *communicator)
{
    mCom = communicator;
    mCom->NewMsg(COVERAGE_INIT);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Handles a coverage command from the server: switches a reporting area (ASSETS, STATS,
         EVENTS) on or off, or sends all coverage.
*/
// 0x8371B418
void CoverageManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case COVERAGE_ENABLE:
        {
            int param1 = mCom->GetInt();
            COVERAGE_ASSERT(param1 >= 0 && param1 < NUM_AREAS);
            this->*mFlagPointers[param1] = 1;

            // Switching events on also sets how many events (and tracker entries) may be sent.
            if (param1 == EVENTS)
                mMaxEvents = mCom->GetInt();
            break;
        }

        case COVERAGE_DISABLE:
        {
            int param1 = mCom->GetInt();
            COVERAGE_ASSERT(param1 >= 0 && param1 < NUM_AREAS);
            this->*mFlagPointers[param1] = 0;
            break;
        }

        // Per game area switching is not supported.
        case COVERAGE_ENABLE_GAMEAREA:
            break;

        case COVERAGE_DISABLE_GAMEAREA:
            break;

        case COVERAGE_REQUEST_ALL:
            SendAllCoverage();
            break;

        default:
            // 283 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(283, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Coverage Manager.");
            break;
    }
}

/**
  \brief Nothing to shut down.
*/
// 0x8371B598
void CoverageManager::Disable()
{
}

/**
  \brief Nothing to do per update: everything is sent as it happens.
*/
// 0x8371B5A0
void CoverageManager::Update()
{
}

/**
  \brief Sending all coverage on request is not implemented in this version.
*/
// 0x8371B5A8
void CoverageManager::SendAllCoverage()
{
}

/**
  \brief Registers the point with the coverage manager, if one is active.
  \param gameArea  The game area the point belongs to.
  \param file      Source file of the point.
  \param line      Source line of the point.
*/
// 0x8371B5B0
CoveragePoint::CoveragePoint(const int gameArea, const char *file, const long line)
: mHitCount(0),
  mGameArea(gameArea)
{
    if (JuiceMgrAccess::pJuiceCoverageMgr != NULL)
        JuiceMgrAccess::pJuiceCoverageMgr->Register(this, NULL, gameArea, file, line);
}

/**
  \brief Reports a hit of the point, until its hit count saturates at 255.
*/
// 0x8371B648
void CoveragePoint::Hit()
{
    if (mHitCount < 255 && JuiceMgrAccess::pJuiceCoverageMgr != NULL)
        JuiceMgrAccess::pJuiceCoverageMgr->SendHit(this);
}

} // namespace Juice
