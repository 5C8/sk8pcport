// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FiniteHistory: a ring buffer of the last N values added, each stamped with its simulation tick.

#ifndef UTIL_FINITEHISTORY_H
#define UTIL_FINITEHISTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

namespace Sk8 {

/// One entry of a FiniteHistory: a copy of the value and the simulation tick it was added on.
template <typename T>
class FiniteHistoryEntry
{
public:
    // 0x82D5B7B8: FiniteHistoryEntry<Sk8::Physics::GrindApproachReckoning>
    // 0x82F8D628: FiniteHistoryEntry<Sk8::Score::Scorable>
    FiniteHistoryEntry() : mTimeTick(0) { }

    // 0x82D57838: FiniteHistoryEntry<Sk8::Physics::GrindApproachReckoning>
    // 0x82F8AFB8: FiniteHistoryEntry<Sk8::Score::Scorable>
    void Reset() { mTimeTick = 0; }

    // 0x82D5B8A8: FiniteHistoryEntry<Sk8::Physics::GrindApproachReckoning>
    // 0x82F8B050: FiniteHistoryEntry<Sk8::Score::Scorable>
    void Set(const T &entry, unsigned int currentTick)
    {
        mEntry = entry;
        mTimeTick = currentTick;
    }

    unsigned int GetTimeTick() const;

    /// Ticks since the entry was set (0 if currentTick is older than the entry).
    // 0x82F8AF70: FiniteHistoryEntry<Sk8::Score::Scorable>
    unsigned int GetAge(unsigned int currentTick) const
    {
        return currentTick >= mTimeTick ? currentTick - mTimeTick : 0;
    }

    // 0x82F8AF90: FiniteHistoryEntry<Sk8::Score::Scorable>
    const T &GetEntry() const
    {
        return mEntry;
    }

    // 0x82D57688: FiniteHistoryEntry<Sk8::Physics::GrindApproachReckoning>
    T &GetEntry()
    {
        return mEntry;
    }

private:
    T mEntry;
    unsigned int mTimeTick;
};

/// The last N values added, oldest overwritten first. mNumValidEntries counts additions up to N, then
/// cycles through N..2N-1 so that mNumValidEntries % N stays the next slot and a count above N-1 means full.
template <typename T, int N>
class FiniteHistory
{
    enum { MaxEntries = N };

public:
    /**
      \brief Creates an empty history; every entry is default-constructed with tick 0.
    */
    // 0x82D60690: FiniteHistory<Sk8::Physics::GrindApproachReckoning,30>
    // 0x82F91228: FiniteHistory<Sk8::Score::Scorable,4>
    FiniteHistory()
    {
        mNumValidEntries = 0;
    }

    // RetrieveIMPL's asserts pass __LINE__ (162, 164, 172, 174 in the binary): the blank lines
    // below keep them there.






















    /**
      \brief Empties the history (the entries keep their old contents).
    */
    // 0x82D578A8: FiniteHistory<Sk8::Physics::GrindApproachReckoning,30>
    // 0x82F8AFC8: FiniteHistory<Sk8::Score::Scorable,4>
    void ResetEmpty()
    {
        mNumValidEntries = 0;
    }

    void ResetFull(const T &);

    /**
      \brief Number of entries held.
      \return  The number of additions so far, at most N.
    */
    // 0x82D57980: FiniteHistory<Sk8::Physics::GrindApproachReckoning,30>
    // 0x82F8AFD8: FiniteHistory<Sk8::Score::Scorable,4>
    int GetNumEntries() const
    {
        return mNumValidEntries > MaxEntries ? MaxEntries : mNumValidEntries;
    }

    int GetMaxEntries() const;

    /**
      \brief Whether all N entries hold values.
    */
    // 0x82D5B880: FiniteHistory<Sk8::Physics::GrindApproachReckoning,30>
    bool IsFull() const
    {
        return GetNumEntries() == MaxEntries;
    }

    /**
      \brief Adds a value, overwriting the oldest entry once the history is full.
      \param entry        The value to copy in.
      \param currentTick  The simulation tick to stamp it with.
    */
    // 0x82D60C60: FiniteHistory<Sk8::Physics::GrindApproachReckoning,30>
    // 0x82F8D758: FiniteHistory<Sk8::Score::Scorable,4>
    void Add(const T &entry, unsigned int currentTick)
    {
        mEntries[mNumValidEntries % MaxEntries].Set(entry, currentTick);
        mNumValidEntries = mNumValidEntries == 2 * MaxEntries - 1 ? MaxEntries : mNumValidEntries + 1;
    }

private:
    /**
      \brief The entry added age additions ago.
      \param age  0 for the youngest entry, up to GetNumEntries() - 1 for the oldest.
      \return     The entry.
    */
    // 0x82F8B190: FiniteHistory<Sk8::Score::Scorable,4>
    const FiniteHistoryEntry<T> &RetrieveIMPL(int age) const
    {
        XCORE_ASSERT(age > -1 && age < mNumValidEntries && mNumValidEntries > 0);
        const int index = (mNumValidEntries - age - 1) % MaxEntries;
        XCORE_ASSERT(index >= 0 && index < MaxEntries);
        return mEntries[index];
    }

    /// Non-const RetrieveIMPL.
    // 0x82D57D90: FiniteHistory<Sk8::Physics::GrindApproachReckoning,30>
    FiniteHistoryEntry<T> &RetrieveIMPL(int age)
    {
        XCORE_ASSERT(age > -1 && age < mNumValidEntries && mNumValidEntries > 0);
        const int index = (mNumValidEntries - age - 1) % MaxEntries;
        XCORE_ASSERT(index >= 0 && index < MaxEntries);
        return mEntries[index];
    }

public:
    // 0x82F8D7F0: FiniteHistory<Sk8::Score::Scorable,4>
    const FiniteHistoryEntry<T> &Retrieve(int age) const
    {
        return RetrieveIMPL(age);
    }

    // 0x82D5C168: FiniteHistory<Sk8::Physics::GrindApproachReckoning,30>
    FiniteHistoryEntry<T> &Retrieve(int age)
    {
        return RetrieveIMPL(age);
    }

    const FiniteHistoryEntry<T> &RetrieveOldest() const;

    // 0x82D60D40: FiniteHistory<Sk8::Physics::GrindApproachReckoning,30>
    FiniteHistoryEntry<T> &RetrieveOldest()
    {
        return RetrieveIMPL(GetNumEntries() - 1);
    }

    const FiniteHistoryEntry<T> &RetrieveYoungest() const;

    FiniteHistoryEntry<T> &RetrieveYoungest();

private:
    FiniteHistoryEntry<T> mEntries[N];
    int mNumValidEntries;
};

} // namespace Sk8

#endif // UTIL_FINITEHISTORY_H
