// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AVIUtils: reader of the AVI (RIFF) container for the movie streamer, with the structures of its headers.

#ifndef RWMOVIE_UTILS_AVIUTILS_H
#define RWMOVIE_UTILS_AVIUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "riffutils.h"
#include "rw/core/filesys/stream.h"
#include "rwmovie/renderable.h"

namespace rw {
namespace movie {

/// Static helpers of the AVI reader. AVIStreamerParseFunc is the parse function of the movie's rw::core::filesys::Stream:
/// it reads the headers up to the "movi" list into an AVIFilterContext (main header "avih", the "strh" and "strf" of the
/// video and of the audio stream), then returns the video ("db"/"dc") and audio ("wb") chunks in two steps: the 8 byte
/// chunk header, which stores the chunk's type and size in the context, then the data. The video and audio filter
/// functions accept data when the pending chunk in the context is CHUNKTYPE_VIDEO or CHUNKTYPE_AUDIO; the header filter
/// accepts data that starts with "RIFF" or with a video or audio chunk tag and clears the pending chunk. The Read functions
/// copy a header from the buffer, byte-swap it from the file's little-endian order, advance the cursor and the bytes
/// left, and return false (changing nothing) when the buffer is too short. FCC_ and TCC_ are the four character codes
/// and chunk tags of the format, AVIHEADERFLAG_ and AVIINDEXFLAG_ the flag bits of the main header and of the index
/// entries, BICOMPRESSION_ the bitmap compression codes.
class AVIUtils : public RIFFUtils
{
public:
    /// Main header of the AVI ("avih" chunk, 56 bytes in the file).
    struct AVIHeader
    {
        unsigned int microsecondsPerFrame;
        unsigned int maxBytesPerSecond;
        unsigned int paddingGranularity;
        unsigned int flags;
        unsigned int totalFrames;
        unsigned int initialFrames;
        unsigned int streams;
        unsigned int suggestedBufferSize;
        unsigned int width;
        unsigned int height;
        unsigned int reserved[4];
    };

    /// Rectangle of a stream within the movie frame.
    struct AVIRect
    {
        unsigned short x;
        unsigned short y;
        unsigned short width;
        unsigned short height;
    };

    /// Header of one stream ("strh" chunk): type "vids" or "auds", codec, time scale and rate, length in frames or samples.
    struct AVIStreamHeader
    {
        unsigned int fccType;
        unsigned int fccHandler;
        unsigned int flags;
        unsigned short priority;
        unsigned short language;
        unsigned int initialFrames;
        unsigned int scale;
        unsigned int rate;
        unsigned int start;
        unsigned int length;
        unsigned int suggestedBufferSize;
        unsigned int quality;
        unsigned int sampleSize;
        AVIUtils::AVIRect frame;
    };

    /// Entry of the "idx1" index: chunk tag, flags (AVIINDEXFLAG_), offset and length of the chunk.
    struct AVIIndexEntry
    {
        unsigned int chunkID;
        unsigned int flags;
        unsigned int chunkOffset;
        unsigned int chunkLength;
    };

    /// Video stream format ("strf" chunk of a "vids" stream), the BITMAPINFOHEADER of Windows.
    struct BitmapInfoHeader
    {
        unsigned int size;
        unsigned int width;
        unsigned int height;
        unsigned short planes;
        unsigned short bitsPerPixel;
        unsigned int compression;
        unsigned int sizeImage;
        unsigned int xPelsPerMeter;
        unsigned int yPelsPerMeter;
        unsigned int colorsUsed;
        unsigned int colorsImportant;
    };

    /// The PCM wave format of Windows (PCMWAVEFORMAT without its WAVEFORMAT base).
    struct PCMWaveFormat
    {
        unsigned short formatTag;
        unsigned short channels;
        unsigned int samplesPerSec;
        unsigned int averageBytesPerSec;
        unsigned short blockAlign;
        unsigned short bitsPerSample;
    };

    /// Audio stream format ("strf" chunk of an "auds" stream), the WAVEFORMATEX of Windows; extendedSize bytes of codec data follow it in the file.
    struct WaveFormatEx
    {
        unsigned short formatTag;
        unsigned short channels;
        unsigned int samplesPerSec;
        unsigned int averageBytesPerSec;
        unsigned short blockAlign;
        unsigned short bitsPerSample;
        unsigned short extendedSize;
    };

