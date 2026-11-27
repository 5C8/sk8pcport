// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 random numbers: a 192-bit additive generator (six 32-bit words, each added into the one before it
/// with carry, plus a 192-bit counter).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// iSNDrandom is in the Skate 2 and Skate It srandom.cpp (local ax from Skate It); SNDI_randomseed and the seed
/// tables were placed here by name (UNPROVEN). The initial words are the binary's.

#include "snd/sndo.h"
#include "sndcmn.h"

/// The generator's initial state, which SNDI_randomseed offsets by the seed.
unsigned int SNDIrandseedorig[6] = {0xF22D0E56, 0x883126E9, 0xC624DD2F, 0x0702C49C, 0x9E353F7D, 0x6FDF3B64};

/// The generator's state: SNDIrandseed[0] is the most significant word, SNDIrandseed[5] the counter word.
unsigned int SNDIrandseed[6];

/**
  \brief Seeds the random generator: every word of the initial state plus the seed.
  \param seed  The seed.
*/
// 0x8312D298
void SNDI_randomseed(unsigned int seed)
{
    for (int word = 0; word < 6; ++word)
    {
        SNDIrandseed[word] = SNDIrandseedorig[word] + seed;
    }
}

/**
  \brief The next random number: adds each word of the state into the one before it (with carry), then
         increments the 192-bit state.
  \return  The new most significant word.
*/
// 0x8312D2F8
unsigned int iSNDrandom()
{
    unsigned int ax = SNDIrandseed[4] + SNDIrandseed[5];
    unsigned int carry = (ax < SNDIrandseed[5] || ax < SNDIrandseed[4]) ? 1 : 0;
    SNDIrandseed[4] = ax;
    ax = SNDIrandseed[3] + ax + carry;
    carry = ax < SNDIrandseed[3] ? 1 : 0;
    SNDIrandseed[3] = ax;
    ax = SNDIrandseed[2] + ax + carry;
    carry = ax < SNDIrandseed[2] ? 1 : 0;
    SNDIrandseed[2] = ax;
    ax = SNDIrandseed[1] + ax + carry;
    carry = ax < SNDIrandseed[1] ? 1 : 0;
    SNDIrandseed[1] = ax;
    ax = SNDIrandseed[0] + ax + carry;
    SNDIrandseed[0] = ax;

    // Increment the whole state by one, the carry running up from the counter word.
    if (++SNDIrandseed[5] == 0)
    {
        if (++SNDIrandseed[4] == 0)
        {
            if (++SNDIrandseed[3] == 0)
            {
                if (++SNDIrandseed[2] == 0)
                {
                    if (++SNDIrandseed[1] == 0)
                    {
                        ++SNDIrandseed[0];
                    }
                }
            }
        }
    }
    return SNDIrandseed[0];
}
