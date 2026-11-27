// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare movie renderables (decoded video frames, audio blocks and subtitles), the data handed to the
/// encoders, and the encoder and subtitle renderer interfaces that exchange them (the decoder interfaces are
/// in idecoder.h).

#ifndef RWMOVIE_RENDERABLE_H
#define RWMOVIE_RENDERABLE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA
{
    namespace Allocator
    {
        class ICoreAllocator;
    }
}

namespace rw
{
    namespace core
    {
        namespace filesys
        {
            class Stream;
        }
    }
}

/// Animation change timeout (60) that the PDB records with this header's types; nothing in rwmovie uses it.
const float kANIMCHANGETIMEOUT = 60.0f;

namespace rw {
namespace movie {

/// One decoded video frame: up to three planes (data, size and stride of each, with a render context per
/// plane), its size, pixel format and frame number, the use count held by the renderers and the
/// ready-to-render flag set by the decoder.
class VideoRenderable
{
public:
    enum VideoFormat
    {
        VIDEOFORMAT_YV12 = 0,
        VIDEOFORMAT_YV12_BORDER48 = 1,
        VIDEOFORMAT_RGB24 = 2,
        VIDEOFORMAT_ARGB32 = 3,
        VIDEOFORMAT_MAXNUM = 4,
    };

private:
    static const unsigned int MAGIC_NUMBER = 0x37047734;
    unsigned int mMagicNumber;
    unsigned char *mData[3];
    unsigned int mSize[3];
    unsigned int mStride[3];
    unsigned int mWidth;
    unsigned int mHeight;
    VideoRenderable::VideoFormat mFormat;
    int mFrameNumber;
    unsigned int mNumBuffersUsed;
    int mUseCount;
    volatile bool mIsReadyToRender;
    void *mContext[3];
    bool mDropFrameFlag;
    bool mFlipFlag;

public:
    VideoRenderable();

    ~VideoRenderable();

    void SetData(unsigned char *data, unsigned int bufNum)
    {
        mData[bufNum] = data;
    }

    unsigned char *GetData(unsigned int bufNum)
    {
        return mData[bufNum];
    }

    void SetSize(unsigned int size, unsigned int bufNum)
    {
        mSize[bufNum] = size;
    }

    unsigned int GetSize(unsigned int);

    void SetStride(unsigned int stride, unsigned int bufNum)
    {
        mStride[bufNum] = stride;
    }

    // 0x839E0068
    unsigned int GetStride(unsigned int bufNum)
    {
        return mStride[bufNum];
    }

    void SetWidth(unsigned int width)
    {
        mWidth = width;
    }

    unsigned int GetWidth()
    {
        return mWidth;
    }

    void SetHeight(unsigned int height)
    {
        mHeight = height;
    }

    unsigned int GetHeight()
    {
        return mHeight;
    }

    void SetFormat(VideoRenderable::VideoFormat format)
    {
        mFormat = format;
    }

    VideoRenderable::VideoFormat GetFormat()
    {
        return mFormat;
    }

    void SetFrameNumber(int frameNumber) { mFrameNumber = frameNumber; } // 0x839D2AB0 (out-of-line copies in moviedecoder.obj, 0x839D2AB0..0x839D2AF0)

    int GetFrameNumber()
    {
        return mFrameNumber;
    }

    void IncrementUseCount();

    void DecrementUseCount();

    int GetUseCount() { return mUseCount; }

    void SetNumBuffersUsed(unsigned int numBuffers)
    {
        mNumBuffersUsed = numBuffers;
    }

    unsigned int GetNumBuffersUsed()
    {
        return mNumBuffersUsed;
    }

    static unsigned int GetDataBufSize(unsigned int, unsigned int, VideoRenderable::VideoFormat);

    static void GetDataBufSizes(unsigned int, unsigned int, VideoRenderable::VideoFormat, unsigned int, unsigned int []);

    void SetContext(void *pContext, unsigned int bufNum)
    {
        mContext[bufNum] = pContext;
    }

    void *GetContext(unsigned int);

    bool IsReadyToRender() { return mIsReadyToRender; }

