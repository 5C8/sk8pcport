// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Random: seeding, reset and the add-with-carry step of the game's pseudo-random number generator.

#include "random.h"

#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"

// The state a reset generator starts from; SetSeed adds the seed to each word.
static const unsigned int kInitSeed[6] = { 0xf22d0e56u, 0x883126e9u, 0xc624dd2fu, 0x702c49cu, 0x9e353f7du, 0x6fdf3b64u };
namespace Sk8 {

bool Random::msLocked;

/**
  \brief Seeds the generator: each state word becomes its initial value (kInitSeed) plus seed, and the
         index restarts at 0.
  \param seed  The new seed; GetSeed returns it.
*/
// 0x830A2698
void Random::SetSeed(int seed)
{
    mSeed = seed;
    mIndex = 0;
    for (int i = 0; i < SEED_SIZE; ++i)
    {
        mValues[i] = kInitSeed[i] + seed;
    }
}

/**
  \brief Puts the generator back in its initial state: seed and index 0, state words kInitSeed.
*/
// 0x830A2720
void Random::Reset()
{
    mIndex = 0;
    mSeed = 0;
    rw::core::stdc::MemCopy(mValues, kInitSeed, sizeof(mValues));
}

/**
  \brief Steps the generator and returns the next value. Asserts while the generator is locked.

  The state words form one big number, most significant word first (mValues[0]). Each word from
  mValues[4] up gets the new value of the word below it added, with the carry; then the whole number
  is incremented by one (mValues[5] up, carrying), and mValues[0] is the result.
  \return The new most significant state word.
*/
// 0x830A2750
unsigned int Random::RandValue()
{
#line 61
    XCORE_ASSERT(!msLocked);

    unsigned int low = mValues[5];
    unsigned int sum = mValues[4] + low;
    unsigned int carry = (sum < low || sum < mValues[4]) ? 1 : 0;
    mValues[4] = sum;

    // A carry out of a word is detected only by the sum wrapping below the word's old value, so the
    // carry is lost when the added word is 0xFFFFFFFF and the carry in is 1 (binary behavior, kept).
    unsigned int result;
    for (int i = 3; i >= 0; --i)
    {
        unsigned int word = mValues[i];
        result = word + sum + carry;
        carry = (result < word) ? 1 : 0;
        mValues[i] = result;
        sum = result;
    }

    mValues[5] = low + 1;
    if (mValues[5] == 0 && ++mValues[4] == 0 && ++mValues[3] == 0 && ++mValues[2] == 0 && ++mValues[1] == 0)
    {
        mValues[0] = ++result;
    }

    ++mIndex;
    return result;
}

} // namespace Sk8
