// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE chunk: the header of one block of an ICE camera file.

#ifndef ICE_RUNTIME_COMMON_ICECHUNK_H
#define ICE_RUNTIME_COMMON_ICECHUNK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"
#include "ICE/runtime/common/icemath.h"

/// Header of a block in an ICE camera file (an IFF-like tree): a 32-bit ID and the size of the data
/// that follows the 8-byte header. IDs with the top bit set are nested chunks, whose data is a list
/// of child chunks; the others hold raw data. Loaded files are byte swapped chunk by chunk.
struct ICEChunk
{
    unsigned int ID;
    unsigned int Size;

    ICEChunk(unsigned int, unsigned int);

    ICEChunk();

    // Members on the lines of the original header (the asserts pass __LINE__).

    unsigned int GetID() { return ID; }                                                    // 0x83935A80
    unsigned int GetSize() { return Size; }                                                // 0x83935A88
    int IsNestedChunk() { return ID & 0x80000000; }                                        // 0x83935A90
    int IsDataChunk() { return (ID & 0x80000000) == 0; }                                   // 0x83935AA0
    char *GetData() { XCORE_ASSERT(IsDataChunk()); return (char *)(this + 1); }            // 0x83935AB8
    ICEChunk *GetFirst() { XCORE_ASSERT(IsNestedChunk()); return this + 1; }               // 0x83935B10
    ICEChunk *GetNext() { return (ICEChunk *)((char *)this + sizeof(ICEChunk) + Size); }   // 0x83935B68
    void EndianSwap() { ICE::PlatEndianSwap(&ID); ICE::PlatEndianSwap(&Size); }           // 0x8393A070
};

namespace ICE {

/// The end of a chunk tree that starts at first_chunk and is sizeof_binary bytes long.
inline ICEChunk *GetEnd(ICEChunk *first_chunk, unsigned int sizeof_binary) { return (ICEChunk *)((char *)first_chunk + sizeof_binary); }   // 0x83935B78

/// Chunk ID of an ICE camera bundle (the root chunk ICEManager::LoadICECameras takes): a nested chunk whose
/// children are the camera sets. No storage in the binary (only the compare with 0x80000000 is left).
const unsigned int CHUNK_ICE_BUNDLE = 0x80000000;

} // namespace ICE

#endif // ICE_RUNTIME_COMMON_ICECHUNK_H
