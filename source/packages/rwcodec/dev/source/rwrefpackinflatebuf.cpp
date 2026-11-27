// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Implementation of rw::core::codec::RefpackBuf, the whole-buffer Refpack decompressor.
/// Decompress asserts with __LINE__: the code sits on the binary's lines (one #line directive).

#include "rw/core/codec/refpack.h"
#include "private_rwirefpack.h"

#include "eaassert/eaassert.h"
#if defined(EA_PLATFORM_XENON)
#include "endian/big/endian.h"
#else
#include "endian/endian.h"      // the host's byte order (big/ or little/endian.h)
#endif

#include <stddef.h>     // NULL

namespace rw {
namespace core {
namespace codec {

#line 16
// 0x833F7EF8
unsigned int RefpackBuf::Decompress(void *outputBuf, const void *inputBuf)
{
    unsigned char first;
    unsigned char second;
    unsigned char third;
    unsigned char fourth;

    const unsigned char *s = static_cast<const unsigned char *>(inputBuf);
    unsigned char *d = static_cast<unsigned char *>(outputBuf);

    if (s == NULL)
    {
        return 0;
    }

    unsigned int type = *s++;
    type = (type<<8) + *s++;

    // size is the size of the decompressed data block
    unsigned int size = 0;

    if (type&0x8000)                // 4 byte size field
    {
        if (type&0x100)             // skip size
            s += 4;

        size = *s++;
        size = (size<<8) + *s++;
        size = (size<<8) + *s++;
        size = (size<<8) + *s++;
    }
    else
    {
        if (type&0x100)             // skip size
            s += 3;

        size = *s++;
        size = (size<<8) + *s++;
        size = (size<<8) + *s++;
    }

    for (;;)
    {
        unsigned char *ref;
        unsigned int run;
        first = *s++;

        if (!(first&0x80))
        {
            // short form.  The short form can have a reference
            // up to 1023 bytes, and have a 1st run up to 3 bytes,
            // and second run up to 9 bytes
            second = *s++;
            run = (unsigned int)(first&3);
            while (run--)
                *d++ = *s++;

            ref = d-1 - (((first&0x60)<<3) + second);
            run = (unsigned int)((first&0x1c)>>2)+3-1;
            do
            {
                *d++ = *ref++;
            } while (run--);

            continue;
        }

        if (!(first&0x40))
        {
            // long form.  The long form can have a reference
            // up to 16383 bytes, and have a 1st run up to 3
            // bytes and a second run up to 66 bytes
            second = *s++;
            third = *s++;
            run = (unsigned int)(second>>6);
            while (run--)
                *d++ = *s++;

            ref = d-1 - (((second&0x3f)<<8) + third);
            run = (unsigned int)(first&0x3f)+4-1;
            do
            {
                *d++ = *ref++;
            } while (run--);

            continue;
        }

        if (!(first&0x20))
        {
            // very long form.  The very long form can have a
            // reference up to 131071 bytes, and have a 1st run
            // up to 3 bytes, and a second run up to 1027 bytes
            second = *s++;
            third = *s++;
            fourth = *s++;
            run = (unsigned int)(first&3);
            while (run--)
                *d++ = *s++;

            ref = d-1 - (((first&0x10)>>4<<16) +  (second<<8) + third);
            run = (unsigned int)((first&0x0c)>>2<<8) + fourth + 5-1;
            do
            {
                *d++ = *ref++;
            } while (run--);

            continue;
        }

        run = (unsigned int)(((first&0x1f)<<2)+4); // literal
        if (run<=112)
        {
            while (run--)
                *d++ = *s++;

            continue;
        }

        run = (unsigned int)first&3;    // eof (+0..3 literal)
        while (run--)
            *d++ = *s++;

        break;
    }

    // Bounds check: the decompressed data must end exactly at outputBuf + size (the API has no
    // buffer sizes to validate against).
    EA_ASSERT_MSG(d == static_cast<unsigned char *>(outputBuf) + size,
        "Compressed source data is corrupt.  The end of the decompressed data is not in the expected location, and a buffer overrun or underrun has occurred.");
    return size;
}

// 0x833F8218
unsigned int RefpackBuf::GetDecompressedSize(const void *inputBuf)
{
    unsigned int size = 0;
    const unsigned char *pData = static_cast<const unsigned char *>(inputBuf);

    // get the first two bytes of the data buffer
    unsigned short dataSignature = static_cast<unsigned short>(EA::Endian::big_get(pData, 2));

    // check for magic number; source should contain signature bits.
    if ((dataSignature & REF_SIG_MASK) == REF_SIG)
    {
        // the size field is 3 bytes, or 4 with REF_HEADER_FLAG_SIZE32
        int nSizeBytes = (dataSignature & REF_HEADER_FLAG_SIZE32) == 0x0 ? 3 : 4;

        size = EA::Endian::big_get(pData + 2, nSizeBytes);
    }

    return size;
}

} // namespace codec
} // namespace core
} // namespace rw
