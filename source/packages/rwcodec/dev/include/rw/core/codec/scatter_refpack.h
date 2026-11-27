// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ScatterRefpack: decompresses a refpack stream into a list of buffers through a 128 KB ring buffer.

#ifndef RW_CORE_CODEC_SCATTER_REFPACK_H
#define RW_CORE_CODEC_SCATTER_REFPACK_H

#if defined _MSC_VER
    #pragma once
#endif
#include "eaassert/eaassert.h"
#include <string.h>

namespace rw {
namespace core {
namespace codec {

/// One destination buffer of ScatterRefpack; a list of them ends with one whose ptr is NULL.
struct ScatterDst
{
    unsigned char *ptr;  ///< Where the next decompressed bytes go (advanced as they are written).
    unsigned int size;   ///< Room left at ptr.
    // 0x831F8148
    ScatterDst() : ptr(NULL), size(0) {}
};

/**
  \brief Decompresses a refpack stream into a list of destination buffers.
  \param lclDstBuffer  Work buffer of kLclDstBufferSize (128 KB): the ring buffer decoded into.
  \param dsts          The destinations, ended by one with a NULL ptr; advanced past what is written.
  \param src           The refpack stream, header included.
*/
// 0x831F8158
inline void ScatterRefpack(unsigned char *lclDstBuffer, ScatterDst *dsts, const unsigned char *src)
{
    enum
    {
        kLclDstBufferSize = 0x20000,                    // the ring buffer: twice the refpack window
        kLclDstBufferMask = kLclDstBufferSize - 1,
        kLclDstHalfSize   = kLclDstBufferSize / 2,      // what is scattered at a time
        kMaxLiteralRun    = 112                         // longest literal run; longer codes end the stream
    };

    // The stream is decoded into lclDstBuffer, a ring buffer that keeps the window the references
    // copy from; each time one half of it is full (and at the end of the stream), it is copied out
    // to the destinations, filling each in turn, until the stream ends or the destinations are full.
    unsigned int lclDstIndex = 0;     // write position in lclDstBuffer (masked when used)

    // Skip the header: the type, the compressed size if present, the uncompressed size.
    unsigned int type = *src++;
    type = (type << 8) + *src++;
    if (type & 0x8000)                // 4 byte size field
    {
        if (type & 0x100)             // skip size
            src += 4;
        src += 4;
    }
    else
    {
        if (type & 0x100)             // skip size
            src += 3;
        src += 3;
    }

    bool endOfStream = false;
    bool fillingFirstHalf = true;

    for (;;)
    {
        // Decode commands until the half of the ring buffer being filled is full.
        for (;;)
        {
            // Each command copies literalRun bytes from the stream, then refRun bytes from
            // refOffset (negative) bytes back in the output:
            //   0oorrrll oooooooo                     short form: offset up to 1023, run 3..10
            //   10rrrrrr llOOOOOO oooooooo            long form: offset up to 16383, run 4..67
            //   110Orrll OOOOOOOO oooooooo rrrrrrrr   very long form: offset up to 131071, run 5..1028
            //   111lllll                              literals only: 4..112 bytes, else the end (+0..3)
            unsigned char first = *src++;
            unsigned int literalRun;
            unsigned int refRun = 0;
            int refOffset = 0;

            if (!(first & 0x80))
            {
                // short form
                unsigned char second = *src++;
                literalRun = first & 3;
                refOffset = -1 - ((first & 0x60) << 3) - second;
                refRun = ((first & 0x1c) >> 2) + 3;
            }
            else if (!(first & 0x40))
            {
                // long form
                unsigned char second = *src++;
                unsigned char third = *src++;
                literalRun = second >> 6;
                refOffset = -1 - ((second & 0x3f) << 8) - third;
                refRun = (first & 0x3f) + 4;
            }
            else if (!(first & 0x20))
            {
                // very long form
                unsigned char second = *src++;
                unsigned char third = *src++;
                unsigned char fourth = *src++;
                literalRun = first & 3;
                refOffset = -1 - ((first & 0x10) >> 4 << 16) - (second << 8) - third;
                refRun = ((first & 0x0c) >> 2 << 8) + fourth + 5;
            }
            else
            {
                literalRun = ((first & 0x1f) << 2) + 4;     // literal
                if (literalRun > kMaxLiteralRun)
                {
                    literalRun = first & 3;                 // eof (+0..3 literal)
                    endOfStream = true;
                }
            }

            EA_ASSERT(refOffset <= 0 || (refRun > 0 && refOffset < 0));

            for (; literalRun != 0; --literalRun)
                lclDstBuffer[lclDstIndex++ & kLclDstBufferMask] = *src++;

            for (unsigned int refIndex = lclDstIndex + refOffset; refRun != 0; ++lclDstIndex)
            {
                --refRun;
                lclDstBuffer[lclDstIndex & kLclDstBufferMask] = lclDstBuffer[refIndex++ & kLclDstBufferMask];
            }
            if (endOfStream || (fillingFirstHalf && lclDstIndex >= kLclDstHalfSize) || (!fillingFirstHalf && lclDstIndex >= kLclDstBufferSize))
                break;
        }

        // Scatter the half just filled (or, at the end of the stream, what was written of it).
        const unsigned char *lclSrc = fillingFirstHalf ? lclDstBuffer : lclDstBuffer + kLclDstHalfSize;
        int numLclDstBytesAvailable;
        if (endOfStream)
            numLclDstBytesAvailable = fillingFirstHalf ? lclDstIndex : lclDstIndex - kLclDstHalfSize;
        else
            numLclDstBytesAvailable = kLclDstHalfSize;
        unsigned int numCopied = 0;
        while (numLclDstBytesAvailable > 0)
        {
            unsigned int size = dsts->size;
            if (static_cast<unsigned int>(numLclDstBytesAvailable) < size)
                size = numLclDstBytesAvailable;
            memcpy(dsts->ptr, lclSrc + numCopied, size);
            numCopied += size;
            dsts->size -= size;
            dsts->ptr += size;
            // This destination is full: go on with the next one, unless that is the end of the list.
            if (dsts->size == 0)
                ++dsts;
            if (dsts->ptr == NULL)
                return;
            numLclDstBytesAvailable -= size;
            EA_ASSERT(numLclDstBytesAvailable >= 0);
        }

        if (endOfStream)
            return;

        // Go on filling the other half (the index wraps after the second one).
        lclDstIndex &= kLclDstBufferMask;
        fillingFirstHalf = !fillingFirstHalf;
    }
}

} // namespace codec
} // namespace core
} // namespace rw

#endif // RW_CORE_CODEC_SCATTER_REFPACK_H
