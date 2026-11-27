// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Internal helpers of rwaudiocore: carving aligned blocks out of one linear allocation, circular indices, and
/// the memory (XMemCpy/XMemSet) and denormal helpers.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// the Skate 2 PDB module file lists (rwaudiocore 4.04.00, source\cmn\ibase.h) and Skate It's line info
/// (LinearAlloc at ibase.h:67, MemCpy at :357 and PreventDenormalFloat at :494 in 4.04.00). MemCpy, MemSet and
/// PreventDenormalFloat are here and not in rw/audio/core/util.h: Skate 1 emits them (0x83128A70..0x83128A98)
/// after the inlines of every public header, decoders included, where LinearAllocAddSize also sits in its run,
/// while util.h's slot (after pluginregistry.h, where <math.h>, which only util.h includes in 2.11.00, puts its
/// inlines) has none of them. LinearAllocAddSize and IncrementCircularIndex are placed here by kind (UNPROVEN).

#ifndef RW_AUDIO_CORE_IBASE_H
#define RW_AUDIO_CORE_IBASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>
#include "rw/audio/core/base.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Takes the next aligned block of a linear allocation: rounds the cursor up to the alignment, returns
  that address in pBlock and moves the cursor past the block.
  \param pBlock     Receives the block's address.
  \param cursor     Current position in the allocation (an address or an offset); advanced past the block.
  \param size       Size of the block in bytes.
  \param alignment  Alignment of the block (a power of two).
*/
// 0x831766F8: LinearAlloc<EALayer3Core *,EALayer3Core *>
// 0x83163888: LinearAlloc<SampleBuffer *,unsigned int>
// 0x831638A8: LinearAlloc<void *,unsigned int>
// 0x83163A30: LinearAlloc<unsigned int,unsigned int>
// 0x83163C28: LinearAlloc<StreamPool::StreamDesc *,unsigned int>
// 0x83163C48: LinearAlloc<char *,unsigned int>
// 0x83163C68: LinearAlloc<EA::Thread::Mutex *,unsigned int>
// 0x83163C88: LinearAlloc<PlugInLocationDesc *,unsigned int>
// 0x83163CE0: LinearAlloc<EaXmaDec::StereoPair *,unsigned int>
// 0x83163D00: LinearAlloc<EALayer3Core **,unsigned int>
// 0x83163F50: LinearAlloc<float *,unsigned int>
template <class TBlock, class TCursor>
inline void LinearAlloc(TBlock &pBlock, TCursor &cursor, unsigned int size, unsigned int alignment)
{
    unsigned int alignMask = alignment - 1;
    unsigned int blockAddress = ((unsigned int)cursor + alignMask) & ~alignMask;
    pBlock = (TBlock)blockAddress;
    cursor = (TCursor)(blockAddress + size);
}

/**
  \brief Adds an aligned block to the size of a linear allocation (the sizing pass that matches LinearAlloc).
  \param totalSize  Size so far; rounded up to the alignment, then increased by size.
  \param size       Size of the block in bytes.
  \param alignment  Alignment of the block (a power of two).
*/
// 0x83164E10
inline void LinearAllocAddSize(unsigned int &totalSize, unsigned int size, unsigned int alignment)
{
    unsigned int alignMask = alignment - 1;
    totalSize = ((totalSize + alignMask) & ~alignMask) + size;
}

/**
  \brief Advances an index of a circular buffer.
  \param index  Current index.
  \param count  Number of entries.
  \return       index + 1, or 0 when that reaches count.
*/
// 0x83163DF8: IncrementCircularIndex<unsigned char>
template <class T>
inline T IncrementCircularIndex(T index, T count)
{
    ++index;
    if (index == count)
        index = 0;
    return index;
}

/**
  \brief Copies memory (XMemCpy).
  \param pDst  Destination.
  \param pSrc  Source.
  \param size  Bytes to copy.
  \return      pDst.
*/
// 0x83128A70
inline void *MemCpy(void *pDst, const void *pSrc, unsigned int size)
{
    return XMemCpy(pDst, pSrc, size);
}

/**
  \brief Fills memory with a byte value (XMemSet).
  \param pDst   Destination.
  \param value  The byte value.
  \param size   Bytes to fill.
  \return       pDst.
*/
// 0x83128A78
inline void *MemSet(void *pDst, int value, unsigned int size)
{
    return XMemSet(pDst, value, size);
}

/**
  \brief Flushes a denormal value to zero: adding and subtracting 1e-18 rounds away anything far below it.
  \param value  The value, changed in place.
  \return       The new value.
*/
// 0x83128A80
inline float PreventDenormalFloat(float &value)
{
    value = value + 1.0e-18f - 1.0e-18f;
    return value;
}

// GAIN_DECLICK_FRAME_SIZE (CopyWithGainRamp's ramp length) is declared in rw/audio/core/base.h, as in rwaudiocore
// 2.11.00 (strip100 moved it there).

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_IBASE_H
