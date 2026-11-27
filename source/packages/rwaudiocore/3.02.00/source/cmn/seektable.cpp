// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SeekTableParser: parses a sample's seek table to find the chunk to start decoding from.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put these functions in seektable.cpp (rwaudiocore 4.04.00: Parse :142, ParseHeader0 :250,
/// ParseChunkSection0 :320, ParseChunkSection1 :419; definitions in that order). Code and comments follow
/// EAAudioCore's seektable.cpp; this version has only header version 0, keeps the whole second header byte as the
/// seek data version and always points mpSeekData at the chosen chunk's seek data (no seekDataSize test).

#include "seektable.h"
#include "packedtablereader.h"
#include "../extern/endian.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Parses a seek table for a sample: on success the accessors give the chunk to start from and the samples
         to skip; on failure everything but the player skip and the latency is cleared.
  \param pSeekTable  The seek table (its first byte is the header version).
  \param sample      The sample to seek to.
*/
// 0x83194BF0
void SeekTableParser::Parse(void *pSeekTable, int sample)
{
    bool isParseFailed = false;

    // peek at the first byte since it is required to be the seek table version
    int headerVersion = static_cast<char *>(pSeekTable)[0];
    switch (headerVersion)
    {
    case 0:
        isParseFailed = ParseHeader0(pSeekTable, sample);
        break;
    default:
        // Unsupported seek table version: the file is either corrupted or requires a newer version of the runtime.
        isParseFailed = true;
    }

    if (isParseFailed)
    {
        mpSeekData = 0;
        mStreamSkip = 0;
        mDecoderSkip = 0;
        mChunkOffset = 0;
        mSeekDataVersion = 0;
    }
}

/**
  \brief Parses a version 0 seek table header (version, chunk section version, decoder latency, seek data section
         offset), then its chunk section.
  \param pSeekTable  The seek table.
  \param sample      The sample to seek to.
  \return            True when parsing failed.
*/
// 0x83192660
bool SeekTableParser::ParseHeader0(void *pSeekTable, int sample)
{
    char *pBytePos = static_cast<char *>(pSeekTable);

    // skip the header version byte
    ++pBytePos;

    // high 4 bits of the next byte contain the chunk section version; this version stores the whole byte as the
    // seek data version
    int chunkTableVersion = static_cast<unsigned char>(pBytePos[0] >> 4);
    mSeekDataVersion = static_cast<unsigned char>(pBytePos[0]);
    ++pBytePos;

    // 2 bytes for the decoder latency
    unsigned short latency;
    ENDIAN::PutUB(latency, *reinterpret_cast<unsigned short *>(pBytePos));
    mLatency = latency;
    pBytePos += sizeof(latency);

    // 4 bytes for the seek data section offset
    unsigned int seekDataSectionOffset;
    ENDIAN::PutUB(seekDataSectionOffset, *reinterpret_cast<unsigned int *>(pBytePos));
    pBytePos += sizeof(seekDataSectionOffset);

    if (0 < seekDataSectionOffset)
    {
        // start the pointer at the beginning of the seek data section; the chunk parser moves it to the chunk's
        mpSeekData = static_cast<char *>(pSeekTable) + seekDataSectionOffset;
    }
    else
    {
        // a zero section offset means that the section is omitted
        mpSeekData = 0;
    }

    // parse the chunk section by format
    switch (chunkTableVersion)
    {
    case 0:
        return ParseChunkSection0(pBytePos, sample);
    case 1:
        return ParseChunkSection1(pBytePos, sample);
    }

    // the parser should never meet unsupported versions here, since the table header version would have been
    // updated to add support for them
    return false;
}

