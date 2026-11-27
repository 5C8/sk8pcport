// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc::MemCopy for Xenon: copies count bytes between non-overlapping buffers, 16 per step when both are word aligned.
#include "eabase/eabase.h"
#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"
namespace rw { namespace core { namespace stdc {
// 0x833F5148
void MemCopy(void *destPtr, const void *sourcePtr, unsigned int count)
{
    // The copy runs forwards, so an overlapping source could be overwritten before it is read
    // (MemMove handles overlap).
    EA_ASSERT((((uint8_t *) (sourcePtr) + count) <= (uint8_t *) (destPtr)) || (((uint8_t *) (destPtr) + count) <= (uint8_t *) (sourcePtr)));

    const uint8_t *source = (const uint8_t *)sourcePtr;
    uint8_t *dest = (uint8_t *)destPtr;

    if (count < 64)
    {
        // Short copies are not worth aligning.
        while (count != 0)
        {
            *dest++ = *source++;
            --count;
        }
    }
    else
    {
        // Copy single bytes until the source is word aligned.
        while ((((intptr_t)source & 3) != 0) && (count != 0))
        {
            *dest++ = *source++;
            --count;
        }

        // When the destination is then word aligned too, move 16 bytes per step as four words.
        if ((((intptr_t)dest & 3) == 0) && (count >= 16))
        {
            do
            {
                count -= 16;
                ((uint32_t *)dest)[0] = ((const uint32_t *)source)[0];
                ((uint32_t *)dest)[1] = ((const uint32_t *)source)[1];
                ((uint32_t *)dest)[2] = ((const uint32_t *)source)[2];
                ((uint32_t *)dest)[3] = ((const uint32_t *)source)[3];
                source += 16;
                dest += 16;
            }
            while (count >= 16);
        }

        // The rest, or everything when the destination stayed unaligned, byte by byte.
        while (count != 0)
        {
            *dest++ = *source++;
            --count;
        }
    }
}

} } } // namespace rw::core::stdc
