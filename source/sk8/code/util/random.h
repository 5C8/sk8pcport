// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Random, the game's pseudo-random number generator.

#ifndef UTIL_RANDOM_H
#define UTIL_RANDOM_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

/// Pseudo-random number generator: a seed, an index and SEED_SIZE words of add-with-carry state
/// (Reset and RandValue in Random.cpp); Rand and RandRange scale RandValue to floats. While msLocked
/// is set (Lock, Unlock) RandValue asserts: drawing numbers is not allowed then.
class Random
{
public:
    enum
    {
        SEED_SIZE = 6,
    };

private:
    unsigned int mSeed;
    unsigned int mIndex;
    unsigned int mValues[6];
    static bool msLocked;

public:
    // 0x827EC5B0
    Random()
    {
        Reset();
    }

    void SetSeed(int seed);

    // 0x82FC2000
    unsigned int GetSeed() const
    {
        return mSeed;
    }

    // 0x82A3A0D8
    unsigned int GetIndex() const
    {
        return mIndex;
    }

    // 0x829B1DB8
    // A value in [0, 1): RandValue scaled by 2^-32.
    float Rand()
    {
        return (float)RandValue() * (1.0f / 4294967296.0f);
    }

    // 0x829B1E08
    // A value in [min, max).
    float RandRange(float min, float max)
    {
        return (float)RandValue() * (max - min) * (1.0f / 4294967296.0f) + min;
    }

    unsigned int RandValue();

    // 0x829B1E80
    static void Lock()
    {
        Random::msLocked = true;
    }

    // 0x829B1E98
    static void Unlock()
    {
        Random::msLocked = false;
    }

private:
    void Reset();
};

} // namespace Sk8

#endif // UTIL_RANDOM_H
