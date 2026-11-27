// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::EAChunkUtils: parser of EA chunk movie streams for the movie streamer (the parse function, the
/// video header reader and the chunk filter functions).
/// The rwmovie_eachunk library shipped without debug info, so this file was rebuilt from the binary (layout, names
/// of locals are reconstructions; the asserts sit on the lines the binary passes; parameter names follow the Skate 2
/// version of the parser, rwmovie 3.01.01 ContainerParser_EAChunk).

#include "rwmovie/utils/eachunkutils.h"

#include <string.h>

#include "eaassert/eaassert.h"
#if defined(EA_PLATFORM_XENON)
#include "endian/big/endian.h"
#else
#include "endian/endian.h"      // the host's byte order (big/ or little/endian.h)
#endif
#include "rwmovie/utils/parseutils.h"

namespace rw {
namespace movie {

// Counts a block against the movie file and tells whether it ends the stream (defined at the end of this file).
__forceinline bool UpdateStreamerContext(StreamerContext *streamContext, unsigned int size, bool doFccCheck, unsigned int fourCC);

/**
  \brief Parse function of the movie streamer for EA chunk movies. Each chunk is 8 bytes of header (four
         character code, little-endian size including the header) and its data. The video header chunk ("MVhd")
         is handed over whole after reading it (and looking ahead up to three video chunks for an audio chunk);
         of a video ("MV", "MP"), subtitle or "DATA" chunk only the header is handed over and the chunk is kept
         pending, so the next call hands over its data; any other chunk is handed over whole.
         Data the reading stream's filter does not accept is not handed over. The header stream's filters
         (EAChunkStreamerHeaderFilterFunc, EAChunkStreamerSubtitleHeaderFilterFunc) clear the pending chunk; the
         audio filter (EAChunkStreamerAudioFilterFunc) makes an audio chunk pending itself, whole.
         The stream end marker check (the context's streamEnd) is made for the chunks parsed here, not for the
         data of a pending chunk; after the video header it tests the last chunk the look-ahead reached, which
         is the binary's behavior, kept.
         A video, subtitle or data chunk makes chunkInfo the pending chunk (type, and size without the header).
  \param pData         The buffered stream data.
  \param dataSize       Bytes buffered.
  \param reqId          The streamer request (unused).
  \param context        The StreamerContext, or NULL.
  \param filterFunc     The filter of the reading stream, or NULL: no data is handed over unless it accepts it.
  \param filterContext  The EAChunkFilterContext.
  \param chunkSize      Receives the size of the block handed over.
  \return               PARSE_RETURN_MORE_DATA_NEEDED, PARSE_RETURN_CHUNK, or PARSE_RETURN_CHUNK_END_REQ once
                        the block reaches the end of the file (or the stream end marker chunk).
*/
// 0x839DBBB0
rw::core::filesys::Stream::ParseReturnValue EAChunkUtils::EAChunkStreamerParseFunc(void *pData, unsigned int dataSize, int reqId,
                                                                                   void *context, bool (*filterFunc)(void *, void *),
                                                                                   void *filterContext, unsigned int *chunkSize)
{
    StreamerContext *streamerContext = static_cast<StreamerContext *>(context);
    EAChunkFilterContext *chunkFilterContext = static_cast<EAChunkFilterContext *>(filterContext);
    // pData and dataSize double as the read cursor of the video header: ReadEAChunkVideoHeader advances them
    // past it (nothing after that reads them as the whole buffer).

    if (dataSize >= 8 && (filterFunc == NULL || filterFunc(pData, filterContext)))
    {
        ChunkType pendingType = chunkFilterContext->chunkInfo.chunkType;
        if (pendingType == CHUNKTYPE_VIDEO || pendingType == CHUNKTYPE_AUDIO || pendingType == CHUNKTYPE_SUBTITLE ||
            pendingType == CHUNKTYPE_DATA)
        {
            // The data of the chunk whose header went out last.
            if (dataSize >= chunkFilterContext->chunkInfo.chunkSize)
            {
                *chunkSize = chunkFilterContext->chunkInfo.chunkSize;
                chunkFilterContext->chunkInfo.Reset();
                return UpdateStreamerContext(streamerContext, *chunkSize, false, 0) ? rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ
                                                                                    : rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
            }
        }
        else
        {
            const char *chunk = static_cast<const char *>(pData);
            unsigned int size = EA::Endian::little_endian(reinterpret_cast<const unsigned int *>(chunk)[1]);
            EA_ASSERT_MSG((size & 0xff000000)==0, "Invalid chunk size\n");

            EAChunkParseData *parseData = chunkFilterContext->parseData;

            EA_ASSERT_MSG(parseData != NULL, "Parse data is null\n");

            if (chunk[0] == 'M' && chunk[1] == 'V' && chunk[2] == 'h' && chunk[3] == 'd')
            {
                // The video header chunk.
                if (dataSize < size)
                {
                    return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
                }
                ReadEAChunkVideoHeader(pData, dataSize, parseData->videoHeader);
                parseData->hasVideo = true;

                // Look at the chunks after the header, up to the third video chunk, for an audio chunk ("SC"),
                // walking on with pData and dataSize. The stream end check below then tests the last chunk looked
                // at, not the header chunk (binary behavior, kept); nothing reads pData and dataSize as
                // the whole buffer after this point.
                unsigned int nextSize = 0;
                unsigned int numVideoChunks = 0;
                while (!parseData->hasAudio && numVideoChunks < 3)
                {
                    if (dataSize < nextSize)
                    {
                        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
                    }
                    dataSize -= nextSize;
                    pData = static_cast<char *>(pData) + nextSize;
                    if (dataSize < 8)
                    {
                        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
                    }
                    chunk = static_cast<const char *>(pData);
                    nextSize = EA::Endian::little_endian(reinterpret_cast<const unsigned int *>(chunk)[1]);
                    if ((chunk[0] == 'M' && chunk[1] == 'V') || (chunk[0] == 'M' && chunk[1] == 'P'))
                    {
                        ++numVideoChunks;
                    }
                    else if (chunk[0] == 'S' && chunk[1] == 'C')
                    {
                        parseData->hasAudio = true;
                    }
                }
            }
            else
            {
                const char *subtitleTag = static_cast<const char *>(parseData->subtitleFilterContext);
                if ((chunk[0] == 'M' && chunk[1] == 'V') || (chunk[0] == 'M' && chunk[1] == 'P'))
                {
                    chunkFilterContext->chunkInfo.chunkType = CHUNKTYPE_VIDEO;
                }
                else if (subtitleTag != NULL && chunk[0] == subtitleTag[0] && chunk[1] == subtitleTag[1] &&
                         chunk[2] == subtitleTag[2] && chunk[3] == subtitleTag[3])
                {
                    chunkFilterContext->chunkInfo.chunkType = CHUNKTYPE_SUBTITLE;
                }
                else if (chunk[0] == 'D' && chunk[1] == 'A' && chunk[2] == 'T' && chunk[3] == 'A')
                {
                    chunkFilterContext->chunkInfo.chunkType = CHUNKTYPE_DATA;
                }

                if (chunkFilterContext->chunkInfo.chunkType != CHUNKTYPE_UNKNOWN)
                {
                    // Hand over the header only; the data follows as a pending chunk.
                    chunkFilterContext->chunkInfo.chunkSize = size - 8;
                    size = 8;
                }
                else
                {
                    // Any other chunk is handed over whole.
                    chunkFilterContext->chunkInfo.chunkSize = 0;
                    if (dataSize < size)
                    {
                        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
                    }
                }
            }

            *chunkSize = size;
            return UpdateStreamerContext(streamerContext, size, true, *reinterpret_cast<const unsigned int *>(chunk))
                       ? rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ
                       : rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
        }
    }
    return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
}

/**
  \brief Filter of the video stream: accepts the data while the pending chunk is a video chunk.
  \param pData          The buffered stream data (unused).
  \param filterContext  The EAChunkFilterContext.
  \return               True for a video chunk.
*/
// 0x839DB830
bool EAChunkUtils::EAChunkStreamerVideoFilterFunc(void *pData, void *filterContext)
{
    return static_cast<EAChunkFilterContext *>(filterContext)->chunkInfo.chunkType == CHUNKTYPE_VIDEO;
}

/**
  \brief Filter of the audio stream: accepts an audio chunk ("SC"), which becomes the pending chunk with its full
         size (header included), so the parse function hands the whole chunk over; records that there is audio.
  \param pData         The buffered stream data.
  \param filterContext  The EAChunkFilterContext.
  \return               True when the data starts with an audio chunk.
*/
// 0x839DB848
bool EAChunkUtils::EAChunkStreamerAudioFilterFunc(void *pData, void *filterContext)
{
    EAChunkFilterContext *chunkFilterContext = static_cast<EAChunkFilterContext *>(filterContext);
    EAChunkParseData *parseData = chunkFilterContext->parseData;

    EA_ASSERT_MSG(parseData != NULL, "Parse data is null\n");

    const char *chunk = static_cast<const char *>(pData);
    if (chunk[0] == 'S' && chunk[1] == 'C')
    {
        chunkFilterContext->chunkInfo.chunkType = CHUNKTYPE_AUDIO;
        chunkFilterContext->chunkInfo.chunkSize = EA::Endian::little_endian(reinterpret_cast<const unsigned int *>(chunk)[1]);
        parseData->hasAudio = true;
        return true;
    }
    return false;
}

/**
  \brief Filter of the subtitle stream: accepts the data while the pending chunk is a subtitle chunk.
  \param pData          The buffered stream data (unused).
  \param filterContext  The EAChunkFilterContext.
  \return               True for a subtitle chunk.
*/
// 0x839DB910
bool EAChunkUtils::EAChunkStreamerSubtitleFilterFunc(void *pData, void *filterContext)
{
    return static_cast<EAChunkFilterContext *>(filterContext)->chunkInfo.chunkType == CHUNKTYPE_SUBTITLE;
}

/**
  \brief Filter of the data stream: accepts the data while the pending chunk is a "DATA" chunk.
  \param pData          The buffered stream data (unused).
  \param filterContext  The EAChunkFilterContext.
  \return               True for a data chunk.
*/
// 0x839DB928
bool EAChunkUtils::EAChunkStreamerDataFilterFunc(void *pData, void *filterContext)
{
    return static_cast<EAChunkFilterContext *>(filterContext)->chunkInfo.chunkType == CHUNKTYPE_DATA;
}

/**
  \brief Filter of the header stream: accepts the data when it starts with a video ("MV", "MP") or "DATA" chunk,
         and then clears the pending chunk.
  \param pData          The buffered stream data.
  \param filterContext  The EAChunkFilterContext.
  \return               True when the data starts with one of those chunks.
*/
// 0x839DB940
bool EAChunkUtils::EAChunkStreamerHeaderFilterFunc(void *pData, void *filterContext)
{
    const char *chunk = static_cast<const char *>(pData);
    if ((chunk[0] == 'M' && chunk[1] == 'V') || (chunk[0] == 'M' && chunk[1] == 'P') ||
        (chunk[0] == 'D' && chunk[1] == 'A' && chunk[2] == 'T' && chunk[3] == 'A'))
    {
        static_cast<EAChunkFilterContext *>(filterContext)->chunkInfo.Reset();
        return true;
    }
    return false;
}

/**
  \brief Filter of the subtitle header stream: accepts the data when it starts with a chunk of the subtitle
         four character code (the parse data's subtitle filter context), and then clears the pending chunk.
  \param pData          The buffered stream data.
  \param filterContext  The EAChunkFilterContext.
  \return               True when the data starts with a subtitle chunk.
*/
// 0x839DB9B8
bool EAChunkUtils::EAChunkStreamerSubtitleHeaderFilterFunc(void *pData, void *filterContext)
{
    EAChunkFilterContext *chunkFilterContext = static_cast<EAChunkFilterContext *>(filterContext);
    const char *chunk = static_cast<const char *>(pData);
    const char *subtitleTag = static_cast<const char *>(chunkFilterContext->parseData->subtitleFilterContext);
    if (subtitleTag != NULL && chunk[0] == subtitleTag[0] && chunk[1] == subtitleTag[1] && chunk[2] == subtitleTag[2] &&
        chunk[3] == subtitleTag[3])
    {
        chunkFilterContext->chunkInfo.Reset();
        return true;
    }
    return false;
}

/**
  \brief Reads the video header chunk (32 bytes, little-endian values) and advances the read cursor.
  \param buffer     The read cursor.
  \param bytesLeft  Bytes left at the cursor.
  \param header     Receives the header.
  \return           False, reading nothing, when fewer than 32 bytes are left.
*/
// 0x839DBA28
bool EAChunkUtils::ReadEAChunkVideoHeader(void *&buffer, unsigned int &bytesLeft, EAChunkUtils::EAChunkVideoHeader &header)
{
    if (bytesLeft >= sizeof(EAChunkUtils::EAChunkVideoHeader))
    {
        memcpy(&header, buffer, sizeof(EAChunkUtils::EAChunkVideoHeader));
        buffer = static_cast<unsigned char *>(buffer) + sizeof(EAChunkUtils::EAChunkVideoHeader);
        bytesLeft -= sizeof(EAChunkUtils::EAChunkVideoHeader);

        header.type = EA::Endian::little_endian(header.type);
        header.size = EA::Endian::little_endian(header.size);
        header.fccCompressor = EA::Endian::little_endian(header.fccCompressor);
        header.width = EA::Endian::little_endian(header.width);
        header.height = EA::Endian::little_endian(header.height);
        header.totalFrames = EA::Endian::little_endian(header.totalFrames);
        header.suggestedBufferSize = EA::Endian::little_endian(header.suggestedBufferSize);
        header.fpsNumerator = EA::Endian::little_endian(header.fpsNumerator);
        header.fpsDenominator = EA::Endian::little_endian(header.fpsDenominator);
        return true;
    }
    return false;
}

/**
  \brief Counts a block the parse function hands to the streamer against the movie file. Not in the binary
         (inlined by EAChunkStreamerParseFunc): a reconstruction after the Skate 2 parser's member of this name
         (rwmovie 3.01.01 ContainerParser_EAChunk::UpdateStreamerContext, same parameters). __forceinline: a
         plain inline is not inlined there. Defined last, which makes the compiler emit the parse function after
         the other functions of the file, at the binary's position.
  \param streamContext  Streamer context of the movie file, or NULL.
  \param size           Size of the block in bytes.
  \param doFccCheck     Also end at the stream end marker: a chunk whose four character code (as stored) equals
                        the first four bytes at the context's streamEnd.
  \param fourCC         The four character code of the chunk, as stored.
  \return               True once the block reaches the end of the file (or the end marker).
*/
__forceinline bool UpdateStreamerContext(StreamerContext *streamContext, unsigned int size, bool doFccCheck, unsigned int fourCC)
{
    if (streamContext != NULL)
    {
        streamContext->bytesSoFar += size;
        if (streamContext->bytesSoFar >= streamContext->fileLength)
        {
            return true;
        }
        if (doFccCheck && streamContext->streamEnd != NULL && fourCC == *reinterpret_cast<unsigned int *>(streamContext->streamEnd))
        {
            return true;
        }
    }
    return false;
}

} // namespace movie
} // namespace rw
