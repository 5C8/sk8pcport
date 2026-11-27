// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::EAChunkUtils: parser of the EA chunk movie format for the movie streamer.

#ifndef RWMOVIE_UTILS_EACHUNKUTILS_H
#define RWMOVIE_UTILS_EACHUNKUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "riffutils.h"
#include "rw/core/filesys/stream.h"
#include "rwmovie/renderable.h"

namespace rw {
namespace movie {

/// Parser of EA chunk movie streams for the stream reader: the streamer parse function and its filter functions (video,
/// audio, subtitle, data and header chunks) that pick the chunks out of the stream.
class EAChunkUtils : public RIFFUtils
{
public:
    /// The video header chunk of an EA chunk movie: codec, size, frame count and frame rate.
    struct EAChunkVideoHeader
    {
        unsigned int type;
        unsigned int size;
        unsigned int fccCompressor;
        unsigned short width;
        unsigned short height;
        unsigned int totalFrames;
        unsigned int suggestedBufferSize;
        unsigned int fpsNumerator;
        unsigned short fpsDenominator;
        char flags[2];
    };

    /// What the parser has found so far: the video header, the subtitle filter context and whether there is video and audio.
    struct EAChunkParseData
    {
        EAChunkUtils::EAChunkVideoHeader videoHeader;
        void *subtitleFilterContext;
        bool hasVideo;
        bool hasAudio;

        // 0x839CA9B8 (out-of-line copy in rwmovie movieplayer.obj)
        EAChunkParseData()
        : subtitleFilterContext(NULL),
          hasVideo(false),
          hasAudio(false)
        {
        }
    };

    /// Context passed to the chunk filter functions: the current chunk and the parse data.
    struct EAChunkFilterContext
    {
        ChunkInfo chunkInfo;
        EAChunkUtils::EAChunkParseData *parseData;

        // 0x839CDA70 (out-of-line copy in rwmovie movieplayer.obj)
        EAChunkFilterContext()
        : parseData(NULL)
        {
        }
    };

    static rw::core::filesys::Stream::ParseReturnValue EAChunkStreamerParseFunc(void *, unsigned int, int, void *, bool (*)(void *, void *), void *, unsigned int *);

    static bool EAChunkStreamerVideoFilterFunc(void *, void *);

    static bool EAChunkStreamerAudioFilterFunc(void *, void *);

    static bool EAChunkStreamerSubtitleFilterFunc(void *, void *);

    static bool EAChunkStreamerDataFilterFunc(void *, void *);

    static bool EAChunkStreamerHeaderFilterFunc(void *, void *);

    static bool EAChunkStreamerSubtitleHeaderFilterFunc(void *, void *);

    static bool ReadEAChunkVideoHeader(void *&, unsigned int &, EAChunkUtils::EAChunkVideoHeader &);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_UTILS_EACHUNKUTILS_H
