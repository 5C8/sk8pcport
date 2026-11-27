// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::FLVUtils: the sound, video and tag type codes of the FLV (Flash video) container for the movie encoders.

#ifndef RWMOVIE_UTILS_FLVUTILS_H
#define RWMOVIE_UTILS_FLVUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace movie {

/// The FLV codes as a class of static members (FCC_FLV1 is mangled as a static data member, 2IB; Skate 2
/// has the same class with more members).
class FLVUtils
{
public:
    /// FLV audio codec (the SoundFormat field of an audio tag).
    enum FLVSoundFormat
    {
        FLVSOUNDFORMAT_UNKNOWN = -1,
        FLVSOUNDFORMAT_PCM = 0,
        FLVSOUNDFORMAT_ADPCM = 1,
        FLVSOUNDFORMAT_MP3 = 2,
        FLVSOUNDFORMAT_NELLYMOSER_8KHZ_MONO = 5,
        FLVSOUNDFORMAT_NELLYMOSER = 6,
    };

    /// FLV tag type: audio, video or script data.
    enum FLVTagType
    {
        FLVTAGTYPE_AUDIO = 8,
        FLVTAGTYPE_VIDEO = 9,
        FLVTAGTYPE_SCRIPT = 18,
    };

    /// FLV video codec (the CodecID field of a video tag).
    enum FLVVideoFormat
    {
        FLVVIDEOFORMAT_UNKNOWN = -1,
        FLVVIDEOFORMAT_H263 = 2,
        FLVVIDEOFORMAT_SCREEN = 3,
        FLVVIDEOFORMAT_VP6 = 4,
        FLVVIDEOFORMAT_VP6ALPHA = 5,
        FLVVIDEOFORMAT_SCREENV2 = 6,
    };

    /// The file signature "FLV" and version 1, as written big-endian; defined in flvutils.cpp.
    static const unsigned int FCC_FLV1;
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_UTILS_FLVUTILS_H
