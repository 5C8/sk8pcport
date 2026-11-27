// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AVIUtils: reader of the AVI (RIFF) container for the movie streamer: the readers of the AVI headers
/// and the streamer's parse and filter functions.
/// The rwmovie_avi library shipped without debug info, so this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions; the Skate 2 and Skate It versions of the file give the order).

#include "rwmovie/utils/aviutils.h"

#include <string.h>

#if defined(EA_PLATFORM_XENON)
#include "endian/big/endian.h"
#else
#include "endian/endian.h"      // the host's byte order (big/ or little/endian.h)
#endif
#include "rwmovie/utils/ccutils.h"
#include "rwmovie/utils/parseutils.h"

namespace rw {
namespace movie {

// Four character codes as they read from the file (first character in the low byte), so they compare with the
// values ReadFOURCC and ReadRIFFChunkHeader return; computed at startup (the compiler folded them into
// initialized data).
const unsigned int AVIUtils::FCC_RIFF = CCUtils::MakeFOURCC('R', 'I', 'F', 'F');
const unsigned int AVIUtils::FCC_AVI = CCUtils::MakeFOURCC('A', 'V', 'I', ' ');
const unsigned int AVIUtils::FCC_AVIX = CCUtils::MakeFOURCC('A', 'V', 'I', 'X');
const unsigned int AVIUtils::FCC_LIST = CCUtils::MakeFOURCC('L', 'I', 'S', 'T');
const unsigned int AVIUtils::FCC_hdrl = CCUtils::MakeFOURCC('h', 'd', 'r', 'l');
const unsigned int AVIUtils::FCC_avih = CCUtils::MakeFOURCC('a', 'v', 'i', 'h');
const unsigned int AVIUtils::FCC_strl = CCUtils::MakeFOURCC('s', 't', 'r', 'l');
const unsigned int AVIUtils::FCC_strh = CCUtils::MakeFOURCC('s', 't', 'r', 'h');
const unsigned int AVIUtils::FCC_strf = CCUtils::MakeFOURCC('s', 't', 'r', 'f');
const unsigned int AVIUtils::FCC_JUNK = CCUtils::MakeFOURCC('J', 'U', 'N', 'K');
const unsigned int AVIUtils::FCC_movi = CCUtils::MakeFOURCC('m', 'o', 'v', 'i');
const unsigned int AVIUtils::FCC_vids = CCUtils::MakeFOURCC('v', 'i', 'd', 's');
const unsigned int AVIUtils::FCC_auds = CCUtils::MakeFOURCC('a', 'u', 'd', 's');
const unsigned int AVIUtils::FCC_txts = CCUtils::MakeFOURCC('t', 'x', 't', 's');
const unsigned int AVIUtils::FCC_idx1 = CCUtils::MakeFOURCC('i', 'd', 'x', '1');

// Two character codes of the "movi" chunks ("00db", "01wb", ...: stream number, then the type), compared with
// the high half of a chunk's four character code.
const unsigned short AVIUtils::TCC_chunkTypeDIBbits = CCUtils::MakeTWOCC('d', 'b');
const unsigned short AVIUtils::TCC_chunkTypeDIBcompressed = CCUtils::MakeTWOCC('d', 'c');
const unsigned short AVIUtils::TCC_chunkTypePALchange = CCUtils::MakeTWOCC('p', 'c');
const unsigned short AVIUtils::TCC_chunkTypeWAVEbytes = CCUtils::MakeTWOCC('w', 'b');

// AVIHeader::flags (AVIF_ of vfw.h)
const unsigned int AVIUtils::AVIHEADERFLAG_HASINDEX = 0x00000010;
const unsigned int AVIUtils::AVIHEADERFLAG_MUSTUSEINDEX = 0x00000020;
const unsigned int AVIUtils::AVIHEADERFLAG_ISINTERLEAVED = 0x00000100;
const unsigned int AVIUtils::AVIHEADERFLAG_WASCAPTUREFILE = 0x00010000;
const unsigned int AVIUtils::AVIHEADERFLAG_COPYRIGHTED = 0x00020000;

// AVIIndexEntry::flags (AVIIF_ of vfw.h)
const unsigned int AVIUtils::AVIINDEXFLAG_LIST = 0x00000001;
const unsigned int AVIUtils::AVIINDEXFLAG_KEYFRAME = 0x00000010;
const unsigned int AVIUtils::AVIINDEXFLAG_FIRSTPART = 0x00000020;
const unsigned int AVIUtils::AVIINDEXFLAG_LASTPART = 0x00000040;
const unsigned int AVIUtils::AVIINDEXFLAG_MIDPART = 0x00000060;
const unsigned int AVIUtils::AVIINDEXFLAG_NOTIME = 0x00000100;
const unsigned int AVIUtils::AVIINDEXFLAG_COMPUSE = 0x0FFF0000;

// BitmapInfoHeader::compression (BI_ of wingdi.h)
const unsigned int AVIUtils::BICOMPRESSION_RGB = 0;
const unsigned int AVIUtils::BICOMPRESSION_RLE8 = 1;
const unsigned int AVIUtils::BICOMPRESSION_RLE4 = 2;
const unsigned int AVIUtils::BICOMPRESSION_BITFIELDS = 3;
const unsigned int AVIUtils::BICOMPRESSION_JPEG = 4;
const unsigned int AVIUtils::BICOMPRESSION_PNG = 5;

/**
  \brief Reads the main AVI header ("avih" chunk data) and converts it from little-endian.
  \param buffer     Read cursor; advanced past the header.
  \param bytesLeft  Bytes left at the cursor; reduced by the header's size.
  \param header     Receives the header.
  \return           False, reading nothing, when the buffer is shorter than the header.
*/
// 0x839D8E08
bool AVIUtils::ReadAVIHeader(void *&buffer, unsigned int &bytesLeft, AVIUtils::AVIHeader &header)
{
    if (bytesLeft >= sizeof(AVIUtils::AVIHeader))
    {
        memcpy(&header, buffer, sizeof(AVIUtils::AVIHeader));
        buffer = static_cast<unsigned char *>(buffer) + sizeof(AVIUtils::AVIHeader);
        bytesLeft -= sizeof(AVIUtils::AVIHeader);

        header.microsecondsPerFrame = EA::Endian::little_endian(header.microsecondsPerFrame);
        header.maxBytesPerSecond = EA::Endian::little_endian(header.maxBytesPerSecond);
        header.paddingGranularity = EA::Endian::little_endian(header.paddingGranularity);
        header.flags = EA::Endian::little_endian(header.flags);
        header.totalFrames = EA::Endian::little_endian(header.totalFrames);
        header.initialFrames = EA::Endian::little_endian(header.initialFrames);
        header.streams = EA::Endian::little_endian(header.streams);
        header.suggestedBufferSize = EA::Endian::little_endian(header.suggestedBufferSize);
        header.width = EA::Endian::little_endian(header.width);
        header.height = EA::Endian::little_endian(header.height);
        header.reserved[0] = EA::Endian::little_endian(header.reserved[0]);
        header.reserved[1] = EA::Endian::little_endian(header.reserved[1]);
        header.reserved[2] = EA::Endian::little_endian(header.reserved[2]);
        header.reserved[3] = EA::Endian::little_endian(header.reserved[3]);
        return true;
    }
    return false;
}

/**
  \brief Reads a stream header ("strh" chunk data) and converts it from little-endian.
  \param buffer        Read cursor; advanced past the header.
  \param bytesLeft     Bytes left at the cursor; reduced by the header's size.
  \param streamHeader  Receives the header.
  \return              False, reading nothing, when the buffer is shorter than the header.
*/
// 0x839D9068
bool AVIUtils::ReadAVIStreamHeader(void *&buffer, unsigned int &bytesLeft, AVIUtils::AVIStreamHeader &streamHeader)
{
    if (bytesLeft >= sizeof(AVIUtils::AVIStreamHeader))
    {
        memcpy(&streamHeader, buffer, sizeof(AVIUtils::AVIStreamHeader));
        buffer = static_cast<unsigned char *>(buffer) + sizeof(AVIUtils::AVIStreamHeader);
        bytesLeft -= sizeof(AVIUtils::AVIStreamHeader);

        streamHeader.fccType = EA::Endian::little_endian(streamHeader.fccType);
        streamHeader.fccHandler = EA::Endian::little_endian(streamHeader.fccHandler);
        streamHeader.flags = EA::Endian::little_endian(streamHeader.flags);
        streamHeader.priority = EA::Endian::little_endian(streamHeader.priority);
        streamHeader.language = EA::Endian::little_endian(streamHeader.language);
        streamHeader.initialFrames = EA::Endian::little_endian(streamHeader.initialFrames);
        streamHeader.scale = EA::Endian::little_endian(streamHeader.scale);
        streamHeader.rate = EA::Endian::little_endian(streamHeader.rate);
        streamHeader.start = EA::Endian::little_endian(streamHeader.start);
        streamHeader.length = EA::Endian::little_endian(streamHeader.length);
        streamHeader.suggestedBufferSize = EA::Endian::little_endian(streamHeader.suggestedBufferSize);
        streamHeader.quality = EA::Endian::little_endian(streamHeader.quality);
        streamHeader.sampleSize = EA::Endian::little_endian(streamHeader.sampleSize);
        streamHeader.frame.x = EA::Endian::little_endian(streamHeader.frame.x);
        streamHeader.frame.y = EA::Endian::little_endian(streamHeader.frame.y);
        streamHeader.frame.width = EA::Endian::little_endian(streamHeader.frame.width);
        streamHeader.frame.height = EA::Endian::little_endian(streamHeader.frame.height);
        return true;
    }
    return false;
}

/**
  \brief Reads the format of a video stream ("strf" chunk data of a "vids" stream) and converts it from
         little-endian.
  \param buffer            Read cursor; advanced past the header.
  \param bytesLeft         Bytes left at the cursor; reduced by the header's size.
  \param bitmapInfoHeader  Receives the format.
  \return                  False, reading nothing, when the buffer is shorter than the header.
*/
// 0x839D92E8
bool AVIUtils::ReadBitmapInfoHeader(void *&buffer, unsigned int &bytesLeft, AVIUtils::BitmapInfoHeader &bitmapInfoHeader)
{
    if (bytesLeft >= sizeof(AVIUtils::BitmapInfoHeader))
    {
        memcpy(&bitmapInfoHeader, buffer, sizeof(AVIUtils::BitmapInfoHeader));
        buffer = static_cast<unsigned char *>(buffer) + sizeof(AVIUtils::BitmapInfoHeader);
        bytesLeft -= sizeof(AVIUtils::BitmapInfoHeader);

        bitmapInfoHeader.size = EA::Endian::little_endian(bitmapInfoHeader.size);
        bitmapInfoHeader.width = EA::Endian::little_endian(bitmapInfoHeader.width);
        bitmapInfoHeader.height = EA::Endian::little_endian(bitmapInfoHeader.height);
        bitmapInfoHeader.planes = EA::Endian::little_endian(bitmapInfoHeader.planes);
        bitmapInfoHeader.bitsPerPixel = EA::Endian::little_endian(bitmapInfoHeader.bitsPerPixel);
        bitmapInfoHeader.compression = EA::Endian::little_endian(bitmapInfoHeader.compression);
        bitmapInfoHeader.sizeImage = EA::Endian::little_endian(bitmapInfoHeader.sizeImage);
        bitmapInfoHeader.xPelsPerMeter = EA::Endian::little_endian(bitmapInfoHeader.xPelsPerMeter);
        bitmapInfoHeader.yPelsPerMeter = EA::Endian::little_endian(bitmapInfoHeader.yPelsPerMeter);
        bitmapInfoHeader.colorsUsed = EA::Endian::little_endian(bitmapInfoHeader.colorsUsed);
        bitmapInfoHeader.colorsImportant = EA::Endian::little_endian(bitmapInfoHeader.colorsImportant);
        return true;
    }
    return false;
}

/**
  \brief Reads the format of an audio stream ("strf" chunk data of an "auds" stream) and the codec data that
         follows it, and converts the format from little-endian.
  \param buffer           Read cursor; advanced past the whole format (formatSize bytes).
  \param bytesLeft        Bytes left at the cursor; reduced likewise.
  \param formatSize       Size of the format in the file (the "strf" chunk size): 16 for a PCMWAVEFORMAT,
                          18 and more for a WAVEFORMATEX with extendedSize bytes of codec data.
  \param waveFormat       Receives the format; extendedSize is 0 for a PCMWAVEFORMAT.
  \param extendedData     Receives the codec data.
  \param extendedDataMax  Size of extendedData: the codec data is cut to it.
  \return                 False, reading nothing, when the buffer is shorter than formatSize or formatSize is
                          shorter than a PCMWAVEFORMAT.
*/
// 0x839D94C0
bool AVIUtils::ReadWaveFormatEx(void *&buffer, unsigned int &bytesLeft, unsigned int formatSize, AVIUtils::WaveFormatEx &waveFormat,
                                unsigned char *extendedData, unsigned int extendedDataMax)
{
    if (bytesLeft < formatSize || formatSize < sizeof(AVIUtils::PCMWaveFormat))
    {
        return false;
    }

    // The binary copies sizeof(BitmapInfoHeader) (40) bytes, more than the format (it overruns waveFormat into
    // whatever follows it, AVIFilterContext::waveFormatExtended, which is read afterwards anyway), and then
    // consumes only the PCMWAVEFORMAT part.
    memcpy(&waveFormat, buffer, sizeof(AVIUtils::BitmapInfoHeader));
    buffer = static_cast<unsigned char *>(buffer) + sizeof(AVIUtils::PCMWaveFormat);
    bytesLeft -= sizeof(AVIUtils::PCMWaveFormat);

    waveFormat.extendedSize = 0;
    waveFormat.formatTag = EA::Endian::little_endian(waveFormat.formatTag);
    waveFormat.channels = EA::Endian::little_endian(waveFormat.channels);
    waveFormat.samplesPerSec = EA::Endian::little_endian(waveFormat.samplesPerSec);
    waveFormat.averageBytesPerSec = EA::Endian::little_endian(waveFormat.averageBytesPerSec);
    waveFormat.blockAlign = EA::Endian::little_endian(waveFormat.blockAlign);
    waveFormat.bitsPerSample = EA::Endian::little_endian(waveFormat.bitsPerSample);

    if (formatSize >= sizeof(AVIUtils::WaveFormatEx_NoPadding))
    {
        // WAVEFORMATEX: the size of the codec data, then the data itself.
        unsigned int extendedBytes = formatSize - sizeof(AVIUtils::WaveFormatEx_NoPadding);

        memcpy(&waveFormat.extendedSize, buffer, sizeof(waveFormat.extendedSize));
        waveFormat.extendedSize = EA::Endian::little_endian(waveFormat.extendedSize);
        buffer = static_cast<unsigned char *>(buffer) + sizeof(waveFormat.extendedSize);
        bytesLeft -= sizeof(waveFormat.extendedSize);

        memcpy(extendedData, buffer, (waveFormat.extendedSize > extendedDataMax) ? extendedDataMax : waveFormat.extendedSize);
        buffer = static_cast<unsigned char *>(buffer) + extendedBytes;
        bytesLeft -= extendedBytes;
    }
    return true;
}

/**
  \brief Parse function of the movie streamer for AVI files: reads the headers (avih, strh, strf) into the
         AVIFilterContext up to the "movi" list, then hands out the "movi" chunks in two blocks each: the
         8-byte chunk header (which marks the pending chunk as video or audio in the filter context), then the
         chunk's data.
  \param pData          The buffered stream data.
  \param datasize       Bytes buffered at pData.
  \param reqid          Request id (unused).
  \param context        StreamerContext of the movie file, or NULL.
  \param filterfunc     Filter that must accept the data before it is parsed, or NULL.
  \param filtercontext  The AVIFilterContext.
  \param blocksize      Receives the size of the block handed out.
  \return               PARSE_RETURN_MORE_DATA_NEEDED, or PARSE_RETURN_CHUNK / PARSE_RETURN_CHUNK_END_REQ with a
                        block (END_REQ also when the headers are invalid or the "idx1" index is reached).
*/
// 0x839D9670
rw::core::filesys::Stream::ParseReturnValue AVIUtils::AVIStreamerParseFunc(void *pData, unsigned int datasize, int reqid, void *context,
                                                                           bool (*filterfunc)(void *, void *), void *filtercontext,
                                                                           unsigned int *blocksize)
{
    StreamerContext *streamerContext = static_cast<StreamerContext *>(context);
    AVIFilterContext *filterContext = static_cast<AVIFilterContext *>(filtercontext);
    void *buffer = pData;
    unsigned int bytesLeft = datasize;

    if (IsStreamerBuffering(streamerContext, datasize) || datasize < sizeof(unsigned int))
    {
        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
    }

    if (filterfunc != NULL && !filterfunc(pData, filtercontext))
    {
        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
    }

    AVIUtils::AVIStreamHeader streamHeader;
    streamHeader.fccType = 0;
    unsigned int streamType = 0;

    if (filterContext->chunkInfo.chunkType == CHUNKTYPE_VIDEO || filterContext->chunkInfo.chunkType == CHUNKTYPE_AUDIO)
    {
        // The data of the chunk whose header went out last.
        if (datasize < filterContext->chunkInfo.chunkSize)
        {
            return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
        }
        *blocksize = filterContext->chunkInfo.chunkSize;
        filterContext->chunkInfo.Reset();
        return UpdateStreamerContext(streamerContext, *blocksize);
    }

    while (bytesLeft >= sizeof(RIFFUtils::RIFFChunkHeader))
    {
        RIFFUtils::RIFFChunkHeader chunkHeader;
        ReadRIFFChunkHeader(buffer, bytesLeft, chunkHeader);

        if (chunkHeader.fourCC == FCC_RIFF || chunkHeader.fourCC == FCC_LIST)
        {
            // A list: descend into it; the "movi" list holds the stream data.
            if (bytesLeft < sizeof(unsigned int))
            {
                return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
            }
            unsigned int listType;
            ReadFOURCC(buffer, bytesLeft, listType);
            if (listType == FCC_movi)
            {
                *blocksize = datasize - bytesLeft;
                return UpdateStreamerContext(streamerContext, *blocksize);
            }
        }
        else
        {
            if (chunkHeader.fourCC == FCC_idx1)
            {
                return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
            }

            // Chunk data is padded to an even size.
            unsigned int paddedSize = (chunkHeader.size + 1) & ~1u;
            if (bytesLeft < paddedSize)
            {
                return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
            }

            unsigned short chunkType = CCUtils::GetStreamID(chunkHeader.fourCC);
            if (chunkType == TCC_chunkTypeDIBbits || chunkType == TCC_chunkTypeDIBcompressed)
            {
                filterContext->chunkInfo.chunkType = CHUNKTYPE_VIDEO;
                filterContext->chunkInfo.chunkSize = paddedSize;
                *blocksize = sizeof(RIFFUtils::RIFFChunkHeader);
                return UpdateStreamerContext(streamerContext, *blocksize);
            }
            if (chunkType == TCC_chunkTypeWAVEbytes)
            {
                filterContext->chunkInfo.chunkType = CHUNKTYPE_AUDIO;
                filterContext->chunkInfo.chunkSize = paddedSize;
                *blocksize = sizeof(RIFFUtils::RIFFChunkHeader);
                return UpdateStreamerContext(streamerContext, *blocksize);
            }

            if (chunkHeader.fourCC == FCC_avih)
            {
                if (!ReadAVIHeader(buffer, bytesLeft, filterContext->header))
                {
                    return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
                }
            }
            else if (chunkHeader.fourCC == FCC_strh)
            {
                if (!ReadAVIStreamHeader(buffer, bytesLeft, streamHeader))
                {
                    return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
                }
                // The "strf" chunk that follows is the format of this stream.
                streamType = streamHeader.fccType;
                if (streamType == FCC_vids)
                {
                    memcpy(&filterContext->vidsStreamHeader, &streamHeader, sizeof(AVIUtils::AVIStreamHeader));
                    filterContext->hasVideo = true;
                }
                else if (streamType == FCC_auds)
                {
                    memcpy(&filterContext->audsStreamHeader, &streamHeader, sizeof(AVIUtils::AVIStreamHeader));
                    filterContext->hasAudio = true;
                }
            }
            else if (chunkHeader.fourCC == FCC_strf)
            {
                if (streamType == FCC_vids)
                {
                    if (!ReadBitmapInfoHeader(buffer, bytesLeft, filterContext->bitmapInfoHeader))
                    {
                        return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
                    }
                }
                else if (streamType == FCC_auds)
                {
                    if (!ReadWaveFormatEx(buffer, bytesLeft, chunkHeader.size, filterContext->waveFormatEx,
                                          filterContext->waveFormatExtended, AVIFilterContext::waveFormatExtendedMax))
                    {
                        return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
                    }
                }
            }
            else
            {
                // Any other chunk (JUNK, ...) is skipped.
                buffer = static_cast<unsigned char *>(buffer) + paddedSize;
                bytesLeft -= paddedSize;
            }
        }
    }
    return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
}

/**
  \brief Filter of the video stream: accepts the data while the pending chunk is a video chunk.
  \param pData          The buffered stream data (unused).
  \param filtercontext  The AVIFilterContext.
  \return               True for a video chunk.
*/
// 0x839D8D10
bool AVIUtils::AVIStreamerVideoFilterFunc(void *pData, void *filtercontext)
{
    return static_cast<AVIFilterContext *>(filtercontext)->chunkInfo.chunkType == CHUNKTYPE_VIDEO;
}

/**
  \brief Filter of the audio stream: accepts the data while the pending chunk is an audio chunk.
  \param pData          The buffered stream data (unused).
  \param filtercontext  The AVIFilterContext.
  \return               True for an audio chunk.
*/
// 0x839D8D28
bool AVIUtils::AVIStreamerAudioFilterFunc(void *pData, void *filtercontext)
{
    return static_cast<AVIFilterContext *>(filtercontext)->chunkInfo.chunkType == CHUNKTYPE_AUDIO;
}

/**
  \brief Filter of the header stream: accepts the data when it starts with the RIFF header or a video or audio
         chunk of the "movi" list, and then clears the pending chunk.
  \param pData          The buffered stream data.
  \param filtercontext  The AVIFilterContext.
  \return               True when the data starts with one of those chunks.
*/
// 0x839D8D40
bool AVIUtils::AVIStreamerHeaderFilterFunc(void *pData, void *filtercontext)
{
    unsigned int bytesLeft = sizeof(unsigned int);
    unsigned int fourCC;

    if (ReadFOURCC(pData, bytesLeft, fourCC))
    {
        unsigned short chunkType = CCUtils::GetStreamID(fourCC);
        if (fourCC == FCC_RIFF || chunkType == TCC_chunkTypeDIBbits || chunkType == TCC_chunkTypeDIBcompressed ||
            chunkType == TCC_chunkTypeWAVEbytes)
        {
            static_cast<AVIFilterContext *>(filtercontext)->chunkInfo.Reset();
            return true;
        }
    }
    return false;
}

} // namespace movie
} // namespace rw
