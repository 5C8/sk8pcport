// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SeekTableParser: reads a sample's seek table to find where playback of a given sample starts.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// the Skate 2 PDB module file lists (rwaudiocore 4.04.00, source\cmn\seektable.h), the member names from the
/// Skate 2 PDB and Skate It's DWARF. The 3.02.00 class is 32 bytes: it has no mpHeaderData (4.04.00's first
/// member), the offsets below are those the accessors (0x83147CA0-0x83147CD0) and ParseHeader0 (0x83192660) use.

#ifndef RW_AUDIO_CORE_SEEKTABLE_H
#define RW_AUDIO_CORE_SEEKTABLE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

/// Seek table reader. Parse(pSeekTable, sample) finds the chunk of the sample data that holds the sample: its
/// offset in the data (GetChunkOffset), whether the decoder has to start a new feed there (IsNewFeedChunk), the
/// decoder's seek state for it (GetSeekData, GetSeekDataVersion) and the samples the stream, the decoder and the
/// player skip to reach the sample (GetStreamSkip, GetDecoderSkip, GetPlayerSkip). Used by SndPlayer1::SetSeekData.
class SeekTableParser
{
    void *mpSeekData;
    int mStreamSkip;
    int mDecoderSkip;
    int mPlayerSkip;
    unsigned int mChunkOffset;
    int mSeekDataVersion;
    int mLatency;  // int as in the Skate 2 PDB: ParseChunkSection0/1 compare it signed (cmpw)
    bool mIsNewFeedChunk;

public:
    void Parse(void *pSeekTable, int sample);

    // 0x83147CA0
    int GetStreamSkip()
    {
        return mStreamSkip;
    }

    // 0x83147CA8
    int GetDecoderSkip()
    {
        return mDecoderSkip;
    }

    // 0x83147CB0
    int GetPlayerSkip()
    {
        return mPlayerSkip;
    }

    // 0x83147CB8
    unsigned int GetChunkOffset()
    {
        return mChunkOffset;
    }

    // 0x83147CC0
    bool IsNewFeedChunk()
    {
        return mIsNewFeedChunk;
    }

    // 0x83147CC8
    void *GetSeekData()
    {
        return mpSeekData;
    }

    // 0x83147CD0
    int GetSeekDataVersion()
    {
        return mSeekDataVersion;
    }

private:
    bool ParseHeader0(void *pSeekTable, int sample);

    bool ParseChunkSection0(void *pChunkSection, int sample);

    bool ParseChunkSection1(void *pChunkSection, int sample);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_SEEKTABLE_H
