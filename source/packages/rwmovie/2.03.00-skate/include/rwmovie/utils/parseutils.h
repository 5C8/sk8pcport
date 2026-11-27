// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers shared by the movie stream parsers (AVIUtils, EAChunkUtils): the streamer's buffering and the
/// accounting of the bytes a parser hands to the streamer.
/// The rwmovie library shipped without debug info: the PDB file lists name this header but no type or function
/// is recorded in it. Its contents are a reconstruction from the code the parsers inline (both do the same
/// bytesSoFar update and end-of-file test after every chunk); the helpers' names are not known.

#ifndef RWMOVIE_UTILS_PARSEUTILS_H
#define RWMOVIE_UTILS_PARSEUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/stream.h"
#include "rwmovie/renderable.h"

namespace rw {
namespace movie {

/**
  \brief Buffering of the streamer: once the buffered data falls below the minimum (or what is left of the
         file), the parser waits until the maximum (or the rest of the file) is buffered before it parses again.
         Not in the binary (inlined by AVIUtils::AVIStreamerParseFunc): a reconstruction. __forceinline because
         this compiler does not inline it as a plain inline there, and the binary has no out-of-line copy.
  \param context   Streamer context of the movie file; NULL when the parser runs without one (no buffering).
  \param dataSize  Bytes buffered.
  \return          True while the parser must wait for more data.
*/
__forceinline bool IsStreamerBuffering(StreamerContext *context, unsigned int dataSize)
{
    if (context == NULL)
    {
        return false;
    }

    unsigned int remaining = context->fileLength - context->bytesSoFar;
    if (context->bufferFilling)
    {
        if (remaining > context->bufferingMaxSize)
        {
            remaining = context->bufferingMaxSize;
        }
        if (dataSize < remaining)
        {
            return true;
        }
    }
    else
    {
        if (remaining > context->bufferingMinSize)
        {
            remaining = context->bufferingMinSize;
        }
        if (dataSize < remaining)
        {
            context->bufferFilling = true;
            return true;
        }
    }
    context->bufferFilling = false;
    return false;
}

/**
  \brief Counts a block the parser hands to the streamer against the movie file and tells whether the file has
         more data after it. Not in the binary (inlined by both parsers): a reconstruction.
  \param context    Streamer context of the movie file; NULL when the parser runs without one.
  \param blockSize  Size of the block in bytes.
  \return           PARSE_RETURN_CHUNK while the file has more data (always without a context),
                    PARSE_RETURN_CHUNK_END_REQ once the block reaches the end of the file.
*/
inline rw::core::filesys::Stream::ParseReturnValue UpdateStreamerContext(StreamerContext *context, unsigned int blockSize)
{
    if (context != NULL)
    {
        context->bytesSoFar += blockSize;
        if (context->bytesSoFar >= context->fileLength)
        {
            return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
        }
    }
    return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
}

} // namespace movie
} // namespace rw

#endif // RWMOVIE_UTILS_PARSEUTILS_H