    void SetReadyToRender(bool isReady) { mIsReadyToRender = isReady; }

    bool CheckValidity() { return mMagicNumber == MAGIC_NUMBER; }

    bool GetDropFrameFlag() { return mDropFrameFlag; }

    // 0x839E0078
    void SetDropFrameFlag(bool dropFrame)
    {
        mDropFrameFlag = dropFrame;
    }

    bool IsFrameContentFlipped()
    {
        return mFlipFlag;
    }

    // 0x839E0080
    void SetFrameContentFlippedFlag(bool flipped)
    {
        mFlipFlag = flipped;
    }
};

/// Platform operations on video renderables: preparing (allocating) and releasing their buffers, and
/// bracketing the decoder's writes to them (PreModify/PostModify).
class IVideoRenderableOperations
{
public:
    virtual ~IVideoRenderableOperations()
    {
    }

    virtual void Prepare(VideoRenderable *, unsigned int, unsigned int, VideoRenderable::VideoFormat, unsigned int) = 0;

    virtual void Init(EA::Allocator::ICoreAllocator *) = 0;

    virtual void Shutdown() = 0;

    virtual void Release(VideoRenderable *) = 0;

    virtual void PreModify(VideoRenderable *) = 0;

    virtual void PostModify(VideoRenderable *) = 0;
};

/// One block of decoded audio: the sample data, its size, channel and sample counts and sample format.
class AudioRenderable
{
public:
    enum AudioFormat
    {
        AUDIOFORMAT_PCM16 = 0,
        AUDIOFORMAT_MAXNUM = 1,
    };

private:
    unsigned char *mData;
    unsigned int mSize;
    unsigned int mNumChannels;
    unsigned int mNumSamples;
    AudioRenderable::AudioFormat mFormat;

public:
    AudioRenderable();

    ~AudioRenderable();

    void SetData(unsigned char *data)
    {
        mData = data;
    }

    // 0x839DD578 (out-of-line copy in rwmovie_imaadpcm)
    unsigned char *GetData()
    {
        return mData;
    }

    void SetSize(unsigned int size)
    {
        mSize = size;
    }

    unsigned int GetSize();

    void SetNumChannels(unsigned int);

    unsigned int GetNumChannels();

    void SetNumSamples(unsigned int numSamples)
    {
        mNumSamples = numSamples;
    }

    unsigned int GetNumSamples()
    {
        return mNumSamples;
    }

    void SetFormat(AudioRenderable::AudioFormat format)
    {
        mFormat = format;
    }

    AudioRenderable::AudioFormat GetFormat();
};

/// Justification of subtitle text: left/center/right horizontally, top/center/bottom vertically.
enum SUBTITLE_JUSTIFICATION
{
    LEFT = 0,
    CENTER = 1,
    RIGHT = 2,
    TOP = 3,
    BOTTOM = 4,
};

/// One decoded subtitle: its text (narrow or wide), the frames it is shown for, position, colour, bounding
/// box and justification, and the ready-to-render flag.
class SubtitleRenderable
{
    char *mData;
    wchar_t *mDataW;
    int mLength;
    int mStartFrameNumber;
    int mEndFrameNumber;
    int mPosX;
    int mPosY;
    int mPosZ;
    unsigned char mColorR;
    unsigned char mColorG;
    unsigned char mColorB;
    unsigned char mColorA;
    float mBoudningBoxWidth;
    float mBoudningBoxHeight;
    SUBTITLE_JUSTIFICATION mJustificationX;
    SUBTITLE_JUSTIFICATION mJustificationY;
    volatile bool mIsReadyToRender;

public:
    SubtitleRenderable();

    ~SubtitleRenderable();

    void SetData(wchar_t *);

    void SetData(char *);

    char *GetSubtitleData();

    wchar_t *GetSubtitleDataWide();

    void SetLength(int);

    int GetLength();

    void SetStartFrameNumber(int);

    int GetStartFrameNumber();

    void SetEndFrameNumber(int);

    int GetEndFrameNumber();

    bool IsReadyToRender();

