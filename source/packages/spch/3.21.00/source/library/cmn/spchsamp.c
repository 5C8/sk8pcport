// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH samples: a sample's match parameters and its place and size in its bank's data.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; names from the
/// Skate 2 PDB and the Skate It DWARF, spch 3.21.00).

#include "Spchlib.h"

/// Bytes of a sample entry before its parameters: the sample's start block, high byte first.
#define SPCH_SAMPLE_BLOCK_BYTES 2

/**
  \brief The match parameters of a sample of a bank (after the sample entry's start block).
  \return  The parameters, or NULL (with an abort) for an index out of range.
*/
// 0x831B8138
unsigned char *iSPCH_GetSampleParmAddr(VOXBANKHDR *hdr, int sampleIndex)
{
    unsigned char *addr = NULL;

    if (sampleIndex >= hdr->numSamples)
    {
        SPCHDBG_abortmessage("iSPCH_GetSampleParmAddr - invalid index.");
    }
    else
    {
        addr = (unsigned char *)(hdr + 1) + (BANKHDR_NUMPARMS(hdr) + SPCH_SAMPLE_BLOCK_BYTES) * sampleIndex +
               SPCH_SAMPLE_BLOCK_BYTES;
    }

    return addr;
}

/**
  \brief Where a sample's data starts in its bank and how long it is: from its start block to the next sample's,
         in blocks of (blockSize + 1) * 256 bytes.
  \param sampleOffset  Receives the data's offset in bytes.
  \param dataBytes     Receives its size in bytes.
  \return              1, or 0 (with an abort) for an index out of range.
*/
// 0x831B81A8
int iSPCH_GetSampleSizeData(VOXBANKHDR *hdr, int sampleIndex, unsigned int *sampleOffset, unsigned int *dataBytes)
{
    int valid = 0;

    if (sampleIndex >= hdr->numSamples)
    {
        SPCHDBG_abortmessage("iSPCH_GetSampleSizeData - invalid sample index.");
    }
    else
    {
        int entryBytes = BANKHDR_NUMPARMS(hdr) + SPCH_SAMPLE_BLOCK_BYTES;
        unsigned int blockBytes = (hdr->blockSize + 1) << 8;
        unsigned char *entry = (unsigned char *)(hdr + 1) + entryBytes * sampleIndex;
        unsigned char *nextEntry = entry + entryBytes;
        unsigned int start = ((entry[0] << 8) + entry[1]) * blockBytes;
        unsigned int end;

        if (sampleIndex + 1 >= hdr->numSamples)
        {
            // The last sample ends at the bank's size, which the binary does not scale by the block size (kept).
            end = hdr->bankBlocks;
        }
        else
        {
            end = ((nextEntry[0] << 8) + nextEntry[1]) * blockBytes;
        }

        *sampleOffset = start;
        *dataBytes = end - start;
        valid = 1;
    }

    return valid;
}
