// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CoverageManager and CoveragePoint: Juice code coverage points, game statistics, events and
/// tracker reports sent to the Juice server.

#ifndef COVERAGE_JUICECOVERAGE_H
#define COVERAGE_JUICECOVERAGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juice/inireader.h"
#include "juicecore/juiceprocessor.h"

namespace Juice {

class cJuiceCom;
class CoveragePoint;

/// Singleton processor for the server's coverage tool: registers coverage points and reports their
/// hits, and sends assets, game statistics (per game cycle level, counted in mCurrentCycle), events
/// and tracker entries while the server has that area (ASSETS, STATS, EVENTS) switched on.
class CoverageManager : private Processor
{
public:
    static CoverageManager *(*Activate)();
private:
    static const int ASSETS = 0;
    static const int STATS = 1;
    static const int EVENTS = 2;
    static const int NUM_AREAS = 3;
    static const int NUM_INDEPENDENT_CYCLES = 6;
    static const int NUM_NESTED_CYCLES = 4;
    static const int NUM_CYCLES = 10;
    int mCurrentCycle[NUM_CYCLES];
    int mMapFileOffset;
    int mNextCoverageSlot;
    int mAssetsEnabled;
    int mStatsEnabled;
    int mEventsEnabled;
    int mGameTrackerEnabled;
    unsigned int mMaxEvents;
    int CoverageManager::*mFlagPointers[NUM_AREAS];
    static const int kMaxPoints = 32;
    CoveragePoint *mCoveragePoints[kMaxPoints];

public:
    static CoverageManager *InstanceFunction();

    void Register(CoveragePoint *point, const void *function, const unsigned char gameArea, const char *file, const int line);

    void SendHit(CoveragePoint *point);

    virtual void SendAsset(const char *category, const char *name, const char *version, const int hits);

    virtual void SendGameStat(GameLevel level, const char *category, const char *name, const int val);

    virtual void SendGameStat(GameLevel level, const char *category, const char *name, const float val);

    virtual void SendGameStat(GameLevel level, const char *category, const char *name, const char *val);

    virtual void SendEvent(const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, const char *coordinates, float gameTime);

    virtual void SendTracker(const char *objectTracked, const char *additionalInfo, const char *imageName, const char *coordinates);

    virtual void Initialize(cJuiceCom *communicator);

    virtual void ProcessMessage(const int message);

    virtual void Update();

    virtual void Disable();

    virtual void AdvanceCycle(GameLevel level);

    virtual void ResetCycle(GameLevel level);

private:
    CoverageManager();

    virtual ~CoverageManager()
    {
    }

    void SendAllCoverage();
};

/// One instrumented code location: registers itself with the CoverageManager when constructed and
/// reports each Hit until its hit count saturates at 255.
class CoveragePoint
{
    // CoverageManager::SendHit counts the hit in mHitCount itself.
    friend class CoverageManager;

    unsigned char mHitCount;
    unsigned char mGameArea;

public:
    CoveragePoint(const int gameArea, const char *file, const long line);

    virtual ~CoveragePoint()
    {
    }

    void Hit();
};

} // namespace Juice

#endif // COVERAGE_JUICECOVERAGE_H
