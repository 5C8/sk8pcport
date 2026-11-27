// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The math library's pseudo-random number generator: a 192-bit add-with-carry generator over a
/// six-word seed array, as the static generator (Random, SeedRandom) and as RandomNumberGenerator
/// instances with their own seed array.
///
/// Written as the reference (RenderWare math src/random.cpp); this version has no
/// GaussianTransform, PoissonTransform or RandomNumberGenerator::RandomFloat (nor their
/// constants), as its PDB lines show.

#include "rw/math/random.h"

#include "rw/math/random.h"

namespace rw {
namespace math {

static unsigned int sSeedArray[6] =
{
    0xf22d0e56,
    0x883126e9,
    0xc624dd2f,
    0x0702c49c,
    0x9e353f7d,
    0x6fdf3b64
};

// Add with carry. SUM is replaced with A + B + C, C is replaced with 1 if there was a carry, 0 if
// there wasn't. A carry occurred if the sum is less than one of the inputs. This is addition, so
// carry can never be more than one.
#define ADC(SUM, A, B, C)                                                                   \
    {                                                                                       \
        (SUM) = (A) + (B) + (C);                                                            \
        (C) = static_cast<unsigned int>(((SUM) < (A)) || (((SUM) == (A)) && ((C) != 0)) );  \
    }

// Special case ADC macro that doesn't take a carry flag.
#define ADC_INITIAL(SUM, A, B, C)                                                           \
    {                                                                                       \
        (SUM) = (A) + (B);                                                                  \
        (C) = static_cast<unsigned int>((SUM) < (A));                                       \
    }

/**
  \brief Advances a seed array and returns the next pseudo-random number: each word, from the last
         to the first, gets the one after it added with carry, then the whole array is incremented
         as a 192-bit number.
  \param seedArray  The six-word state.
  \return           The new first word.
*/
// 0x833ECEF8
unsigned int RandomImpl(unsigned int seedArray[6])
{
    unsigned int ax;
    unsigned int c = 0;

    ADC_INITIAL(ax, seedArray[5], seedArray[4], c);
    seedArray[4] = ax;

    ADC(ax, seedArray[4], seedArray[3], c);
    seedArray[3] = ax;

    ADC(ax, seedArray[3], seedArray[2], c);
    seedArray[2] = ax;

    ADC(ax, seedArray[2], seedArray[1], c);
    seedArray[1] = ax;

    ADC(ax, seedArray[1], seedArray[0], c);
    seedArray[0] = ax;

    // Increment seed array, bubbling up the carries.
    if (++seedArray[5] == 0)
    {
        if (++seedArray[4] == 0)
        {
            if (++seedArray[3] == 0)
            {
                if (++seedArray[2] == 0)
                {
                    if (++seedArray[1] == 0)
                    {
                        ++seedArray[0];
                        ++ax;
                    }
                }
            }
        }
    }

    return (ax);
}

/**
  \brief Seeds a seed array: s added to each word of the initial state.
*/
// 0x833ED020
void SeedRandomImpl(unsigned int *seedArray, unsigned int s)
{
    seedArray[0] = s + 0xf22d0e56;
    seedArray[1] = s + 0x883126e9;
    seedArray[2] = s + 0xc624dd2f;
    seedArray[3] = s + 0x0702c49c;
    seedArray[4] = s + 0x9e353f7d;
    seedArray[5] = s + 0x6fdf3b64;
}

/**
  \brief Generate a pseudo-random 32 bit unsigned integer (the static generator).
*/
// 0x833ED070
unsigned int Random()
{
    return RandomImpl(sSeedArray);
}

/**
  \brief Seed the static random number generator.
*/
// 0x833ED080
void SeedRandom(unsigned int s)
{
    SeedRandomImpl(sSeedArray, s);
}

/**
  \brief A generator in the state of the static one before seeding (seed 0).
*/
// 0x833ED0D8
RandomNumberGenerator::RandomNumberGenerator()
{
    SeedRandomImpl(mSeedArray, 0);
}

/**
  \brief Generate a pseudo-random 32 bit unsigned integer.
*/
// 0x833ED128
unsigned int RandomNumberGenerator::Random()
{
    return RandomImpl(mSeedArray);
}

/**
  \brief Seed the random number generator.
*/
// 0x833ED130
void RandomNumberGenerator::Seed(unsigned int s)
{
    SeedRandomImpl(mSeedArray, s);
}

} // namespace math
} // namespace rw
