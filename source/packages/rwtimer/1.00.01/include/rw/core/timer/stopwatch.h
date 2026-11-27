// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare timer stopwatches: elapsed time in a chosen unit, and a stopwatch with a time limit.

#ifndef RW_CORE_TIMER_STOPWATCH_H
#define RW_CORE_TIMER_STOPWATCH_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace timer {

/// A stopwatch: measures elapsed time, while running, in the units it is set to (stopwatch or
/// CPU cycles, nanoseconds to minutes, or user defined cycles per unit). It follows EAStdC's
/// EA::StdC::Stopwatch.
class Stopwatch
{
public:
    /// The units a stopwatch measures in.
    enum Units
    {
        UnitsCycles = 0,
        UnitsCPUCycles = 1,
        UnitsNanoseconds = 2,
        UnitsMicroseconds = 3,
        UnitsMilliseconds = 4,
        UnitsSeconds = 5,
        UnitsMinutes = 6,
        UnitsUserDefined = 1000,
    };

protected:
    Stopwatch::Units mUnits;
    unsigned __int64 mStartTime;
    unsigned __int64 mTotalElapsedTime;
    float mStopwatchCyclesToUnitsCoefficient;

public:
    // No default arguments: EAStdC's Stopwatch has them, but the binary has no default constructor
    // closure and every call site passes both arguments.
    Stopwatch(Stopwatch::Units units, bool startImmediately);

    Stopwatch(const Stopwatch &stopwatch);

    // 0x82880888
    virtual ~Stopwatch()
    {
    }

    Stopwatch &operator=(const Stopwatch &stopwatch);

    Stopwatch::Units GetUnits() const;

    void SetUnits(Stopwatch::Units units);

    void SetUserDefinedCyclesPerUnit(float cyclesPerUnit);

    void Start();

    void Stop();

    void Reset();

    void Restart();

    bool IsRunning() const;

    unsigned __int64 GetElapsedTime() const;

    void SetElapsedTime(unsigned __int64 elapsedTime);

    float GetElapsedTimeFloat() const;

    void SetElapsedTimeFloat(float ElapsedTime);

    static unsigned __int64 GetStopwatchCycle();

    static unsigned __int64 GetStopwatchFrequency();

    static float GetStopwatchCyclesPerUnit(Stopwatch::Units units);

    static unsigned __int64 GetCPUCycle();

    static unsigned __int64 GetCPUFrequency();

    static float GetCPUCyclesPerUnit(Stopwatch::Units units);
};

/// A stopwatch with a time limit: SetTimeLimit sets the limit, IsTimeUp and GetTimeRemaining
/// tell how the elapsed time compares with it.
class LimitStopwatch : public Stopwatch
{
protected:
    unsigned __int64 mEndTime;

public:
    /**
      \brief Constructs a stopped limit stopwatch without a time limit.
      \param units  The units it measures in (no default: the binary has no default constructor
                    closure and its one call site, LoadCmdTranslator::mTimer, passes
                    UnitsMilliseconds).
    */
    // 0x8385C9A8
    LimitStopwatch(Stopwatch::Units units)
        : Stopwatch(units, false),
          mEndTime(0)
    {
    }

    // 0x8385CA48
    virtual ~LimitStopwatch()
    {
    }

    void SetTimeLimit(unsigned int Limit, bool StartImmediately);

    bool IsTimeUp() const;

    __int64 GetTimeRemaining() const;

    float GetTimeRemainingFloat() const;
};

} // namespace timer
} // namespace core
} // namespace rw

// The inline members (Start, Reset, Restart and the cycle counters): every includer sees them, as in
// the original (the binary inlines Start into the callers outside stopwatch.cpp, e.g. Path's
// PathToRWFileSystem constructor; only stopwatch.cpp calls the out-of-line copy 0x8288A298).
#include "rw/core/timer/detail/inlines.h"

#endif // RW_CORE_TIMER_STOPWATCH_H
