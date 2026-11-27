// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's input pre-processor: a temporal noise filter that averages each pixel with its values in the
/// last frames, weighted by how close they are to the new value, and a 3x3 spatial filter of the same kind.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names are
/// Skate 2's where it has them; spatialFilter_c is not in Skate 2, its names are reconstructions). The same filter
/// survives in libvpx's early vp8/encoder/preproc.c.

#include <string.h>

#include "vp6/type_aliases.h"

#include "../../decode/cmn/preproc.h"
#include "../../decode/cmn/duck_mem.h"

/// The number of past frames each pixel of the temporal filter keeps.
#define FRAMECOUNT          7

/// The highest weight a sample gets (an identical value); every squared difference step lowers it by 3.
#define MAX_FILTER_WEIGHT   16

/// Entries of the fixed-point reciprocal table (fixedDivide[i] = 0x10000 / i for 1 <= i < FIXED_DIVIDE_SIZE).
#define FIXED_DIVIDE_SIZE   255

/// A pointer rounded up to the next 32-byte boundary (the used pointer inside each *Alloc block).
#define ROUNDUP32(p)        (((UINT32)(p) + 31) & ~31)

void (*tempFilter)(PreProcInstance *ppi, unsigned char *s, unsigned char *d, int bytes, int strength);

/**
  \brief Temporal filter: stores each source pixel in its slot of the frame history and writes the weighted
         average of the history (weights fall with the squared difference to the new value) to the destination.
         The first frame fills the whole history with the source and copies it unchanged.
  \param ppi       The pre-processor.
  \param s         The source pixels.
  \param d         The filtered pixels.
  \param bytes     The number of pixels.
  \param strength  The shift applied to the squared differences (higher filters more).
*/
// 0x83CE4B80
void tempFilter_c(PreProcInstance *ppi, unsigned char *s, unsigned char *d, int bytes, int strength)
{
    int byte = 0;
    unsigned char *frameptr = ppi->frameBuffer;

    if (ppi->frame == 0)
    {
        do
        {
            int frame = 0;

            do
            {
                *frameptr = s[byte];
                ++frameptr;
                ++frame;
            }
            while (frame < FRAMECOUNT);

            d[byte] = s[byte];

            ++byte;
        }
        while (byte < bytes);
    }
    else
    {
        int modifier;
        int offset = (ppi->frame % FRAMECOUNT);

        do
        {
            int accumulator = 0;
            int count = 0;
            int frame = 0;

            frameptr[offset] = s[byte];

            do
            {
                int pixelValue = *frameptr;

                modifier = s[byte];
                modifier -= pixelValue;
                modifier *= modifier;
                modifier >>= strength;
                modifier *= 3;

                if (modifier > MAX_FILTER_WEIGHT)
                    modifier = MAX_FILTER_WEIGHT;

                modifier = MAX_FILTER_WEIGHT - modifier;

                accumulator += modifier * pixelValue;
                count += modifier;

                frameptr++;
                ++frame;
            }
            while (frame < FRAMECOUNT);

            // Rounded division by the total weight through the reciprocal table
            accumulator += (count >> 1);
            accumulator *= ppi->fixedDivide[count];
            accumulator >>= 16;

            d[byte] = (unsigned char)accumulator;

            ++byte;
        }
        while (byte < bytes);
    }

    ++ppi->frame;
}

/**
  \brief Frees the frame history and the reciprocal table.
  \param ppi  The pre-processor.
*/
// 0x83CE4CB8
void DeletePreProc(PreProcInstance *ppi)
{
    if (ppi->frameBufferAlloc)
        duck_free(ppi->frameBufferAlloc);

    ppi->frameBufferAlloc = 0;
    ppi->frameBuffer = 0;

    if (ppi->fixedDivideAlloc)
        duck_free(ppi->fixedDivideAlloc);

    ppi->fixedDivideAlloc = 0;
    ppi->fixedDivide = 0;
}

/**
  \brief Selects the temporal filter, then (re)allocates the frame history and builds the reciprocal table.
  \param ppi        The pre-processor.
  \param FrameSize  The number of pixels in a frame.
  \return           1 on success, 0 if an allocation failed (everything is freed again).
*/
// 0x83CE4D20
int InitPreProc(PreProcInstance *ppi, int FrameSize)
{
    int i;

    tempFilter = tempFilter_c;

    DeletePreProc(ppi);

    ppi->frameBufferAlloc = (unsigned char *)duck_malloc(32 + FrameSize * FRAMECOUNT * sizeof(unsigned char),
                                                         DMEM_GENERAL);

    if (!ppi->frameBufferAlloc)
    {
        DeletePreProc(ppi);
        return 0;
    }

    ppi->frameBuffer = (unsigned char *)ROUNDUP32(ppi->frameBufferAlloc);

    ppi->fixedDivideAlloc = (unsigned int *)duck_malloc(32 + FIXED_DIVIDE_SIZE * sizeof(unsigned int), DMEM_GENERAL);

    if (!ppi->fixedDivideAlloc)
    {
        DeletePreProc(ppi);
        return 0;
    }

    ppi->fixedDivide = (unsigned int *)ROUNDUP32(ppi->fixedDivideAlloc);

    for (i = 1; i < FIXED_DIVIDE_SIZE; i++)
        ppi->fixedDivide[i] = 0x10000 / i;

    return 1;
}

/**
  \brief Spatial filter: each inner pixel becomes the weighted average of its 3x3 neighbourhood (weights fall with
         the squared difference to the centre); the first and last rows and columns are copied unchanged.
  \param ppi       The pre-processor (its reciprocal table).
  \param s         The source pixels.
  \param d         The filtered pixels.
  \param width     The pixels per row.
  \param height    The rows.
  \param pitch     The distance between rows, in bytes (both buffers).
  \param strength  The shift applied to the squared differences (higher filters more).
*/
// 0x83CE4E18
void spatialFilter_c(PreProcInstance *ppi, unsigned char *s, unsigned char *d, int width, int height, int pitch,
                     int strength)
{
    int row;
    int col;
    int offsets[9] = { -pitch - 1, -pitch, -pitch + 1, -1, 0, 1, pitch - 1, pitch, pitch + 1 };
    unsigned char *srcRow;
    unsigned char *dstRow;

    row = 1;

    memcpy(d, s, width);

    dstRow = d + pitch;
    srcRow = s + pitch;

    do
    {
        dstRow[0] = srcRow[0];
        dstRow[width - 1] = srcRow[width - 1];

        col = 1;
        do
        {
            int accumulator = 0;
            int count = 0;
            int tap = 0;

            do
            {
                int pixelValue = srcRow[col + offsets[tap]];
                int modifier;

                modifier = srcRow[col];
                modifier -= pixelValue;
                modifier *= modifier;
                modifier >>= strength;
                modifier *= 3;

                if (modifier > MAX_FILTER_WEIGHT)
                    modifier = MAX_FILTER_WEIGHT;

                modifier = MAX_FILTER_WEIGHT - modifier;

                accumulator += modifier * pixelValue;
                count += modifier;

                ++tap;
            }
            while (tap < 9);

            accumulator += (count >> 1);
            accumulator *= ppi->fixedDivide[count];
            accumulator >>= 16;

            dstRow[col] = (unsigned char)accumulator;

            ++col;
        }
        while (col < width - 1);

        ++row;
        dstRow += pitch;
        srcRow += pitch;
    }
    while (row < height - 1);

    memcpy(dstRow, srcRow, width);
}
