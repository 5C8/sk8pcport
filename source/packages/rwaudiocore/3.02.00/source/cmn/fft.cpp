// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Allocation and release of an FFT instance: one block holding an FFTInstanceHeader, the cosine and sine tables and
/// the bit reverse table (filled by FFT_Init in fftprocess.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 PDB (rwaudiocore 4.04.00 fft.cpp); EAAudioCore's later fft.cpp gives the
/// structure and comments (this version has no asserts, no allocator parameter and no DMA size alignment).
/// FFT_Free's placement here (rather than at the head of fir64.cpp) is UNPROVEN.

#include "rw/audio/core/private/fft.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/// Alignment of an FFT instance block in bytes (a cache line).
enum
{
    FFT_INSTANCE_ALIGNMENT = 128
};

/**
  \brief Allocates the memory of an FFT instance (header and tables); FFT_Init fills it.
  \param nOrder     Order of the transform: 2^nOrder points.
  \param isComplex  true for a complex transform; a real transform runs as a complex one of half the length.
  \param pDesc      Receives the instance block and its size (cleared on failure).
  \return           0 on success, -1 when the allocation failed.
*/
// 0x8316D1C8
int FFT_Alloc(int nOrder, bool isComplex, DataDescriptor *pDesc)
{
    if (!isComplex)
    {
        // if the FFT is only for reals, we only need half the length
        nOrder--;
    }

    // Set the transform length
    unsigned int nLength = 1u << nOrder;
    unsigned int tableLength = nLength / 2 + 1;

    // tally the size of the instance
    unsigned int size = sizeof(FFTInstanceHeader) + // instance header
                        tableLength * sizeof(float) + // cos table
                        tableLength * sizeof(float) + // sin table
                        (nLength + 2) * sizeof(int); // bit rev table

    // Allocate the instance memory
    void *pInstance = System::GetInstance()->Alloc(size, "FFT instance", FFT_INSTANCE_ALIGNMENT);
    if (pInstance == 0)
    {
        pDesc->size = 0;
        pDesc->pData = 0;
        return -1;
    }

    // Set the instance data
    FFTInstanceHeader *pFFT = static_cast<FFTInstanceHeader *>(pInstance);
    pFFT->nOrder = nOrder;
    pFFT->tableLength = static_cast<int>(tableLength);
    pFFT->nLength = static_cast<int>(nLength);

    int offset;
    offset = sizeof(FFTInstanceHeader);
    pFFT->cosTableOffset = offset;
    offset += tableLength * sizeof(float);
    pFFT->sinTableOffset = offset;
    offset += tableLength * sizeof(float);
    pFFT->bitRevTableOffset = offset;

    // Set output parameters
    pDesc->size = static_cast<int>(size);
    pDesc->pData = pInstance;

    // success
    return 0;
}

/**
  \brief Frees an FFT instance allocated by FFT_Alloc.
  \param pDesc  The instance's descriptor; cleared.
  \return       0.
*/
// 0x8316D2A0
int FFT_Free(DataDescriptor *pDesc)
{
    System::GetInstance()->Free(pDesc->pData);
    pDesc->pData = 0;
    pDesc->size = 0;

    return 0;
}

} // namespace core
} // namespace audio
} // namespace rw
