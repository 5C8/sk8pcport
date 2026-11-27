// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH random numbers: EA's add-with-carry generator, and per-handle queues of recent results that iSPCH_Rand
/// avoids repeating.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; names and
/// source order from the Skate 2 PDB and the Skate It DWARF, spch 3.21.00).

#include "Spchlib.h"

/// Entries of the queue of recent random numbers (reconstructed name).
#define SPCH_RAND_QUEUE_SIZE 32

/// A recent random number and the handle it was drawn for.
struct RandHandle
{
    unsigned short rand;
    unsigned short handle;
};

/// The generator's state: six words, each added into the one before it with carry; the last counts calls.
unsigned int seedX[6] = { 0xF22D0E56, 0x883126E9, 0xC624DD2F, 0x0702C49C, 0x9E353F7D, 0x6FDF3B64 };

/// The recent random numbers (a ring, newest at gRandArrayIndex).
RandHandle gRandArray[SPCH_RAND_QUEUE_SIZE];
int gRandArrayIndex;

/**
  \brief The next random number of the generator.
*/
// 0x831B7AB8
unsigned int iSPCH_EACrandom()
{
    unsigned int sum;
    unsigned int carry;

    sum = seedX[5] + seedX[4];
    carry = (sum < seedX[5] || sum < seedX[4]);
    seedX[4] = sum;

    sum = seedX[3] + carry + seedX[4];
    carry = sum < seedX[3];
    seedX[3] = sum;

    sum = seedX[2] + carry + seedX[3];
    carry = sum < seedX[2];
    seedX[2] = sum;

    sum = seedX[1] + carry + seedX[2];
    carry = sum < seedX[1];
    seedX[1] = sum;

    seedX[0] = seedX[0] + carry + seedX[1];

    // Count the call in the last word, carrying the overflow up.
    seedX[5]++;

    if (seedX[5] == 0)
    {
        seedX[4]++;

        if (seedX[4] == 0)
        {
            seedX[3]++;

            if (seedX[3] == 0)
            {
                seedX[2]++;

                if (seedX[2] == 0)
                {
                    seedX[1]++;

                    if (seedX[1] == 0)
                    {
                        seedX[0]++;
                    }
                }
            }
        }
    }

    return seedX[0];
}

/**
  \brief Seeds the generator: each word is the one before it plus a constant, so that seed 0 gives the
         initial values.
*/
// 0x831B7BB0
static void iSPCH_EACseedrandom(unsigned int seed)
{
    seedX[0] = seed + 0xF22D0E56;
    seedX[1] = seedX[0] + 0x96041893;
    seedX[2] = seedX[1] + 0x3DF3B646;
    seedX[3] = seedX[2] + 0x40DDE76D;
    seedX[4] = seedX[3] + 0x97327AE1;
    seedX[5] = seedX[4] + 0xD1A9FBE7;
}

/**
  \brief How recently a random number was drawn for a handle.
  \param randNum     The number.
  \param depth       How many of the handle's recent numbers to search (at most the queue size).
  \param randHandle  The handle.
  \return            Its position among the handle's numbers (0 = the newest), or -1 if it is not among them.
*/
// 0x831B7C08
static int iSPCH_FindRandInQueue(unsigned short randNum, int depth, unsigned short randHandle)
{
    int position = -1;
    int handleCount;
    int searched;
    int done;
    int index;

    if (depth > SPCH_RAND_QUEUE_SIZE)
    {
        depth = SPCH_RAND_QUEUE_SIZE;
    }

    handleCount = 0;
    searched = 0;
    done = 0;
    index = gRandArrayIndex;

    do
    {
        if (handleCount >= depth)
        {
            done = 1;
        }
        else if (gRandArray[index].handle == randHandle)
        {
            handleCount++;

            if (gRandArray[index].rand == randNum)
            {
                position = handleCount - 1;
                done = 1;
            }
        }

        // Walk the ring from the newest entry back.
        index--;

        if (index < 0)
        {
            index += SPCH_RAND_QUEUE_SIZE;
        }

        searched++;
    } while (searched <= SPCH_RAND_QUEUE_SIZE && !done);

    return position;
}

/**
  \brief Records a random number drawn for a handle as the newest of the queue.
*/
// 0x831B7CC0
static void iSPCH_AddRandToQueue(unsigned short randNum, unsigned short randHandle)
{
    gRandArrayIndex++;

    if (gRandArrayIndex >= SPCH_RAND_QUEUE_SIZE)
    {
        gRandArrayIndex = 0;
    }

    gRandArray[gRandArrayIndex].rand = randNum;
    gRandArray[gRandArrayIndex].handle = randHandle;
}

/**
  \brief Empties the queue and seeds the generator from the game's seed (then draws up to 32 numbers).
*/
// 0x831B7E80
void iSPCH_InitRandom(unsigned int gameSeed)
{
    int index;
    int seed;
    int numDraws;
    int draw;

    for (index = 0; index < SPCH_RAND_QUEUE_SIZE; index++)
    {
        gRandArray[index].rand = 0xFFFF;
        gRandArray[index].handle = 0xFFFF;
    }

    gRandArrayIndex = 0;

    seed = (gameSeed << 16) + gameSeed;
    iSPCH_EACseedrandom(seed);

    numDraws = SPCH_RAND_QUEUE_SIZE - seed % SPCH_RAND_QUEUE_SIZE;

    // The draws go through iSPCH_Rand without a handle, inlined down to the generator call (the binary emits
    // iSPCH_Rand before this function, as only a call to a later function makes the compiler do; the max passed
    // is not recoverable, its result being discarded).
    for (draw = 0; draw < numDraws; draw++)
    {
        iSPCH_Rand(100, -1);
    }
}

/**
  \brief A random number below max. With a handle, numbers drawn recently for it are avoided: up to 32 draws
         are made until one is not among the handle's last max / 2 (at most 10) numbers; the one found, else the
         least recent of the draws, is queued.
  \param randHandle  The handle, or -1 for a plain random number.
  \return            The last number drawn.
*/
// 0x831B7D00
unsigned short iSPCH_Rand(int max, int randHandle)
{
    int numTries = 0;
    int notInQueue = 0;
    int bestPosition = -1;
    int depth = max / 2;
    unsigned short randNum;
    unsigned short bestRand;

    if (depth > 10)
    {
        depth = 10;
    }

    bestRand = (unsigned short)(((iSPCH_EACrandom() >> 16) * max) >> 16);
    randNum = bestRand;

    if (randHandle == -1)
    {
        return randNum;
    }

    for (;;)
    {
        int position = iSPCH_FindRandInQueue(randNum, depth, (unsigned short)randHandle);

        if (position == -1)
        {
            notInQueue = 1;
            bestRand = randNum;
        }
        else if (position > bestPosition)
        {
            bestPosition = position;
            bestRand = randNum;
        }

        numTries++;

        if (numTries >= SPCH_RAND_QUEUE_SIZE || notInQueue)
        {
            break;
        }

        randNum = (unsigned short)(((iSPCH_EACrandom() >> 16) * max) >> 16);
    }

    // The queued number is the best draw, but the last draw is returned (as the binary does; they differ only
    // when all 32 draws were recent).
    iSPCH_AddRandToQueue(bestRand, (unsigned short)randHandle);
    return randNum;
}
