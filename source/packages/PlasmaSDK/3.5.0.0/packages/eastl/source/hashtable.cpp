// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): the hashtable's out-of-line parts, the shared empty
/// bucket array and the prime-number bucket count policy (prime_rehash_policy).
///
/// The code is EASTL's hashtable.cpp; the prime table is the binary's (0x822BC9B8, 257 entries,
/// the same as the game's EASTL).

#include "eastl/algorithm.h"
#include "eastl/internal/hashtable.h"
#include "eastl/utility.h"

#include <math.h>
#include <stddef.h>

namespace plasma_eastl {

/// gpEmptyBucketArray
///
/// A shared representation of an empty hash table, so that a new empty hashtable allocates no
/// memory. It has two entries: the lone empty (NULL) bucket and the non-NULL trailing sentinel.
///
// 0x844914B4
void *gpEmptyBucketArray[2] = { NULL, (void *)~0 };

/// gPrimeNumberArray
///
/// The bucket counts: prime numbers about 8% apart (the set suggested by the C++ standard
/// proposal), ending with the largest 32-bit prime twice (the entry past kPrimeCount, so that the
/// searches below always find one).
///
// 0x822BC9B8
const unsigned int gPrimeNumberArray[] =
{
    2u, 3u, 5u, 7u, 11u, 13u, 17u, 19u, 23u, 29u,
    31u, 37u, 41u, 43u, 47u, 53u, 59u, 61u, 67u, 71u,
    73u, 79u, 83u, 89u, 97u, 103u, 109u, 113u, 127u, 137u,
    139u, 149u, 157u, 167u, 179u, 193u, 199u, 211u, 227u, 241u,
    257u, 277u, 293u, 313u, 337u, 359u, 383u, 409u, 439u, 467u,
    503u, 541u, 577u, 619u, 661u, 709u, 761u, 823u, 887u, 953u,
    1031u, 1109u, 1193u, 1289u, 1381u, 1493u, 1613u, 1741u, 1879u, 2029u,
    2179u, 2357u, 2549u, 2753u, 2971u, 3209u, 3469u, 3739u, 4027u, 4349u,
    4703u, 5087u, 5503u, 5953u, 6427u, 6949u, 7517u, 8123u, 8783u, 9497u,
    10273u, 11113u, 12011u, 12983u, 14033u, 15173u, 16411u, 17749u, 19183u, 20753u,
    22447u, 24281u, 26267u, 28411u, 30727u, 33223u, 35933u, 38873u, 42043u, 45481u,
    49201u, 53201u, 57557u, 62233u, 67307u, 72817u, 78779u, 85229u, 92203u, 99733u,
    107897u, 116731u, 126271u, 136607u, 147793u, 159871u, 172933u, 187091u, 202409u, 218971u,
    236897u, 256279u, 277261u, 299951u, 324503u, 351061u, 379787u, 410857u, 444487u, 480881u,
    520241u, 562841u, 608903u, 658753u, 712697u, 771049u, 834181u, 902483u, 976369u, 1056323u,
    1142821u, 1236397u, 1337629u, 1447153u, 1565659u, 1693859u, 1832561u, 1982627u, 2144977u, 2320627u,
    2510653u, 2716249u, 2938679u, 3179303u, 3439651u, 3721303u, 4026031u, 4355707u, 4712381u, 5098259u,
    5515729u, 5967347u, 6456007u, 6984629u, 7556579u, 8175383u, 8844859u, 9569143u, 10352717u, 11200489u,
    12117689u, 13109983u, 14183539u, 15345007u, 16601593u, 17961079u, 19431899u, 21023161u, 22744717u, 24607243u,
    26622317u, 28802401u, 31160981u, 33712729u, 36473443u, 39460231u, 42691603u, 46187573u, 49969847u, 54061849u,
    58488943u, 63278561u, 68460391u, 74066549u, 80131819u, 86693767u, 93793069u, 101473717u, 109783337u, 118773397u,
    128499677u, 139022417u, 150406843u, 162723577u, 176048909u, 190465427u, 206062531u, 222936881u, 241193053u, 260944219u,
    282312799u, 305431229u, 330442829u, 357502601u, 386778277u, 418451333u, 452718089u, 489790921u, 529899637u, 573292817u,
    620239453u, 671030513u, 725980837u, 785430967u, 849749479u, 919334987u, 994618837u, 1076067617u, 1164186217u, 1259520799u,
    1362662261u, 1474249943u, 1594975441u, 1725587117u, 1866894511u, 2019773507u, 2185171673u, 2364114217u, 2557710269u, 2767159799u,
    2993761039u, 3238918481u, 3504151727u, 3791104843u, 4101556399u, 4294967291u, 4294967291u
};

/// kPrimeCount
///
/// The number of prime numbers in gPrimeNumberArray (without the repeated last one).
///
const unsigned int kPrimeCount = (sizeof(gPrimeNumberArray) / sizeof(gPrimeNumberArray[0]) - 1);

/**
  \brief Returns the largest bucket count (prime) no greater than nBucketCountHint.
  \param nBucketCountHint  The bucket count asked for.
  \return                  The prime bucket count.
*/
// 0x832523B8
unsigned int prime_rehash_policy::GetPrevBucketCountOnly(unsigned int nBucketCountHint)
{
    const unsigned int nPrime = *(plasma_eastl::upper_bound(gPrimeNumberArray, gPrimeNumberArray + kPrimeCount, nBucketCountHint) - 1);
    return nPrime;
}

/**
  \brief Returns the largest bucket count (prime) no greater than nBucketCountHint and sets
         mnNextResize, the element count at which that many buckets need a rehash.
  \param nBucketCountHint  The bucket count asked for.
  \return                  The prime bucket count.
*/
// 0x83252418
unsigned int prime_rehash_policy::GetPrevBucketCount(unsigned int nBucketCountHint) const
{
    const unsigned int nPrime = *(plasma_eastl::upper_bound(gPrimeNumberArray, gPrimeNumberArray + kPrimeCount, nBucketCountHint) - 1);

    mnNextResize = (unsigned int)ceil(nPrime * mfMaxLoadFactor);
    return nPrime;
}

/**
  \brief Returns the smallest bucket count (prime) no smaller than nBucketCountHint and sets
         mnNextResize.
  \param nBucketCountHint  The bucket count asked for.
  \return                  The prime bucket count.
*/
// 0x832524C8
unsigned int prime_rehash_policy::GetNextBucketCount(unsigned int nBucketCountHint) const
{
    const unsigned int nPrime = *plasma_eastl::lower_bound(gPrimeNumberArray, gPrimeNumberArray + kPrimeCount, nBucketCountHint);

    mnNextResize = (unsigned int)ceil(nPrime * mfMaxLoadFactor);
    return nPrime;
}

/**
  \brief Returns the smallest bucket count (prime) p with p * mfMaxLoadFactor >= nElementCount
         and sets mnNextResize.
  \param nElementCount  The number of elements the table is to hold.
  \return               The prime bucket count.
*/
// 0x83252578
unsigned int prime_rehash_policy::GetBucketCount(unsigned int nElementCount) const
{
    const unsigned int nMinBucketCount = (unsigned int)(nElementCount / mfMaxLoadFactor);
    const unsigned int nPrime          = *plasma_eastl::lower_bound(gPrimeNumberArray, gPrimeNumberArray + kPrimeCount, nMinBucketCount);

    mnNextResize = (unsigned int)ceil(nPrime * mfMaxLoadFactor);
    return nPrime;
}

/**
  \brief Tells whether adding nElementAdd elements to a table of nBucketCount buckets and
         nElementCount elements needs a rehash, and to how many buckets: the smallest prime p with
         p * mfMaxLoadFactor > nElementCount + nElementAdd, grown by at least mfGrowthFactor.
         Sets mnNextResize.
  \param nBucketCount   The table's bucket count.
  \param nElementCount  The table's element count.
  \param nElementAdd    The number of elements about to be added.
  \return               (true, the new bucket count) when a rehash is needed, else (false, 0).
*/
// 0x83252678
plasma_eastl::pair<bool, unsigned int>
prime_rehash_policy::GetRehashRequired(unsigned int nBucketCount, unsigned int nElementCount, unsigned int nElementAdd) const
{
    if ((nElementCount + nElementAdd) > mnNextResize) // It is significant that this is > mnNextResize and not >=.
    {
        if (nBucketCount == 1) // A bucket count below 2 always rehashes (1 is the shared empty bucket array).
            nBucketCount = 0;

        float fMinBucketCount = (nElementCount + nElementAdd) / mfMaxLoadFactor;

        if (fMinBucketCount > (float)nBucketCount)
        {
            fMinBucketCount       = plasma_eastl::max_alt(fMinBucketCount, mfGrowthFactor * nBucketCount);
            const unsigned int nPrime = *plasma_eastl::lower_bound(gPrimeNumberArray, gPrimeNumberArray + kPrimeCount, (unsigned int)fMinBucketCount);
            mnNextResize          = (unsigned int)ceil(nPrime * mfMaxLoadFactor);

            return plasma_eastl::pair<bool, unsigned int>(true, nPrime);
        }
        else
        {
            mnNextResize = (unsigned int)ceil(nBucketCount * mfMaxLoadFactor);
            return plasma_eastl::pair<bool, unsigned int>(false, (unsigned int)0);
        }
    }

    return plasma_eastl::pair<bool, unsigned int>(false, (unsigned int)0);
}

} // namespace plasma_eastl
