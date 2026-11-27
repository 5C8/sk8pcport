// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieEncoder_Flv: writes the frames of a VP6 video encoder and the blocks of an audio encoder as an
/// FLV (Flash video) file: the header, the onMetaData script tag and the audio and video tags.
/// The rwmovie_flv library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines 100, 101, 124 and 125, hence the compact accessors; definition order from Skate 2's lines).

#include "rwmovie/encoders/movieencoder_flv.h"
#include <string.h>
#include "eaassert/eaassert.h"
#include "rwmovie/utils/ccutils.h"

namespace rw {
namespace movie {

// 0x839DD478
MovieEncoder_Flv::MovieEncoder_Flv()
    : mAllocator(NULL), mEncodedDataCallback(NULL), mEncodingErrorCallback(NULL), mDataCallbackUserData(NULL), mErrorCallbackUserData(NULL), mVideoEncoder(NULL),
      mAudioEncoder(NULL), mVideoFormat(FLVUtils::FLVVIDEOFORMAT_UNKNOWN), mAudioFormat(FLVUtils::FLVSOUNDFORMAT_UNKNOWN), mWriteOrigin(IMovieEncoder::DATAWRITEORIGIN_END), mFrameCount(0)
{
}

// 0x839DBFF0
MovieEncoder_Flv::~MovieEncoder_Flv() {}

/// \brief Takes the allocator and the FLV codec codes of the encoders set before (VP6 video; PCM or ADPCM audio).
// 0x839DC000
void MovieEncoder_Flv::Init(EA::Allocator::ICoreAllocator *allocator)
{
    mAllocator = allocator;
    if (mVideoEncoder->GetFormatFOURCC() == CCUtils::MakeFOURCC('V', 'P', '6', '0'))
    {
        mVideoFormat = FLVUtils::FLVVIDEOFORMAT_VP6;
    }
    if (mAudioEncoder != NULL)
    {
        if (mAudioEncoder->GetFormatFOURCC() == CCUtils::MakeFOURCC('r', 'a', 'w', ' '))
        {
            mAudioFormat = FLVUtils::FLVSOUNDFORMAT_PCM;
        }
        else if (mAudioEncoder->GetFormatFOURCC() == CCUtils::MakeFOURCC('f', 'l', 'v', 0x11))
        {
            mAudioFormat = FLVUtils::FLVSOUNDFORMAT_ADPCM;
        }
    }
}

// 0x839DC0B8
void MovieEncoder_Flv::Shutdown() {}

// 0x839DC0C0
void MovieEncoder_Flv::SetEncodedDataCallback(void (*callback)(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *), void *userData)
{
    mEncodedDataCallback = callback; mDataCallbackUserData = userData;
}

// 0x839DC0D0
void (*MovieEncoder_Flv::GetEncodedDataCallback())(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *) { return mEncodedDataCallback; }

// 0x839DC0D8
void MovieEncoder_Flv::SetEncodingErrorCallback(void (*callback)(char *, void *), void *userData)
{
    mEncodingErrorCallback = callback; mErrorCallbackUserData = userData;
}

// 0x839DC0E8
void (*MovieEncoder_Flv::GetEncodingErrorCallback())(char *, void *) { return mEncodingErrorCallback; }

// 0x839DD508
void MovieEncoder_Flv::SetVideoEncoder(IVideoEncoder *videoEncoder)
{
    mVideoEncoder = videoEncoder;
    if (videoEncoder != NULL)
    {
        videoEncoder->SetEncodedDataCallback(EncodeVideoData, this);
    }
}

// 0x839DC0F0
IVideoEncoder *MovieEncoder_Flv::GetVideoEncoder() { return mVideoEncoder; }

// 0x839DD540
void MovieEncoder_Flv::SetAudioEncoder(IAudioEncoder *audioEncoder)
{
    mAudioEncoder = audioEncoder;
    if (audioEncoder != NULL)
    {
        audioEncoder->SetEncodedDataCallback(EncodeAudioData, this);
    }
}

// 0x839DC0F8
IAudioEncoder *MovieEncoder_Flv::GetAudioEncoder() { return mAudioEncoder; }

/// \brief Starts a file: starts the encoders, takes the tag durations from the rates and writes the header.
// 0x839DD098
void MovieEncoder_Flv::BeginEncoding()
{
    EA_ASSERT_MSG(mAllocator != NULL, "Allocator can not be null.");
    EA_ASSERT_MSG(mVideoEncoder != NULL, "Video encoder can not be null.");
    mVideoEncoder->BeginEncoding();
    if (mAudioEncoder != NULL)
    {
        mAudioEncoder->BeginEncoding();
    }
    mWriteOrigin = IMovieEncoder::DATAWRITEORIGIN_END;
    mMillisecondsPerFrame = 1000.0 / mVideoEncoder->GetFramesPerSecond();
    if (mAudioEncoder != NULL)
    {
        mMillisecondsPerSample = 1000.0 / mAudioEncoder->GetSamplesPerSecond();
    }
    mCurrentVideoTimeStamp = 0.0;
    mFrameCount = 0;
    mCurrentAudioTimeStamp = 0.0;
    mPreviousTagSize = 0;
    WriteHeader();
}

/// \brief Ends the file: ends the encoders and rewrites the header at the start with the final duration.
// 0x839DD220
void MovieEncoder_Flv::EndEncoding()
{
    EA_ASSERT_MSG(mAllocator != NULL, "Allocator can not be null.");
    EA_ASSERT_MSG(mVideoEncoder != NULL, "Video encoder can not be null.");

    if (mAudioEncoder != NULL)
    {
        mAudioEncoder->EndEncoding();
    }
    mVideoEncoder->EndEncoding();

    mCurrentVideoTimeStamp = 0.0;
    mWriteOrigin = IMovieEncoder::DATAWRITEORIGIN_START;
    mCurrentAudioTimeStamp = 0.0;
    mPreviousTagSize = 0;
    WriteHeader();
}

/**
  \brief Tells which data the encoder wants next: always a video frame (audio is added as it comes).
*/
// 0x839DC100
IMovieEncoder::DataExpected MovieEncoder_Flv::NextDataExpected()
{
    return DATAEXPECTED_VIDEOFRAME;
}

/**
  \brief Encodes audio samples.
  \param audioSamples  The samples.
*/
// 0x839DC108
void MovieEncoder_Flv::AddAudioSamples(AudioSamples &audioSamples)
{
    if (mAudioEncoder != NULL)
    {
        mAudioEncoder->Encode(audioSamples);
    }
}

/**
  \brief Encodes a video frame turned upside down (FLV frames are stored bottom-up from the encoder's view).
  \param videoFrame  The frame.
*/
// 0x839DC130
void MovieEncoder_Flv::AddVideoFrame(VideoFrame &videoFrame)
{
    if (mVideoEncoder != NULL)
    {
        VideoFrame flippedFrame;
        flippedFrame.width = videoFrame.width;
        flippedFrame.height = videoFrame.height;
        flippedFrame.stride = -videoFrame.stride;
        flippedFrame.pixels = reinterpret_cast<ARGB32 *>(reinterpret_cast<unsigned char *>(videoFrame.pixels) + (videoFrame.height - 1) * videoFrame.stride);
        mVideoEncoder->Encode(flippedFrame);
        ++mFrameCount;
    }
}

/**
  \brief Writes an audio block as an audio tag and advances the audio time stamp by its duration.
  \param data      The encoded block.
  \param numBytes  Its size.
  \param userData  The MovieEncoder_Flv.
*/
// 0x839DD340
void MovieEncoder_Flv::EncodeAudioData(unsigned char *data, unsigned int numBytes, void *userData)
{
    MovieEncoder_Flv *movieEncoder = static_cast<MovieEncoder_Flv *>(userData);
    if (movieEncoder != NULL)
    {
        movieEncoder->WriteAudioData(data, numBytes, static_cast<unsigned int>(movieEncoder->mCurrentAudioTimeStamp));
        unsigned int numSamples = movieEncoder->mAudioEncoder->GetSamplesPerBlock() * (numBytes / movieEncoder->mAudioEncoder->GetBlockSize());
        movieEncoder->mCurrentAudioTimeStamp += movieEncoder->mMillisecondsPerSample * numSamples;
    }
}

/**
  \brief Writes a VP6 frame as a video tag and advances the video time stamp by a frame duration.
  \param data         The encoded frame.
  \param numBytes     Its size.
  \param frameNumber  Not used.
  \param frameType    Key frames are flagged in the tag.
  \param userData     The MovieEncoder_Flv.
*/
// 0x839DD3F8
void MovieEncoder_Flv::EncodeVideoData(unsigned char *data, unsigned int numBytes, unsigned int frameNumber, IVideoEncoder::FrameType frameType, void *userData)
{
    MovieEncoder_Flv *movieEncoder = static_cast<MovieEncoder_Flv *>(userData);
    if (movieEncoder != NULL)
    {
        if (movieEncoder->mVideoFormat == FLVUtils::FLVVIDEOFORMAT_VP6)
        {
            movieEncoder->WriteVideoFrame(data, numBytes, NULL, 0, static_cast<unsigned int>(movieEncoder->mCurrentVideoTimeStamp),
                                          frameType == IVideoEncoder::FRAMETYPE_KEYFRAME);
        }
        movieEncoder->mCurrentVideoTimeStamp += movieEncoder->mMillisecondsPerFrame;
    }
}

/**
  \brief Hands data to the encoded data callback at an offset from the current write origin; after the first
         write from the start of the file, the next writes continue from the current position.
  \return  Number of bytes written.
*/
// 0x839DC1B8
unsigned int MovieEncoder_Flv::Write(const void *data, unsigned int size, int offset)
{
    mEncodedDataCallback(static_cast<unsigned char *>(const_cast<void *>(data)), size, offset, mWriteOrigin, mDataCallbackUserData);
    if (mWriteOrigin == IMovieEncoder::DATAWRITEORIGIN_START)
    {
        mWriteOrigin = IMovieEncoder::DATAWRITEORIGIN_CURRENT;
    }
    return size;
}

/// \brief Writes a byte.
// 0x839DC228
unsigned int MovieEncoder_Flv::Write8(unsigned int value, int offset)
{
    unsigned char byte = static_cast<unsigned char>(value);
    return Write(&byte, sizeof(byte), offset);
}

/// \brief Writes a 16-bit value, big-endian (the host order).
// 0x839DC288
unsigned int MovieEncoder_Flv::Write16(unsigned int value, int offset)
{
    unsigned short word = static_cast<unsigned short>(value);
    return Write(&word, sizeof(word), offset);
}

/// \brief Writes the low 24 bits of a value, big-endian.
// 0x839DC2E8
unsigned int MovieEncoder_Flv::Write24(unsigned int value, int offset)
{
    unsigned char bytes[3];
    bytes[0] = static_cast<unsigned char>(value >> 16);
    bytes[1] = static_cast<unsigned char>(value >> 8);
    bytes[2] = static_cast<unsigned char>(value);
    return Write(bytes, sizeof(bytes), offset);
}

/// \brief Writes a 32-bit value, big-endian (the host order).
// 0x839DC358
unsigned int MovieEncoder_Flv::Write32(unsigned int value, int offset)
{
    unsigned int dword = value;
    return Write(&dword, sizeof(dword), offset);
}

/// \brief Writes a 64-bit value, big-endian (the host order).
// 0x839DC3B8
unsigned int MovieEncoder_Flv::Write64(unsigned __int64 value, int offset)
{
    unsigned __int64 qword = value;
    return Write(&qword, sizeof(qword), offset);
}

/// \brief Writes a script data string: its 16-bit length, then its characters.
// 0x839DC418
unsigned int MovieEncoder_Flv::WriteScriptDataString(const char *string)
{
    unsigned int length = strlen(string);
    unsigned int size = Write16(length, 0);
    size += Write(string, length, 0);
    return size;
}

/// \brief Writes a script number value: the type byte, then the double.
// 0x839DC4C8
unsigned int MovieEncoder_Flv::WriteScriptNumber(double val)
{
    unsigned int size = Write8(0, 0);
    size += Write64(*reinterpret_cast<unsigned __int64 *>(&val), 0);
    return size;
}

/// \brief Writes a script boolean value: the type byte, then 0 or 1.
// 0x839DC578
unsigned int MovieEncoder_Flv::WriteScriptBool(bool val)
{
    unsigned int size = Write8(1, 0);
    size += Write8(val ? 1 : 0, 0);
    return size;
}

/// \brief Writes a script property: its name, then its number value.
// 0x839DC618
unsigned int MovieEncoder_Flv::WriteProperty(const char *name, double val)
{
    unsigned int size = WriteScriptDataString(name);
    size += WriteScriptNumber(val);
    return size;
}

/// \brief Writes a script property: its name, then its boolean value.
// 0x839DC670
unsigned int MovieEncoder_Flv::WriteProperty(const char *name, bool val)
{
    unsigned int size = WriteScriptDataString(name);
    size += WriteScriptBool(val);
    return size;
}

/**
  \brief Writes the size of the previous tag and the header of a tag.
  \param type       The tag type.
  \param size       Size of the tag data.
  \param timestamp  Time stamp in milliseconds (24 bits and an extension byte).
  \return           Number of bytes written.
*/
// 0x839DC6A8
unsigned int MovieEncoder_Flv::WriteTagHeader(FLVUtils::FLVTagType type, unsigned int size, unsigned int timestamp)
{
    unsigned int written = Write32(mPreviousTagSize, 0);
    written += Write8(type, 0);
    written += Write24(size, 0);
    written += Write24(timestamp & 0x00FFFFFF, 0);
    written += Write8(timestamp >> 24, 0);
    written += Write24(0, 0); // stream ID
    return written;
}

/**
  \brief Writes the onMetaData script tag (duration, size, rates and codecs), then goes back to write its data
         size into its header.
*/
// 0x839DC848
void MovieEncoder_Flv::WriteProperties()
{
    unsigned int numProperties = (mAudioEncoder != NULL) ? 10 : 7;
    WriteTagHeader(FLVUtils::FLVTAGTYPE_SCRIPT, 0, 0);

    unsigned int dataSize = Write8(2, 0); // string
    dataSize += WriteScriptDataString("onMetaData");
    dataSize += Write8(8, 0); // ECMA array
    dataSize += Write32(numProperties, 0);
    dataSize += WriteProperty("duration", static_cast<double>(mFrameCount) / mVideoEncoder->GetFramesPerSecond());
    dataSize += WriteProperty("width", static_cast<double>(mVideoEncoder->GetWidth()));
    dataSize += WriteProperty("height", static_cast<double>(mVideoEncoder->GetHeight()));
    dataSize += WriteProperty("videodatarate", static_cast<double>(mVideoEncoder->GetBitsPerSecond() / 8192));
    dataSize += WriteProperty("framerate", static_cast<double>(mVideoEncoder->GetFramesPerSecond()));
    dataSize += WriteProperty("videocodecid", static_cast<double>(mVideoFormat));
    if (mAudioEncoder != NULL)
    {
        dataSize += WriteProperty("audiodatarate", static_cast<double>(mAudioEncoder->GetBitsPerSecond() / 8192));
        dataSize += WriteProperty("audiodelay", 0.0);
        dataSize += WriteProperty("audiocodecid", static_cast<double>(mAudioFormat));
    }
    dataSize += WriteProperty("canSeekToEnd", false);
    dataSize += Write24(9, 0); // object end marker

    // Back to the tag header's data size field: 10 bytes before the data.
    mWriteOrigin = IMovieEncoder::DATAWRITEORIGIN_CURRENT;
    Write24(dataSize, -static_cast<int>(dataSize + 10));
    mWriteOrigin = IMovieEncoder::DATAWRITEORIGIN_END;
    mPreviousTagSize = dataSize + 11;
}

/**
  \brief Writes the FLV header (signature, the audio/video flags, the header size) and the metadata tag.
*/
// 0x839DCC88
void MovieEncoder_Flv::WriteHeader()
{
    Write32(FLVUtils::FCC_FLV1, 0);
    Write8(((mAudioEncoder != NULL) ? 4 : 0) | ((mVideoEncoder != NULL) ? 1 : 0), 0);
    Write32(9, 0);
    WriteProperties();
}

/**
  \brief Writes a video tag: the frame type and codec byte, the VP6 adjustment byte, the frame (and for VP6 with
         alpha the alpha offset and data).
*/
// 0x839DCD90
void MovieEncoder_Flv::WriteVideoFrame(const void *video, unsigned int vsize, const void *alpha, unsigned int asize, unsigned int timestamp, bool keyframe)
{
    bool hasAlpha = (mVideoFormat == FLVUtils::FLVVIDEOFORMAT_VP6ALPHA);
    unsigned int dataSize = (hasAlpha ? asize + 3 : 0) + vsize + 2;
    WriteTagHeader(FLVUtils::FLVTAGTYPE_VIDEO, dataSize, timestamp);
    Write8(((keyframe ? 1 : 2) << 4) | mVideoFormat, 0);
    Write8(0, 0);
    if (hasAlpha)
    {
        Write24(vsize, 0);
    }
    Write(video, vsize, 0);
    if (hasAlpha && alpha != NULL && asize != 0)
    {
        Write(alpha, asize, 0);
    }
    mPreviousTagSize = dataSize + 11;
}

/**
  \brief Writes an audio tag: the format, rate, sample size and channel flags, then the data.
*/
// 0x839DCF08
void MovieEncoder_Flv::WriteAudioData(const void *audio, unsigned int asize, unsigned int timestamp)
{
    unsigned int dataSize = asize + 1;
    WriteTagHeader(FLVUtils::FLVTAGTYPE_AUDIO, dataSize, timestamp);

    unsigned char soundFlags = static_cast<unsigned char>(mAudioFormat << 4);
    switch (mAudioEncoder->GetSamplesPerSecond())
    {
    case 5512:  soundFlags |= 0 << 2; break;
    case 11025: soundFlags |= 1 << 2; break;
    case 22050: soundFlags |= 2 << 2; break;
    case 44100: soundFlags |= 3 << 2; break;
    }
    if (mAudioFormat != FLVUtils::FLVSOUNDFORMAT_PCM || mAudioEncoder->GetBitsPerSample() == 16)
    {
        soundFlags |= 1 << 1;
    }
    else if (mAudioEncoder->GetBitsPerSample() == 8)
    {
        soundFlags |= 0 << 1;
    }
    if (mAudioEncoder->GetNumChannels() == 1)
    {
        soundFlags |= 0;
    }
    else if (mAudioEncoder->GetNumChannels() == 2)
    {
        soundFlags |= 1;
    }
    Write8(soundFlags, 0);
    Write(audio, asize, 0);
    mPreviousTagSize = dataSize + 11;
}

} // namespace movie
} // namespace rw
