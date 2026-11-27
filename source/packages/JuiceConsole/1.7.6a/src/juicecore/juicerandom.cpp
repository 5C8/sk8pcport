// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceRandom: the "simulation rand" generator of EA's sports AI code (six 16-bit words of
/// state, an add-with-carry step per number), used by the pad monkey.

#include "juicecore/juicerandom.h"

namespace Juice {

/**
  \brief Starts from the generator's fixed default seed.
*/
// 0x83716D60
JuiceRandom::JuiceRandom()
{
    mSimSeed[0] = 45029;
    mSimSeed[1] = 62759;
    mSimSeed[2] = 54005;
    mSimSeed[3] = 22199;
    mSimSeed[4] = 2765;
    mSimSeed[5] = 5688;
}

/**
  \brief Returns the generator, constructing it on first use.
*/
// 0x83716DC0
JuiceRandom *JuiceRandom::Instance()
{
    static JuiceRandom JR;

    return &JR;
}

/**
  \brief Seeds the generator: each state word is the seed plus one character of a fixed string.
  \param Seedboy  The seed.
*/
// 0x83716E28
void JuiceRandom::SetSeed(unsigned int Seedboy)
{
    char *data = "ArCaDe-CoInOp";
    int i;

    for (i = 0; i < 6; i++)
    {
        mSimSeed[i] = Seedboy + data[i];
    }
}

/**
  \brief Advances the generator and returns the next number.
  \return  A number from 0 to 0xFFFF.
*/
// 0x83716E90
unsigned int JuiceRandom::GetRandom()
{
    unsigned int c;
    unsigned int ax;
    unsigned int *curr;
    unsigned int i;

    i = 0;
    curr = &mSimSeed[5];

    // Do the first iteration outside the loop as it's different: each word becomes the sum of
    // itself and the word after it (16 bits, the carry going into the next word).
    ax = *curr;
    curr--;
    ax += *curr;
    c = ax >> 16;
    ax &= 0xffff;
    *curr = ax;
    curr--;

    do
    {
        ax += *curr + c;
        c = ax >> 16;
        ax &= 0xffff;
        *curr = ax;
        curr--;
        i++;
    }
    while (i < 4);

    // Then count the state up by one, as a single number with mSimSeed[5] lowest.
    curr = &mSimSeed[5];

    *curr = ((*curr) + 1) & 0xffff;
    if (!(*curr))
    {
        curr--;
        *curr = ((*curr) + 1) & 0xffff;
        if (!(*curr))
        {
            curr--;
            *curr = ((*curr) + 1) & 0xffff;
            if (!(*curr))
            {
                curr--;
                *curr = ((*curr) + 1) & 0xffff;
                if (!(*curr))
                {
                    curr--;
                    *curr = ((*curr) + 1) & 0xffff;
                    if (!(*curr))
                    {
                        curr--;
                        *curr = ((*curr) + 1) & 0xffff;
                        ax = (ax + 1) & 0xffff;
                    }
                }
            }
        }
    }

    ax &= 0x7fffffff; // Mask off the top bit

    return ax;
}

} // namespace Juice
