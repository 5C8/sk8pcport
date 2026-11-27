// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc memory functions: pattern fills of 1, 2, 3, 4, 16 or any number of bytes, clear,
/// overlap-safe move and byte compare.

#include "eabase/eabase.h"
#include "rw/core/stdc/string.h"

namespace rw {
namespace core {
namespace stdc {

/**
  \brief Fills memory with a 16-byte pattern, stored in its byte order from the first byte on.
  \param pD     Start of the memory to fill (any alignment).
  \param pS     The 16-byte pattern (any alignment).
  \param count  Number of bytes to fill.
*/
// 0x833ED3B0
static void MemFill128(void *pD, const void *pS, unsigned int count)
{
    uint32_t *dest = (uint32_t *)pD;
    uint32_t w0, w1, w2, w3; // the pattern as four big-endian words, w0 holding the next bytes to store
    uint32_t temp;
    unsigned int i;

    if (((uintptr_t)pS & 3) != 0)
    {
        const uint8_t *source = (const uint8_t *)pS;

        w0 = (((((source[0] << 8) + source[1]) << 8) + source[2]) << 8) + source[3];
        w1 = (((((source[4] << 8) + source[5]) << 8) + source[6]) << 8) + source[7];
        w2 = (((((source[8] << 8) + source[9]) << 8) + source[10]) << 8) + source[11];
        w3 = (((((source[12] << 8) + source[13]) << 8) + source[14]) << 8) + source[15];
    }
    else
    {
        const uint32_t *source = (const uint32_t *)pS;

        w0 = source[0];
        w1 = source[1];
        w2 = source[2];
        w3 = source[3];
    }

    if (((uintptr_t)dest & 0xF) != 0)
    {
        // Single bytes until the destination is word aligned, rotating the whole 128-bit pattern
        // left by a byte after each one.
        while ((((uintptr_t)dest & 3) != 0) && (count != 0))
        {
            *(uint8_t *)dest = (uint8_t)(w0 >> 24);
            dest = (uint32_t *)((uint8_t *)dest + 1);
            --count;
            temp = w0;
            w0 = (w0 << 8) + (w1 >> 24);
            w1 = (w1 << 8) + (w2 >> 24);
            w2 = (w2 << 8) + (w3 >> 24);
            w3 = (w3 << 8) + (temp >> 24);
        }

        // Long fills also store single words up to the next 16-byte boundary; the pattern then
        // continues with the word after the last one stored.
        if (count >= 256)
        {
            switch ((uintptr_t)dest & 0xC)
            {
            case 4:
                dest[0] = w0;
                dest[1] = w1;
                dest[2] = w2;
                count -= 12;
                dest += 3;
                temp = w3;
                w3 = w2;
                w2 = w1;
                w1 = w0;
                w0 = temp;
                break;

            case 8:
                dest[0] = w0;
                dest[1] = w1;
                count -= 8;
                dest += 2;
                temp = w0;
                w0 = w2;
                w2 = temp;
                temp = w1;
                w1 = w3;
                w3 = temp;
                break;

            case 12:
                dest[0] = w0;
                count -= 4;
                dest += 1;
                temp = w0;
                w0 = w1;
                w1 = w2;
                w2 = w3;
                w3 = temp;
                break;
            }
        }
    }

    while (count >= 16)
    {
        dest[0] = w0;
        dest[1] = w1;
        count -= 16;
        dest[2] = w2;
        dest[3] = w3;
        dest += 4;
    }

    if (count != 0)
    {
        // At most three whole words are left, so w3 never needs to move up.
        while (count >= 4)
        {
            count -= 4;
            *dest++ = w0;
            w0 = w1;
            w1 = w2;
            w2 = w3;
        }

        for (i = 0; (i < 4) && (count != 0); ++i)
        {
            *(uint8_t *)dest = (uint8_t)(w0 >> 24);
            dest = (uint32_t *)((uint8_t *)dest + 1);
            w0 <<= 8;
            --count;
        }
    }
}

/**
  \brief Fills memory with a 3-byte pattern, stored in its byte order from the first byte on.
  \param pD     Start of the memory to fill (any alignment).
  \param pS     The 3-byte pattern.
  \param count  Number of bytes to fill.
*/
// 0x833ED638
static void MemFill24(void *pD, const void *pS, unsigned int count)
{
    uint32_t *dest = (uint32_t *)pD;
    const uint8_t *source = (const uint8_t *)pS;
    const uint32_t b0 = source[0];
    const uint32_t b1 = source[1];
    const uint32_t b2 = source[2];
    uint32_t temp;

    // Twelve bytes (three words) hold the pattern four times: b0 b1 b2 b0, b1 b2 b0 b1, b2 b0 b1 b2.
    uint32_t w0 = (((((b0 << 8) + b1) << 8) + b2) << 8) + b0;
    uint32_t w1 = (((((b1 << 8) + b2) << 8) + b0) << 8) + b1;
    uint32_t w2 = (((((b2 << 8) + b0) << 8) + b1) << 8) + b2;

    // Single bytes until the destination is word aligned, rotating the 96-bit pattern left by a
    // byte after each one.
    while ((((uintptr_t)dest & 3) != 0) && (count != 0))
    {
        *(uint8_t *)dest = (uint8_t)(w0 >> 24);
        dest = (uint32_t *)((uint8_t *)dest + 1);
        --count;
        temp = w0;
        w0 = (w0 << 8) + (w1 >> 24);
        w1 = (w1 << 8) + (w2 >> 24);
        w2 = (w2 << 8) + (temp >> 24);
    }

    while (count >= 12)
    {
        dest[0] = w0;
        dest[1] = w1;
        count -= 12;
        dest[2] = w2;
        dest += 3;
    }

    // At most two whole words are left, so w2 never needs to move up.
    while (count >= 4)
    {
        count -= 4;
        *dest++ = w0;
        w0 = w1;
        w1 = w2;
    }

    while (count >= 1)
    {
        --count;
        *(uint8_t *)dest = (uint8_t)(w0 >> 24);
        dest = (uint32_t *)((uint8_t *)dest + 1);
        w0 <<= 8;
    }
}

/**
  \brief Fills memory with a pattern of any length, a word at a time when everything is word aligned.
  \param pD               Start of the memory to fill.
  \param pS               The pattern.
  \param destByteCount    Number of bytes to fill.
  \param sourceByteCount  Length of the pattern in bytes (0 never returns once there is anything to fill).
*/
// 0x833ED788
static void MemFillAny(void *pD, const void *pS, unsigned int destByteCount, unsigned int sourceByteCount)
{
    uint8_t *dest = (uint8_t *)pD;

    if (((sourceByteCount & 3) == 0) && (((uintptr_t)dest & 3) == 0) && (((uintptr_t)pS & 3) == 0))
    {
        unsigned int offset = 0;

        // Whole words of the pattern, restarting it at the end.
        while (destByteCount >= 4)
        {
            for (offset = 0; (offset < sourceByteCount) && (destByteCount >= 4); offset += 4)
            {
                *(uint32_t *)dest = *(const uint32_t *)((const uint8_t *)pS + offset);
                destByteCount -= 4;
                dest += 4;
            }
        }

        // The last 0 to 3 bytes continue the pattern where the words stopped.
        if (offset == sourceByteCount)
        {
            offset = 0;
        }

        const uint8_t *source = (const uint8_t *)pS + offset;

        while (destByteCount >= 1)
        {
            *dest++ = *source++;
            --destByteCount;
        }
    }
    else
    {
        // Byte by byte, restarting the pattern at its end.
        while (destByteCount >= 1)
        {
            const uint8_t *source = (const uint8_t *)pS;
            unsigned int i;

            for (i = 0; (i < sourceByteCount) && (destByteCount >= 1); ++i)
            {
                *dest++ = *source++;
                --destByteCount;
            }
        }
    }
}

/**
  \brief Copies memory between buffers that may overlap.
  \param destPtr    Where to copy to.
  \param sourcePtr  Where to copy from.
  \param byteCount  Number of bytes to copy.
*/
// 0x833F52A0
void MemMove(void *destPtr, const void *sourcePtr, unsigned int byteCount)
{
    uint8_t *dest = (uint8_t *)destPtr;
    const uint8_t *source = (const uint8_t *)sourcePtr;

    if (((dest + byteCount) <= source) || (dest >= (source + byteCount)))
    {
        // No overlap.
        MemCopy(destPtr, sourcePtr, byteCount);
    }
    else if (dest < source)
    {
        // The destination overlaps the start of the source: copy forwards.
        unsigned int i;

        for (i = 0; i < byteCount; ++i)
        {
            dest[i] = source[i];
        }
    }
    else
    {
        // The destination overlaps the end of the source: copy backwards.
        dest += byteCount;
        source += byteCount;

        while (byteCount != 0)
        {
            --source;
            --dest;
            --byteCount;
            *dest = *source;
        }
    }
}

/**
  \brief Fills memory with a byte value.
  \param destPtr    Start of the memory to fill.
  \param value      The byte to store.
  \param byteCount  Number of bytes to fill.
*/
// 0x833ED878
void MemFill8(void *destPtr, unsigned char value, unsigned int byteCount)
{
    MemFill32(destPtr, value * 0x01010101u, byteCount);
}

/**
  \brief Fills memory with a 16-bit value, stored most significant byte first.
  \param destPtr    Start of the memory to fill.
  \param value      The 16-bit pattern.
  \param byteCount  Number of bytes to fill.
*/
// 0x833ED890
void MemFill16(void *destPtr, unsigned short value, unsigned int byteCount)
{
    MemFill32(destPtr, value * 0x00010001u, byteCount);
}

/**
  \brief Sets memory to zero.
  \param destPtr    Start of the memory to clear.
  \param byteCount  Number of bytes to clear.
*/
// 0x833ED8A0
void MemClear(void *destPtr, unsigned int byteCount)
{
    MemFill32(destPtr, 0, byteCount);
}

/**
  \brief Fills memory with a pattern of the given length, using the fastest fill for that length.
  \param destPtr          Start of the memory to fill.
  \param sourcePtr        The pattern.
  \param destByteCount    Number of bytes to fill.
  \param sourceByteCount  Length of the pattern in bytes.
*/
// 0x833ED8B0
void MemFillSpecific(void *destPtr, const void *sourcePtr, unsigned int destByteCount, unsigned int sourceByteCount)
{
    switch (sourceByteCount)
    {
    case 1:
        MemFill32(destPtr, *(const uint8_t *)sourcePtr * 0x01010101u, destByteCount);
        break;

    case 2:
        MemFill32(destPtr, *(const uint16_t *)sourcePtr * 0x00010001u, destByteCount);
        break;

    case 3:
        MemFill24(destPtr, sourcePtr, destByteCount);
        break;

    case 4:
        MemFill32(destPtr, *(const uint32_t *)sourcePtr, destByteCount);
        break;

    case 16:
        MemFill128(destPtr, sourcePtr, destByteCount);
        break;

    default:
        MemFillAny(destPtr, sourcePtr, destByteCount, sourceByteCount);
        break;
    }
}

/**
  \brief Compares two buffers byte by byte, as signed chars.
  \param source1    The first buffer.
  \param source2    The second buffer.
  \param byteCount  Number of bytes to compare.
  \return           -1 if source1 is less at the first difference, 1 if greater, 0 if all are equal.
*/
// 0x833ED950
int MemCompare(const void *source1, const void *source2, unsigned int byteCount)
{
    const char *bytes1 = (const char *)source1;
    const char *bytes2 = (const char *)source2;
    unsigned int i;

    for (i = 0; i < byteCount; ++i)
    {
        if (bytes1[i] < bytes2[i])
        {
            return -1;
        }

        if (bytes1[i] > bytes2[i])
        {
            return 1;
        }
    }

    return 0;
}

} // namespace stdc
} // namespace core
} // namespace rw
