// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path's random numbers (random control nodes): EA's EAC add-with-carry generator over six words.

#include "pathi.h"

/// The generator state; these initial values are the state for seed 0 (PATHI_EACseedrandom adds the
/// seed to each).
unsigned int seedPATH[6] = { 0xf22d0e56u, 0x883126e9u, 0xc624dd2fu, 0x702c49cu, 0x9e353f7du, 0x6fdf3b64u };

/**
  \brief Steps the generator: each word from the fifth down adds the word after it and the carry out
         of that sum; the last word counts up, and when it wraps the increment carries into the others.
  \return  The new first word.
*/
// 0x8374EDA0
unsigned int PATHI_random()
{
    unsigned int sum = seedPATH[4] + seedPATH[5];
    unsigned int carry = (sum < seedPATH[5] || sum < seedPATH[4]) ? 1 : 0;
    seedPATH[4] = sum;
    ++seedPATH[5];

    unsigned int previous = seedPATH[3];
    seedPATH[3] = previous + sum + carry;
    carry = seedPATH[3] < previous;

    previous = seedPATH[2];
    seedPATH[2] = previous + seedPATH[3] + carry;
    carry = seedPATH[2] < previous;

    previous = seedPATH[1];
    seedPATH[1] = previous + seedPATH[2] + carry;
    carry = seedPATH[1] < previous;

    seedPATH[0] = seedPATH[0] + seedPATH[1] + carry;

    // The counter wrapped: carry its increment up through the words.
    if (seedPATH[5] == 0 && ++seedPATH[4] == 0 && ++seedPATH[3] == 0 && ++seedPATH[2] == 0 && ++seedPATH[1] == 0)
        ++seedPATH[0];

    return seedPATH[0];
}

/**
  \brief Seeds the generator: each word is its seed-0 value plus the seed.
  \param seed  The seed.
*/
// 0x8374EE98
static void PATHI_EACseedrandom(unsigned int seed)
{
    seedPATH[0] = seed + 0xF22D0E56;
    seedPATH[1] = seed + 0x883126E9;
    seedPATH[2] = seed + 0xC624DD2F;
    seedPATH[3] = seed + 0x0702C49C;
    seedPATH[4] = seed + 0x9E353F7D;
    seedPATH[5] = seed + 0x6FDF3B64;
}

/**
  \brief Seeds Path's random numbers from the game, then draws up to 32 numbers (as the seed picks) so
         that nearby seeds part quickly.
  \param gameSeed  The seed.
*/
// 0x8374EEF0
void PATH_seedrandom(unsigned int gameSeed)
{
    PATHI_EACseedrandom(gameSeed);

    int skip = 32 - (int)(gameSeed / 5) % 32;
    for (int count = 0; count < skip; ++count)
        PATHI_random();
}