    void SetReadyToRender(bool);

    void SetPositionX(int);

    void SetPositionY(int);

    void SetPositionZ(int);

    int GetPositionX();

    int GetPositionY();

    int GetPositionZ();

    void SetBoudningBoxWidth(float);

    void SetBoudningBoxHeight(float);

    float GetBoudningBoxWidth();

    float GetBoudningBoxHeight();

    void SetJustificationX(SUBTITLE_JUSTIFICATION);

    void SetJustificationY(SUBTITLE_JUSTIFICATION);

    SUBTITLE_JUSTIFICATION GetJustificationX();

    SUBTITLE_JUSTIFICATION GetJustificationY();

    void SetColorR(unsigned char);

    void SetColorG(unsigned char);

    void SetColorB(unsigned char);

    void SetColorA(unsigned char);

    unsigned char GetColorR();

    unsigned char GetColorG();

    unsigned char GetColorB();

    unsigned char GetColorA();
};

/// One 32-bit ARGB pixel.
struct ARGB32
{
    unsigned char a;
    unsigned char r;
    unsigned char g;
    unsigned char b;
};

/// A block of 16-bit PCM samples handed to an audio encoder.
struct AudioSamples
{
    unsigned int samplesPerSecond;
    unsigned int numChannels;
    unsigned int numSamples;
    short *samples;
};

/// An ARGB32 frame handed to a video encoder.
struct VideoFrame
{
    unsigned int width;
    unsigned int height;
    int stride;
    ARGB32 *pixels;
};

/// Kind of a chunk of the movie stream (video, audio, subtitle or other data), and its kind and size as the
/// stream parsers (AVIUtils, EAChunkUtils) report them.
enum ChunkType
{
    CHUNKTYPE_UNKNOWN = 0,
    CHUNKTYPE_VIDEO = 1,
    CHUNKTYPE_AUDIO = 2,
    CHUNKTYPE_SUBTITLE = 3,
    CHUNKTYPE_DATA = 4,
};

struct ChunkInfo
{
    ChunkType chunkType;
    unsigned int chunkSize;

    // 0x839CDA60 (out-of-line copy in rwmovie movieplayer.obj)
    ChunkInfo()
    : chunkType(CHUNKTYPE_UNKNOWN),
      chunkSize(0)
    {
    }

    // 0x839CA9A8 (out-of-line copy in rwmovie movieplayer.obj)
    void Reset()
    {
        chunkType = CHUNKTYPE_UNKNOWN;
        chunkSize = 0;
    }
};

/// How the VP6 video decoder runs: VP6_DEC_USE_JOBS decodes through the job manager.
enum DecodeEnvironment
{
    VP6_DEC_USE_JOBS = 0,
};

/// Interfaces of the movie encoders (movie recording): an encoder takes frames or sample blocks and hands
/// the encoded data to a callback.
class IEncoder
{
    typedef void (*EncodingErrorCallback)(char *, void *);

public:
    virtual ~IEncoder()
    {
    }

    virtual void Init(EA::Allocator::ICoreAllocator *) = 0;

    virtual void Shutdown() = 0;

    virtual void BeginEncoding() = 0;

    virtual void EndEncoding() = 0;

    virtual void SetEncodingErrorCallback(void (*)(char *, void *), void *) = 0;

    virtual void (*GetEncodingErrorCallback())(char *, void *) = 0;
};

class IAudioEncoder : public IEncoder
{
    typedef void (*EncodedDataCallback)(unsigned char *, unsigned int, void *);

public:
    virtual void SetEncodedDataCallback(void (*)(unsigned char *, unsigned int, void *), void *) = 0;

    virtual void (*GetEncodedDataCallback())(unsigned char *, unsigned int, void *) = 0;

    virtual void SetSamplesPerSecond(unsigned int) = 0;

    virtual unsigned int GetSamplesPerSecond() = 0;

    virtual void SetNumChannels(unsigned int) = 0;

    virtual unsigned int GetNumChannels() = 0;

    virtual unsigned int GetBitsPerSecond() = 0;

    virtual unsigned int GetQuality() = 0;

