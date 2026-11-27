// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare timer: the stopwatch frequencies and unit conversion coefficients, and the
/// Stopwatch and LimitStopwatch members that are not inline.

#include "rw/core/timer/stopwatch.h"
#include "rw/core/timer/detail/inlines.h"

#include <xtl.h>

namespace rw {
namespace core {
namespace timer {

// The frequencies start at 1, not 0, so that nothing divides by zero before the setup has run.
unsigned __int64 mStopwatchFrequency = 1;   ///< Stopwatch cycles (performance counter ticks) per second.
unsigned __int64 mCPUFrequency = 1;         ///< CPU cycles per second.
int mTimeBaseCoefficient = 64;              ///< CPU cycles per stopwatch cycle.

// Unit conversion coefficients (GetCoefficients), in both directions, for stopwatch cycles and
// for CPU cycles.
float mMinutesToStopwatchCyclesCoefficient;
float mCPUCyclesToMicrosecondsCoefficient;
float mCPUCyclesToMinutesCoefficient;
float mStopwatchCyclesToNanosecondsCoefficient;
float mNanosecondsToCPUCyclesCoefficient;
float mCPUCyclesToMillisecondsCoefficient;
float mSecondsToStopwatchCyclesCoefficient;
float mStopwatchCyclesToSecondsCoefficient;
float mNanosecondsToStopwatchCyclesCoefficient;
float mCPUCyclesToSecondsCoefficient;
float mMillisecondsToStopwatchCyclesCoefficient;
float mMinutesToCPUCyclesCoefficient;
float mStopwatchCyclesToMillisecondsCoefficient;
float mCPUCyclesToNanosecondsCoefficient;
float mStopwatchCyclesToMicrosecondsCoefficient;
float mMillisecondsToCPUCyclesCoefficient;
float mMicrosecondsToStopwatchCyclesCoefficient;
float mStopwatchCyclesToMinutesCoefficient;
float mSecondsToCPUCyclesCoefficient;
float mMicrosecondsToCPUCyclesCoefficient;

// What reading the counter costs (the shortest time between two readings), subtracted from
// each measurement.
unsigned __int64 mStopwatchCycleReadingOverhead;
unsigned __int64 mCPUCycleReadingOverhead;

/// Start-up helper (1 byte) of the stopwatch timer: its constructor sets the stopwatch frequency to 49875000 ticks
/// per second (the Xbox 360 time base) when it is not set yet and computes the unit coefficients; one instance
/// (sEATS) is created during static initialization.
class AutoStopwatchSetup
{
public:
    AutoStopwatchSetup();
};

/// Sets the stopwatch up during static initialization.
static AutoStopwatchSetup sEATS;

// 0x833DF6D8
/**
  \brief The Xbox 360 frequencies.
  \param stopwatchFrequency  Receives the time base (performance counter) frequency.
  \param CPUFrequency        Receives the CPU clock frequency.
*/
static void GetFrequencies(unsigned __int64 &stopwatchFrequency, unsigned __int64 &CPUFrequency)
{
#if defined(EA_PLATFORM_XENON)
    stopwatchFrequency = 49875000;      // 49.875 MHz
    CPUFrequency = 3192000000;          // 3.192 GHz
#else
    // PC: the stopwatch counter is the host's performance counter (QueryPerformanceCounter, the
    // same call inlines.h reads) at its real frequency.  "CPU cycles" stay what they are on the
    // console, performance-counter ticks times a whole coefficient (GetCPUCycle): the coefficient
    // is chosen so that the CPU frequency is the console's 3.192 GHz to within one counter tick,
    // which keeps cycle counts in the magnitudes the profiling code was written for.
    LARGE_INTEGER frequency;
    if (!QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0)
        frequency.QuadPart = 10000000;
    stopwatchFrequency = (unsigned __int64)frequency.QuadPart;
    unsigned __int64 coefficient = (3192000000ull + stopwatchFrequency / 2) / stopwatchFrequency;
    if (coefficient == 0)
        coefficient = 1;
    CPUFrequency = stopwatchFrequency * coefficient;
#endif
}

// 0x833DF6F8
/**
  \brief Computes the unit conversion coefficients and the counter reading overheads from the
         frequencies, and the CPU cycles per stopwatch cycle.
*/
static void GetCoefficients()
{
    mStopwatchCyclesToMinutesCoefficient = (1.0f / (float)(__int64)mStopwatchFrequency) * (1.0f / 60.0f);
    mStopwatchCyclesToSecondsCoefficient = 1.0f / (float)(__int64)mStopwatchFrequency;
    mStopwatchCyclesToMillisecondsCoefficient = (1.0f / (float)(__int64)mStopwatchFrequency) * 1000.0f;
    mStopwatchCyclesToMicrosecondsCoefficient = (1.0f / (float)(__int64)mStopwatchFrequency) * 1000000.0f;
    mStopwatchCyclesToNanosecondsCoefficient = (1.0f / (float)(__int64)mStopwatchFrequency) * 1000000000.0f;

    mMinutesToStopwatchCyclesCoefficient = 1.0f / mStopwatchCyclesToMinutesCoefficient;
    mSecondsToStopwatchCyclesCoefficient = 1.0f / mStopwatchCyclesToSecondsCoefficient;
    mMillisecondsToStopwatchCyclesCoefficient = 1.0f / mStopwatchCyclesToMillisecondsCoefficient;
    mMicrosecondsToStopwatchCyclesCoefficient = 1.0f / mStopwatchCyclesToMicrosecondsCoefficient;
    mNanosecondsToStopwatchCyclesCoefficient = 1.0f / mStopwatchCyclesToNanosecondsCoefficient;

    // The cost of a reading is the shortest of 8 measured gaps between two readings.
    unsigned __int64 stopwatchOverhead = 0xFFFFFFFFFFFFFFFF;
    for (int i = 0; i < 8; ++i)
    {
        const unsigned __int64 start = Stopwatch::GetStopwatchCycle();
        const unsigned __int64 cycles = Stopwatch::GetStopwatchCycle() - start;
        if (stopwatchOverhead > cycles)
            stopwatchOverhead = cycles;
    }
    mStopwatchCycleReadingOverhead = stopwatchOverhead;

    mCPUCyclesToMinutesCoefficient = (1.0f / (float)(__int64)mCPUFrequency) * (1.0f / 60.0f);
    mCPUCyclesToSecondsCoefficient = 1.0f / (float)(__int64)mCPUFrequency;
    mCPUCyclesToMillisecondsCoefficient = (1.0f / (float)(__int64)mCPUFrequency) * 1000.0f;
    mCPUCyclesToMicrosecondsCoefficient = (1.0f / (float)(__int64)mCPUFrequency) * 1000000.0f;
    mCPUCyclesToNanosecondsCoefficient = (1.0f / (float)(__int64)mCPUFrequency) * 1000000000.0f;

    mNanosecondsToCPUCyclesCoefficient = 1.0f / mCPUCyclesToNanosecondsCoefficient;
    mMicrosecondsToCPUCyclesCoefficient = 1.0f / mCPUCyclesToMicrosecondsCoefficient;
    mMillisecondsToCPUCyclesCoefficient = 1.0f / mCPUCyclesToMillisecondsCoefficient;
    mSecondsToCPUCyclesCoefficient = 1.0f / mCPUCyclesToSecondsCoefficient;
    mMinutesToCPUCyclesCoefficient = 1.0f / mCPUCyclesToMinutesCoefficient;

    unsigned __int64 cpuOverhead = 0xFFFFFFFFFFFFFFFF;
    for (int i = 0; i < 8; ++i)
    {
        const unsigned __int64 start = Stopwatch::GetCPUCycle();
        const unsigned __int64 cycles = Stopwatch::GetCPUCycle() - start;
        if (cpuOverhead > cycles)
            cpuOverhead = cycles;
    }

    mTimeBaseCoefficient = (int)(mCPUFrequency / mStopwatchFrequency);
    mCPUCycleReadingOverhead = cpuOverhead;
}

// 0x833DF920
/**
  \brief Sets the frequencies and computes the coefficients.
*/
static void StopwatchSetup()
{
    GetFrequencies(mStopwatchFrequency, mCPUFrequency);
    GetCoefficients();
}

// 0x833DF948
/**
  \brief Sets the stopwatch up unless that has been done.
*/
AutoStopwatchSetup::AutoStopwatchSetup()
{
    if (mStopwatchFrequency <= 1)
        StopwatchSetup();
}

// 0x833DFF68
/**
  \brief Creates a stopwatch.
  \param units             The units it measures in.
  \param startImmediately  Whether it starts now.
*/
Stopwatch::Stopwatch(Stopwatch::Units units, bool startImmediately)
: mUnits(UnitsCycles),
  mStartTime(0),
  mTotalElapsedTime(0),
  mStopwatchCyclesToUnitsCoefficient(1.0f)
{
    // A stopwatch may be created during static initialization before sEATS is.
    if (mStopwatchFrequency <= 1)
        StopwatchSetup();

    SetUnits(units);
    if (startImmediately)
        Start();
}

// 0x833DF9A8
/**
  \brief Sets the units the stopwatch measures in (user defined units start at one cycle per
         unit; see SetUserDefinedCyclesPerUnit).
  \param units  The units.
*/
void Stopwatch::SetUnits(Stopwatch::Units units)
{
    mUnits = units;

    switch (units)
    {
        case UnitsCycles:
        case UnitsCPUCycles:
        case UnitsUserDefined:
            mStopwatchCyclesToUnitsCoefficient = 1.0f;
            break;

        case UnitsNanoseconds:
            mStopwatchCyclesToUnitsCoefficient = mStopwatchCyclesToNanosecondsCoefficient;
            break;

        case UnitsMicroseconds:
            mStopwatchCyclesToUnitsCoefficient = mStopwatchCyclesToMicrosecondsCoefficient;
            break;

        case UnitsMilliseconds:
            mStopwatchCyclesToUnitsCoefficient = mStopwatchCyclesToMillisecondsCoefficient;
            break;

        case UnitsSeconds:
            mStopwatchCyclesToUnitsCoefficient = mStopwatchCyclesToSecondsCoefficient;
            break;

        case UnitsMinutes:
            mStopwatchCyclesToUnitsCoefficient = mStopwatchCyclesToMinutesCoefficient;
            break;
    }
}

// 0x833DFA58
/**
  \brief Sets the size of a user defined unit.
  \param cyclesPerUnit  Stopwatch cycles per unit.
*/
void Stopwatch::SetUserDefinedCyclesPerUnit(float cyclesPerUnit)
{
    mStopwatchCyclesToUnitsCoefficient = 1.0f / cyclesPerUnit;
}

// 0x833DFA70
/**
  \brief Stops the stopwatch, adding the time since Start to the elapsed time.
*/
void Stopwatch::Stop()
{
    if (mStartTime != 0)
    {
        unsigned __int64 now;
        if (mUnits == UnitsCPUCycles)
            now = GetCPUCycle();
        else
            now = GetStopwatchCycle();

        // A measurement no longer than the cost of reading the counter counts as one cycle.
        const unsigned __int64 elapsed = now - mStartTime;
        if (elapsed > mStopwatchCycleReadingOverhead)
            mTotalElapsedTime += elapsed - mStopwatchCycleReadingOverhead;
        else
            mTotalElapsedTime += 1;

        mStartTime = 0;
    }
}

// 0x833DFB18
/**
  \brief The elapsed time, including the current run if the stopwatch is running.
  \return  The time in the stopwatch's units, rounded.
*/
unsigned __int64 Stopwatch::GetElapsedTime() const
{
    unsigned __int64 elapsedTime = mTotalElapsedTime;

    if (mStartTime != 0)
    {
        unsigned __int64 now;
        if (mUnits == UnitsCPUCycles)
            now = GetCPUCycle();
        else
            now = GetStopwatchCycle();

        const unsigned __int64 elapsed = now - mStartTime;
        if (elapsed > mStopwatchCycleReadingOverhead)
            elapsedTime += elapsed - mStopwatchCycleReadingOverhead;
        else
            elapsedTime += 1;
    }

    return (__int64)(mStopwatchCyclesToUnitsCoefficient * (float)(__int64)elapsedTime + 0.49999f);
}

// 0x833DFBE0
/**
  \brief Sets the elapsed time.
  \param elapsedTime  The time in the stopwatch's units.
*/
void Stopwatch::SetElapsedTime(unsigned __int64 elapsedTime)
{
    mTotalElapsedTime = (__int64)((float)(__int64)elapsedTime / mStopwatchCyclesToUnitsCoefficient + 0.49999f);
}

// 0x833DFC18
/**
  \brief The elapsed time, including the current run if the stopwatch is running.
  \return  The time in the stopwatch's units.
*/
float Stopwatch::GetElapsedTimeFloat() const
{
    unsigned __int64 elapsedTime = mTotalElapsedTime;

    if (mStartTime != 0)
    {
        unsigned __int64 now;
        if (mUnits == UnitsCPUCycles)
            now = GetCPUCycle();
        else
            now = GetStopwatchCycle();

        const unsigned __int64 elapsed = now - mStartTime;
        if (elapsed > mStopwatchCycleReadingOverhead)
            elapsedTime += elapsed - mStopwatchCycleReadingOverhead;
        else
            elapsedTime += 1;
    }

    return mStopwatchCyclesToUnitsCoefficient * (float)(__int64)elapsedTime;
}

// 0x833DFCD0
/**
  \brief Sets the elapsed time.
  \param ElapsedTime  The time in the stopwatch's units.
*/
void Stopwatch::SetElapsedTimeFloat(float ElapsedTime)
{
    mTotalElapsedTime = (__int64)(ElapsedTime / mStopwatchCyclesToUnitsCoefficient);
}

// 0x833DFCE8
/**
  \brief Stopwatch cycles per unit.
  \param units  The units.
  \return       The cycles per unit (1 for cycles and user defined units).
*/
float Stopwatch::GetStopwatchCyclesPerUnit(Stopwatch::Units units)
{
    switch (units)
    {
        case UnitsCycles:
            return 1.0f;

        case UnitsNanoseconds:
            return mNanosecondsToStopwatchCyclesCoefficient;

        case UnitsMicroseconds:
            return mMicrosecondsToStopwatchCyclesCoefficient;

        case UnitsMilliseconds:
            return mMillisecondsToStopwatchCyclesCoefficient;

        case UnitsSeconds:
            return mSecondsToStopwatchCyclesCoefficient;

        case UnitsMinutes:
            return mMinutesToStopwatchCyclesCoefficient;

        default:
            return 1.0f;
    }
}

// 0x833DFD70
/**
  \brief CPU cycles per unit.
  \param units  The units.
  \return       The cycles per unit (1 for CPU cycles and user defined units).
*/
float Stopwatch::GetCPUCyclesPerUnit(Stopwatch::Units units)
{
    switch (units)
    {
        case UnitsCPUCycles:
            return 1.0f;

        case UnitsNanoseconds:
            return mNanosecondsToCPUCyclesCoefficient;

        case UnitsMicroseconds:
            return mMicrosecondsToCPUCyclesCoefficient;

        case UnitsMilliseconds:
            return mMillisecondsToCPUCyclesCoefficient;

        case UnitsSeconds:
            return mSecondsToCPUCyclesCoefficient;

        case UnitsMinutes:
            return mMinutesToCPUCyclesCoefficient;

        default:
            return 1.0f;
    }
}

// 0x833DFDF8
/**
  \brief Stopwatch cycles per second.
*/
unsigned __int64 Stopwatch::GetStopwatchFrequency()
{
    return mStopwatchFrequency;
}

// 0x833DFE08
/**
  \brief CPU cycles per second.
*/
unsigned __int64 Stopwatch::GetCPUFrequency()
{
    return mCPUFrequency;
}

// 0x833E0000
/**
  \brief Sets the time limit: the stopwatch's time is up \a Limit units from now.
  \param Limit             The limit in the stopwatch's units.
  \param StartImmediately  Whether the stopwatch starts now.
*/
void LimitStopwatch::SetTimeLimit(unsigned int Limit, bool StartImmediately)
{
    mEndTime = GetStopwatchCycle() + (__int64)((float)Limit / mStopwatchCyclesToUnitsCoefficient);

    if (StartImmediately)
        Start();
}

// 0x833DFE18
/**
  \brief Whether the time limit has passed.
*/
bool LimitStopwatch::IsTimeUp() const
{
    return (__int64)(mEndTime - GetStopwatchCycle()) < 0;
}

// 0x833DFE68
/**
  \brief The time left until the limit (negative once it has passed).
  \return  The time in the stopwatch's units.
*/
__int64 LimitStopwatch::GetTimeRemaining() const
{
    return (__int64)((float)(__int64)(mEndTime - GetStopwatchCycle()) * mStopwatchCyclesToUnitsCoefficient);
}

// 0x833DFEC8
/**
  \brief The time left until the limit divided by the end time (0 without a limit). Note that
         the end time is a counter reading, not the limit's length.
*/
float LimitStopwatch::GetTimeRemainingFloat() const
{
    const __int64 timeRemaining = GetTimeRemaining();

    if (mEndTime != 0)
        return (float)timeRemaining / (float)mEndTime;
    return 0.0f;
}

} // namespace timer
} // namespace core
} // namespace rw
