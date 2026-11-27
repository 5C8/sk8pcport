// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc::MemFill32: fills memory with a repeating 32-bit pattern, 64 bytes per step once aligned.

#include "eabase/eabase.h"
#include "rw/core/stdc/string.h"

namespace rw {
namespace core {
namespace stdc {

/**
  \brief Fills count bytes at dest with the 32-bit pattern val, stored most significant byte first.
  \param dest   Start of the memory to fill (any alignment).
  \param val    The pattern; the byte at dest is its top byte.
  \param count  Number of bytes to fill (need not be a multiple of 4).
*/
// 0x833ED2A0
void MemFill32(void *dest, unsigned int val, unsigned int count)
{
    // Store single bytes until the destination is word aligned, rotating the pattern so that the
    // next byte to store is always its top byte (the word stores then continue the pattern).
    while ((((intptr_t)dest & 3) != 0) && (count != 0))
    {
        *(uint8_t *)dest = (uint8_t)(val >> 24);
        dest = (uint8_t *)dest + 1;
        val = (val << 8) + (val >> 24);
        --count;
    }

    // One word store makes the destination 8-byte aligned for the doubleword loop.
    if ((count >= 4) && (((intptr_t)dest & 4) != 0))
    {
        *(uint32_t *)dest = val;
        count -= 4;
        dest = (uint8_t *)dest + 4;
    }

    if (count >= 64)
    {
        // The pattern twice over, for 8-byte stores.
        const uint64_t val64 = (uint64_t)val * 0x0000000100000001ULL;

        do
        {
            count -= 64;
            ((uint64_t *)dest)[0] = val64;
            ((uint64_t *)dest)[1] = val64;
            ((uint64_t *)dest)[2] = val64;
            ((uint64_t *)dest)[3] = val64;
            ((uint64_t *)dest)[4] = val64;
            ((uint64_t *)dest)[5] = val64;
            ((uint64_t *)dest)[6] = val64;
            ((uint64_t *)dest)[7] = val64;
            dest = (uint8_t *)dest + 64;
        }
        while (count >= 64);
    }

    if (count >= 16)
    {
        do
        {
            count -= 16;
            ((uint32_t *)dest)[0] = val;
            ((uint32_t *)dest)[1] = val;
            ((uint32_t *)dest)[2] = val;
            ((uint32_t *)dest)[3] = val;
            dest = (uint8_t *)dest + 16;
        }
        while (count >= 16);
    }

    if (count >= 4)
    {
        do
        {
            count -= 4;
            *(uint32_t *)dest = val;
            dest = (uint8_t *)dest + 4;
        }
        while (count >= 4);
    }

    // The last 0 to 3 bytes: the top bytes of the pattern, in order.
    while (count >= 1)
    {
        *(uint8_t *)dest = (uint8_t)(val >> 24);
        dest = (uint8_t *)dest + 1;
        val <<= 8;
        --count;
    }
}

} // namespace stdc
} // namespace core
} // namespace rw