    /// WaveFormatEx as it is laid out in the file: byte arrays without padding (18 bytes).
    struct WaveFormatEx_NoPadding
    {
        unsigned char formatTag[2];
        unsigned char channels[2];
        unsigned char samplesPerSec[4];
        unsigned char averageBytesPerSec[4];
        unsigned char blockAlign[2];
        unsigned char bitsPerSample[2];
        unsigned char extendedSize[2];
    };

    /// Filter context of the AVI streamer (304 bytes): the chunk the filters look at, the headers read so far, the
    /// codec data that follows the audio format (at most waveFormatExtendedMax bytes) and which streams were found.
    struct AVIFilterContext
    {
        ChunkInfo chunkInfo;
        AVIUtils::AVIHeader header;
        AVIUtils::AVIStreamHeader vidsStreamHeader;
        AVIUtils::AVIStreamHeader audsStreamHeader;
        AVIUtils::BitmapInfoHeader bitmapInfoHeader;
        AVIUtils::WaveFormatEx waveFormatEx;
        static const unsigned int waveFormatExtendedMax = 64;
        unsigned char waveFormatExtended[64];
        bool hasVideo;
        bool hasAudio;

        // 0x839CDA88 (out-of-line copy in rwmovie movieplayer.obj)
        AVIFilterContext()
        : hasVideo(false),
          hasAudio(false)
        {
        }
    };

    static const unsigned int FCC_RIFF;
    static const unsigned int FCC_AVI;
    static const unsigned int FCC_AVIX;
    static const unsigned int FCC_LIST;
    static const unsigned int FCC_hdrl;
    static const unsigned int FCC_avih;
    static const unsigned int FCC_strl;
    static const unsigned int FCC_strh;
    static const unsigned int FCC_strf;
    static const unsigned int FCC_JUNK;
    static const unsigned int FCC_movi;
    static const unsigned int FCC_vids;
    static const unsigned int FCC_auds;
    static const unsigned int FCC_txts;
    static const unsigned int FCC_idx1;
    static const unsigned short TCC_chunkTypeDIBbits;
    static const unsigned short TCC_chunkTypeDIBcompressed;
    static const unsigned short TCC_chunkTypePALchange;
    static const unsigned short TCC_chunkTypeWAVEbytes;
    static const unsigned int AVIHEADERFLAG_HASINDEX;
    static const unsigned int AVIHEADERFLAG_MUSTUSEINDEX;
    static const unsigned int AVIHEADERFLAG_ISINTERLEAVED;
    static const unsigned int AVIHEADERFLAG_WASCAPTUREFILE;
    static const unsigned int AVIHEADERFLAG_COPYRIGHTED;
    static const unsigned int AVIINDEXFLAG_LIST;
    static const unsigned int AVIINDEXFLAG_KEYFRAME;
    static const unsigned int AVIINDEXFLAG_FIRSTPART;
    static const unsigned int AVIINDEXFLAG_LASTPART;
    static const unsigned int AVIINDEXFLAG_MIDPART;
    static const unsigned int AVIINDEXFLAG_NOTIME;
    static const unsigned int AVIINDEXFLAG_COMPUSE;
    static const unsigned int BICOMPRESSION_RGB;
    static const unsigned int BICOMPRESSION_RLE8;
    static const unsigned int BICOMPRESSION_RLE4;
    static const unsigned int BICOMPRESSION_BITFIELDS;
    static const unsigned int BICOMPRESSION_JPEG;
    static const unsigned int BICOMPRESSION_PNG;

    static rw::core::filesys::Stream::ParseReturnValue AVIStreamerParseFunc(void *pData, unsigned int datasize, int reqid, void *context, bool (*filterfunc)(void *, void *), void *filtercontext, unsigned int *blocksize);

    static bool AVIStreamerVideoFilterFunc(void *pData, void *filtercontext);

    static bool AVIStreamerAudioFilterFunc(void *pData, void *filtercontext);

    static bool AVIStreamerHeaderFilterFunc(void *pData, void *filtercontext);

    static bool ReadAVIHeader(void *&buffer, unsigned int &bytesLeft, AVIUtils::AVIHeader &header);

    static bool ReadAVIStreamHeader(void *&buffer, unsigned int &bytesLeft, AVIUtils::AVIStreamHeader &header);

    static bool ReadBitmapInfoHeader(void *&buffer, unsigned int &bytesLeft, AVIUtils::BitmapInfoHeader &header);

    static bool ReadWaveFormatEx(void *&buffer, unsigned int &bytesLeft, unsigned int chunkSize, AVIUtils::WaveFormatEx &format, unsigned char *extended, unsigned int extendedMax);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_UTILS_AVIUTILS_H
