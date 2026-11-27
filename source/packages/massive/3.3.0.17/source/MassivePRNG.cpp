// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 random tokens: the Mersenne Twister MT19937 (mt19937ar.c by Takuji Nishimura and Makoto
/// Matsumoto, 2002/1/26, with unsigned int for unsigned long) seeded from the formatted server time.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions; the generator functions keep mt19937ar.c's names, which the binary's
/// symbols show).
///
/// mt19937ar.c: Copyright (C) 1997 - 2002, Makoto Matsumoto and Takuji Nishimura, All rights reserved.
/// Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
/// following conditions are met: 1. Redistributions of source code must retain the above copyright notice, this list
/// of conditions and the following disclaimer. 2. Redistributions in binary form must reproduce the above copyright
/// notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided
/// with the distribution. 3. The names of its contributors may not be used to endorse or promote products derived from
/// this software without specific prior written permission. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
/// CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
/// MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
/// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
/// (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
/// BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
/// TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
/// POSSIBILITY OF SUCH DAMAGE.

#include <stdio.h>
#include <string.h>

#include "massiveclientcore.h"
#include "MassiveSystem.h"
#include "MassivePlatform.h"

// Period parameters
#define N 624
#define M 397
#define MATRIX_A 0x9908b0dfU    // constant vector a
#define UPPER_MASK 0x80000000U  // most significant w-r bits
#define LOWER_MASK 0x7fffffffU  // least significant r bits

enum
{
    kTokenSize = 33,            // 32 hex digits and the terminator
    kServerTimeSize = 128,
    kSeedKeyLength = 32         // words of the seed key (the server time string's bytes)
};

static unsigned int mt[N];  // the array for the state vector
static int mti = N + 1;     // mti == N + 1 means mt[N] is not initialized

/**
  \brief Initializes the state vector with a seed.
  \param s  The seed.
*/
// 0x834B9B40
void init_genrand(unsigned int s)
{
    mt[0] = s & 0xffffffffU;
    for (mti = 1; mti < N; mti++)
    {
        // See Knuth TAOCP Vol2. 3rd Ed. P.106 for the multiplier.
        mt[mti] = (1812433253U * (mt[mti - 1] ^ (mt[mti - 1] >> 30)) + mti);
        mt[mti] &= 0xffffffffU;
    }
}

/**
  \brief Initializes the state vector from a key array.
  \param init_key    The key.
  \param key_length  Its length in words.
*/
// 0x834B9B98
void init_by_array(unsigned int init_key[], int key_length)
{
    int i, j, k;
    init_genrand(19650218U);
    i = 1;
    j = 0;
    k = (N > key_length ? N : key_length);
    for (; k; k--)
    {
        mt[i] = (mt[i] ^ ((mt[i - 1] ^ (mt[i - 1] >> 30)) * 1664525U)) + init_key[j] + j;     // non linear
        mt[i] &= 0xffffffffU;
        i++;
        j++;
        if (i >= N)
        {
            mt[0] = mt[N - 1];
            i = 1;
        }
        if (j >= key_length)
        {
            j = 0;
        }
    }
    for (k = N - 1; k; k--)
    {
        mt[i] = (mt[i] ^ ((mt[i - 1] ^ (mt[i - 1] >> 30)) * 1566083941U)) - i;     // non linear
        mt[i] &= 0xffffffffU;
        i++;
        if (i >= N)
        {
            mt[0] = mt[N - 1];
            i = 1;
        }
    }

    mt[0] = 0x80000000U;    // MSB is 1, assuring a non-zero initial array
}

/**
  \brief Generates a random number on the [0, 0xffffffff] interval, regenerating the state vector every N calls
         (seeded with 5489 if it was never initialized).
  \return The number.
*/
// 0x834B9CB8
unsigned int genrand_int32()
{
    unsigned int y;
    static unsigned int mag01[2] = { 0x0U, MATRIX_A };   // mag01[x] = x * MATRIX_A for x = 0, 1

    if (mti >= N)
    {
        // Generate N words at one time.
        int kk;

        if (mti == N + 1)
        {
            init_genrand(5489U);
        }

        for (kk = 0; kk < N - M; kk++)
        {
            y = (mt[kk] & UPPER_MASK) | (mt[kk + 1] & LOWER_MASK);
            mt[kk] = mt[kk + M] ^ (y >> 1) ^ mag01[y & 0x1U];
        }
        for (; kk < N - 1; kk++)
        {
            y = (mt[kk] & UPPER_MASK) | (mt[kk + 1] & LOWER_MASK);
            mt[kk] = mt[kk + (M - N)] ^ (y >> 1) ^ mag01[y & 0x1U];
        }
        y = (mt[N - 1] & UPPER_MASK) | (mt[0] & LOWER_MASK);
        mt[N - 1] = mt[M - 1] ^ (y >> 1) ^ mag01[y & 0x1U];

        mti = 0;
    }

    y = mt[mti++];

    // Tempering
    y ^= (y >> 11);
    y ^= (y << 7) & 0x9d2c5680U;
    y ^= (y << 15) & 0xefc60000U;
    y ^= (y >> 18);

    return y;
}

/**
  \brief Generates a random number on the [0, 0x7fffffff] interval.
  \return The number.
*/
// 0x834B9E08
int genrand_int31()
{
    return (int)(genrand_int32() >> 1);
}

/**
  \brief Generates a random number on the [0, 1] real interval.
  \return The number.
*/
// 0x834B9E30
double genrand_real1()
{
    return genrand_int32() * (1.0 / 4294967295.0);  // divided by 2^32 - 1
}

/**
  \brief Generates a random number on the [0, 1) real interval.
  \return The number.
*/
// 0x834B9E70
double genrand_real2()
{
    return genrand_int32() * (1.0 / 4294967296.0);  // divided by 2^32
}

/**
  \brief Generates a random number on the (0, 1) real interval.
  \return The number.
*/
// 0x834B9EB0
double genrand_real3()
{
    return (((double)genrand_int32()) + 0.5) * (1.0 / 4294967296.0);  // divided by 2^32
}

/**
  \brief Generates a random number on the [0, 1) real interval with 53-bit resolution.
  \return The number.
*/
// 0x834B9EF8
double genrand_res53()
{
    unsigned int a = genrand_int32() >> 5, b = genrand_int32() >> 6;
    return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);
}

/**
  \brief Makes a random 128-bit token: seeds the generator with the bytes of the formatted server time of the
         client clock and writes four outputs as hex.
  \param szToken  Receives the token (kTokenSize bytes).
  \return         szToken.
*/
// 0x834B9F68
char *MassivePRNG(char *szToken)
{
    char szHex[kTokenSize];
    char szServerTime[kServerTimeSize];
    unsigned int seedKey[kSeedKeyLength];

    unsigned __int64 uTime = MassiveAdClient3::CMassiveClientCore::Instance()->GetTime();
    MassiveAdClient3::CMassiveSystem *pSystem = MassiveAdClient3::CMassiveSystem::Instance();
    pSystem->GetServerTimeFormatted(uTime, szServerTime, kServerTimeSize);

    memcpy(seedKey, szServerTime, strlen(szServerTime));
    init_by_array(seedKey, (int)strlen(szServerTime) / 4);

    unsigned int uRandom0 = genrand_int32();
    unsigned int uRandom1 = genrand_int32();
    unsigned int uRandom2 = genrand_int32();
    unsigned int uRandom3 = genrand_int32();
    _snprintf(szHex, kTokenSize, "%x%x%x%x", uRandom0, uRandom1, uRandom2, uRandom3);
    return strncpy(szToken, szHex, kTokenSize);
}
