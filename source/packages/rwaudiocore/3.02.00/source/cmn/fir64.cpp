// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Fir64 set-up: the size of a filter with its input history, and its placement in a memory block.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 PDB (rwaudiocore 4.04.00 fir64.cpp: GetSize line 15, CreateInstance 29);
/// EAAudioCore's later fir64engine.cpp (the same class renamed Fir64Engine) gives the structure and comments.

#include "rw/audio/core/private/fir64.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Alignment of the input history behind the Fir64 object, in bytes.
enum
{
    FIR64_HISTORY_ALIGNMENT = 8
};

/**
  \brief Gives the bytes a Fir64 needs: the object plus its input history.
  \param channels     Number of channels filtered.
  \param filterOrder  Filter order (history samples per channel).
  \return             Size in bytes.
*/
// 0x8316D300
unsigned int Fir64::GetSize(int channels, unsigned int filterOrder)
{
    // start with size of class
    unsigned int size = sizeof(Fir64);
    // add size of buffer
    unsigned int historyBytes = filterOrder * channels * sizeof(float);
    LinearAllocAddSize(size, historyBytes, FIR64_HISTORY_ALIGNMENT);

    return size;
}

/**
  \brief Places a Fir64 in a memory block of GetSize bytes and clears its input history.
  \param pSystem      The system (unused).
  \param channels     Number of channels filtered.
  \param filterOrder  Filter order (history samples per channel).
  \param pMemBlock    Address of the memory block.
  \return             The filter (at pMemBlock).
*/
// 0x8316D310
Fir64 *Fir64::CreateInstance(System * /*pSystem*/, int channels, unsigned int filterOrder, unsigned int pMemBlock)
{
    Fir64 *pThis = reinterpret_cast<Fir64 *>(pMemBlock);

    // get to start of buffer memory, and assign buffer pointers
    unsigned int pBufMem = pMemBlock + sizeof(*pThis);
    unsigned int historyBytes = filterOrder * channels * sizeof(float);
    unsigned int pInHistory;
    LinearAlloc(pInHistory, pBufMem, historyBytes, FIR64_HISTORY_ALIGNMENT);
    pThis->mInHistoryOffset = static_cast<unsigned short>(pInHistory - pMemBlock);

    // initialization
    MemSet(reinterpret_cast<void *>(pInHistory), 0, historyBytes);
    pThis->mHistoryBytesPerChannel = static_cast<unsigned short>(filterOrder * sizeof(float));
    pThis->mFilterOrder = static_cast<unsigned short>(filterOrder);
    pThis->mChannels = static_cast<unsigned char>(channels);

    return pThis;
}

} // namespace core
} // namespace audio
} // namespace rw