    virtual unsigned int GetBitsPerSample() = 0;

    virtual unsigned int GetBlockSize() = 0;

    virtual unsigned int GetSamplesPerBlock() = 0;

    virtual unsigned int GetSuggestedDecoderBufferSize() = 0;

    virtual unsigned int GetFormatFOURCC() = 0;

    virtual void Encode(AudioSamples &) = 0;
};

class IVideoEncoder : public IEncoder
{
public:
    enum FrameType
    {
        FRAMETYPE_KEYFRAME = 0,
        FRAMETYPE_PREDICTED_FRAME = 1,
        FRAMETYPE_BIDIRECTIONAL_PREDICTED_FRAME = 2,
    };

    typedef void (*EncodedDataCallback)(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *);

    virtual void SetEncodedDataCallback(void (*)(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *), void *) = 0;

    virtual void (*GetEncodedDataCallback())(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *) = 0;

    virtual void SetWidth(unsigned int) = 0;

    virtual unsigned int GetWidth() = 0;

    virtual void SetHeight(unsigned int) = 0;

    virtual unsigned int GetHeight() = 0;

    virtual void SetFramesPerSecond(float) = 0;

    virtual float GetFramesPerSecond() = 0;

    virtual void SetBitsPerSecond(unsigned int) = 0;

    virtual unsigned int GetBitsPerSecond() = 0;

    virtual void SetQuality(unsigned int) = 0;

    virtual unsigned int GetQuality() = 0;

    virtual unsigned int GetNumPlanes() = 0;

    virtual unsigned int GetBitsPerPixel() = 0;

    virtual unsigned int GetSuggestedDecoderBufferSize() = 0;

    virtual unsigned int GetHandlerFOURCC() = 0;

    virtual unsigned int GetFormatFOURCC() = 0;

    virtual void Encode(VideoFrame &) = 0;
};

/// Interface of the subtitle renderers: placement, scale and justification of the subtitles over the video,
/// and drawing a subtitle renderable.
class ISubtitleRenderer
{
public:
    virtual ~ISubtitleRenderer()
    {
    }

    virtual void Init(EA::Allocator::ICoreAllocator *) = 0;

    virtual void SetSubtitlePositionX(float) = 0;

    virtual void SetSubtitlePositionY(float) = 0;

    virtual void SetSubtitlePositionZ(float) = 0;

    virtual float GetSubtitlePositionX() = 0;

    virtual float GetSubtitlePositionY() = 0;

    virtual float GetSubtitlePositionZ() = 0;

    virtual void SetSubtitleBoudningBoxWidth(float) = 0;

    virtual void SetSubtitleBoudningBoxHeight(float) = 0;

    virtual float GetSubtitleBoudningBoxWidth() = 0;

    virtual float GetSubtitleBoudningBoxHeight() = 0;

    virtual void SetVideoPositionX(float) = 0;

    virtual void SetVideoPositionY(float) = 0;

    virtual void SetVideoPositionZ(float) = 0;

    virtual float GetVideoPositionX() = 0;

    virtual float GetVideoPositionY() = 0;

    virtual float GetVideoPositionZ() = 0;

    virtual void SetScaleX(float) = 0;

    virtual void SetScaleY(float) = 0;

    virtual float GetScaleX() = 0;

    virtual float GetScaleY() = 0;

    virtual void SetXJustification(SUBTITLE_JUSTIFICATION) = 0;

    virtual void SetYJustification(SUBTITLE_JUSTIFICATION) = 0;

    virtual SUBTITLE_JUSTIFICATION GetXJustification() = 0;

    virtual SUBTITLE_JUSTIFICATION GetYJustification() = 0;

    virtual void Render(SubtitleRenderable *) = 0;
};

/// Buffering state of one stream of the movie player (read position, file length and buffering limits).
struct StreamerContext
{
    char *streamEnd;
    unsigned int fileLength;
    unsigned int bytesSoFar;
    unsigned int bufferingMaxSize;
    unsigned int bufferingMinSize;
    bool bufferFilling;
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_RENDERABLE_H
