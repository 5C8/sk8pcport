// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 math helpers: SNDI_findprime (the first prime from a product on, for delay line lengths) and the integer
/// square root it uses, SNDI_cheapsqrt.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name is the Skate 2 rwaudiocore file list's (Skate 2 dropped both functions); the bulk unit's ALPHA
/// emission order puts SNDI_cheapsqrt between SNDI_cos and SNDI_findprime, which fits the end of sndi_cos.cpp as
/// well as the start of this file. It is here because SNDI_findprime is its only caller (UNPROVEN, strip82).
/// Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/// Smallest value SNDI_findprime returns.
#define SND_FINDPRIME_MIN 3

/**
  \brief Integer square root by counting up: the largest root whose square does not exceed value.
  \param value  Number to take the root of (0 or more).
  \return       floor(sqrt(value)).
*/
// 0x8312C7C8
int SNDI_cheapsqrt(int value)
{
    // A done flag and result, not early returns: those let the compiler peel and rotate the loop, which the binary
    // does not (_tests/strip79_v1..v3.py).
    int root = 0;
    int done = 0;
    int result = 0;
    while (!done)
    {
        if (root * root == value)
        {
            result = root;
            done = 1;
        }
        else if (root * root > value)
        {
            result = root - 1;
            done = 1;
        }
        else
        {
            root++;
        }
    }
    return result;
}

/**
  \brief The first prime from time * rate / 1000 on (a length in samples; at least 3), found by trial division up
         to the candidate's square root + 1.
  \param time  A time in milliseconds.
  \param rate  A rate per second.
  \return      The prime.
*/
// 0x8312C7F8
int SNDI_findprime(int time, int rate)
{
    int candidate = time * rate / 1000;
    if (candidate < SND_FINDPRIME_MIN)
    {
        candidate = SND_FINDPRIME_MIN;
    }

    for (;;)
    {
        int limit = SNDI_cheapsqrt(candidate) + 1;
        for (int divisor = 2; divisor <= limit; divisor++)
        {
            if (candidate % divisor == 0)
            {
                candidate++;
                break;
            }
            if (divisor == limit)
            {
                return candidate;
            }
        }
    }
}
