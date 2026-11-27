// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::math random number generator: the static generator (Random, SeedRandom), the implementation
/// it shares (RandomImpl, SeedRandomImpl; six-word seed array) and RandomNumberGenerator.

#ifndef RW_MATH_RANDOM_H
#define RW_MATH_RANDOM_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace math {

// The seed array is an array parameter in the original (mangled QAI, as in the reference random.cpp).
unsigned int RandomImpl(unsigned int seedArray[6]);

void SeedRandomImpl(unsigned int *seedArray, unsigned int s);

unsigned int Random();

void SeedRandom(unsigned int s);

/// Random number generator with its own six-word seed array (several instances can exist, unlike the
/// static Random/SeedRandom generator); Random runs RandomImpl on the array, Seed fills it from a seed.
class RandomNumberGenerator
{
    unsigned int mSeedArray[6];

public:
    RandomNumberGenerator();

    unsigned int Random();

    void Seed(unsigned int s);
};

} // namespace math
} // namespace rw

#endif // RW_MATH_RANDOM_H