/**
  \brief Parses a version 0 chunk section: a plain big-endian table of chunk infos (useful for debugging only).
  \param pChunkSection  The chunk section.
  \param sample         The sample to seek to.
  \return               True when the table ends before the sample.
*/
// 0x8318A7A0
bool SeekTableParser::ParseChunkSection0(void *pChunkSection, int sample)
{
    // calculate the point where we must start feeding the decoder that accounts for the latency. This is the point
    // where we start priming the decoder to put it into the correct state.
    int primeSample = sample - mLatency;
    primeSample = primeSample > 0 ? primeSample : 0;

    // private helper struct
    struct ChunkInfo
    {
        // size of the chunk in bytes
        int seekChunkSize;
        // size of the seek data within the seek data section
        int seekDataSize;
        // number of samples in this chunk
        int samples;
        // flag indicates whether the chunk contains a "new" or "continue" decoder feed
        int isNewFeed;

        // read in values from unaligned memory in big-endian format
        // 0x8317E878
        void Read(void *pData)
        {
            unsigned char *pChunkInfo = static_cast<unsigned char *>(pData);
            ENDIAN::PutUB(seekChunkSize, *reinterpret_cast<int *>(&pChunkInfo[0]));
            ENDIAN::PutUB(seekDataSize, *reinterpret_cast<int *>(&pChunkInfo[4]));
            ENDIAN::PutUB(samples, *reinterpret_cast<int *>(&pChunkInfo[8]));
            ENDIAN::PutUB(isNewFeed, *reinterpret_cast<int *>(&pChunkInfo[12]));
        }
    };

    // search the array of chunk infos until we find the seek point
    void *pChunkInfoMemory = pChunkSection;
    ChunkInfo chunkInfo;
    chunkInfo.Read(pChunkInfoMemory);

    unsigned int chunkOffset = 0;
    void *pSeekDataSectionOffset = mpSeekData;
    unsigned int seekDataOffset = 0;
    int sampleCount = 0;
    bool isParseFailed = true;
    while (0 <= chunkInfo.samples)
    {
        if (
            // the current chunk contains the prime sample we are looking for
            (sampleCount <= primeSample && primeSample < sampleCount + chunkInfo.samples) ||
            // or we've found a closer chunk that absorbs the latency internally
            chunkInfo.isNewFeed == 1)
        {
            // then this is the closest seekable chunk we've found
            mpSeekData = static_cast<char *>(pSeekDataSectionOffset) + seekDataOffset;

            mStreamSkip = sampleCount;
            mPlayerSkip = sample - mStreamSkip < mLatency ? sample - mStreamSkip : mLatency;
            mDecoderSkip = sample - mPlayerSkip - mStreamSkip;
            mChunkOffset = chunkOffset;
            mIsNewFeedChunk = chunkInfo.isNewFeed == 1;
        }

        // if the current chunk contains the sample we are seeking to
        if (sample < sampleCount + chunkInfo.samples)
        {
            // then we're done. We did not halt earlier at the chunk with the prime sample because it may not be the
            // right place: if the chunks hold fewer samples than the latency, a chunk of type "new" may lie between
            // it and the one that contains the seek point, and that one must be used instead.
            isParseFailed = false;
            break;
        }

        // otherwise accumulate and continue
        chunkOffset += chunkInfo.seekChunkSize;
        seekDataOffset += chunkInfo.seekDataSize;
        sampleCount += chunkInfo.samples;
        pChunkInfoMemory = static_cast<char *>(pChunkInfoMemory) + sizeof(ChunkInfo);
        chunkInfo.Read(pChunkInfoMemory);
    }

    return isParseFailed;
}

/**
  \brief Parses a version 1 chunk section: a table of chunk infos packed with a PackedTableWriter.
  \param pChunkSection  The chunk section.
  \param sample         The sample to seek to.
  \return               True when the table ends before the sample.
*/
// 0x8317E900
bool SeekTableParser::ParseChunkSection1(void *pChunkSection, int sample)
{
    // calculate the point where we must start feeding the decoder that accounts for the latency. This is the point
    // where we start priming the decoder to put it into the correct state.
    int primeSample = sample - mLatency;
    primeSample = primeSample > 0 ? primeSample : 0;

    // private helper struct
    struct ChunkInfo
    {
        // size of the chunk in bytes
        int seekChunkSize;
        // size of the seek data within the seek data section
        int seekDataSize;
        // number of samples in this chunk
        int samples;
        // flag indicates whether the chunk contains a "new" or "continue" decoder feed
        int isNewFeed;

        // read in a row of values from the packed table format
        // 0x8316E398
        void Read(PackedTableReader *pReader)
        {
            pReader->UnpackNextRow(reinterpret_cast<int *>(this));
        }
    };

    // search the array of chunk infos until we find the seek point
    PackedTableReader tableReader;
    tableReader.Init(4, pChunkSection);

    ChunkInfo chunkInfo;
    chunkInfo.Read(&tableReader);

    unsigned int chunkOffset = 0;
    void *pSeekDataSectionOffset = mpSeekData;
    unsigned int seekDataOffset = 0;
    int sampleCount = 0;
    bool isParseFailed = true;
    while (0 <= chunkInfo.samples)
    {
        if (
            // the current chunk contains the prime sample we are looking for
            (sampleCount <= primeSample && primeSample < sampleCount + chunkInfo.samples) ||
            // or we've found a closer chunk that absorbs the latency internally
            chunkInfo.isNewFeed == 1)
        {
            // then this is the closest seekable chunk we've found
            mpSeekData = static_cast<char *>(pSeekDataSectionOffset) + seekDataOffset;

            mStreamSkip = sampleCount;
            mPlayerSkip = sample - mStreamSkip < mLatency ? sample - mStreamSkip : mLatency;
            mDecoderSkip = sample - mPlayerSkip - mStreamSkip;
            mChunkOffset = chunkOffset;
            mIsNewFeedChunk = chunkInfo.isNewFeed == 1;
        }

        // if the current chunk contains the sample we are seeking to
        if (sample < sampleCount + chunkInfo.samples)
        {
            // then we're done (see ParseChunkSection0)
            isParseFailed = false;
            break;
        }

        // otherwise accumulate and continue
        chunkOffset += chunkInfo.seekChunkSize;
        seekDataOffset += chunkInfo.seekDataSize;
        sampleCount += chunkInfo.samples;
        chunkInfo.Read(&tableReader);
    }

    return isParseFailed;
}

} // namespace core
} // namespace audio
} // namespace rw
