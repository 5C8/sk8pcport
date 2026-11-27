// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::VideoEncoder_Vp6: compresses ARGB32 frames with the On2 VP6 encoder (converted to YV12 first).
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the binary's
/// lines; names from the Skate 2 PDB, rwmovie 3.01.01).

#include "rwmovie/encoders/videoencoder_vp6.h"
#include <new>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "rwmovie/utils/ccutils.h"
#include "vp6/comp_interface.h"
#include "vp6/vp60_comp_interface.h"
#include "argb32toyv12.h"

namespace rw {
namespace movie {

/// Range of the speed setting: 0 best quality, 1 good quality, 2..18 real time (speed 0..16); lowest data rate in
/// Kb/s; highest quality setting; the VP6 quality range (0 best).
enum { kMaxSpeed = 18, kMinKBitsPerSecond = 80, kMaxQuality = 10000, kVp6MaxQuantizer = 63 };


/// \brief Creates the encoder: 80 Kb/s, no size, allocator or callbacks yet.
// 0x839E18A8
VideoEncoder_Vp6::VideoEncoder_Vp6(unsigned int speed, bool keyframesonly)
    : mAllocator(NULL), mEncodedDataCallback(NULL), mEncodingErrorCallback(NULL), mEncodedDataCallbackData(NULL), mEncodingErrorCallbackData(NULL),
      mKeyFramesOnly(keyframesonly), mWidth(0), mHeight(0), mFramesPerSecond(0.0f), mKBitsPerSecond(kMinKBitsPerSecond), mQuality(0), mSpeed(speed),
      mFrameNumber(0), mEncodeBuffer(NULL), mCpInstance(NULL), mARGB32ToYV12(NULL)
{
    EA_ASSERT_MSG(mSpeed <= 18, "VideoEncoder_Vp6: Speed must be set in the range [0..18].");
    if (mSpeed > kMaxSpeed)
    {
        mSpeed = kMaxSpeed;
    }
}

/// \brief Destroys the encoder (Shutdown frees its buffers).
// 0x839E1100
VideoEncoder_Vp6::~VideoEncoder_Vp6() {}

/// \brief Takes the allocator and starts the encoder for the current size (a multiple of 32 by a multiple of 16).
// 0x839E1498
void VideoEncoder_Vp6::Init(EA::Allocator::ICoreAllocator *allocator)
{
    if (allocator == NULL)
    {
        ErrorMessage("VideoEncoder_Vp6: Allocator can not be NULL.");
    }
    else
    {
        if ((mWidth == 0) || (mHeight == 0) || ((mWidth & 31) != 0) || ((mHeight & 15) != 0))
        {
            ErrorMessage("VideoEncoder_Vp6: Frame must have non-zero width and height where width is a multiple of 32 pixels and a height is a multiple of 16 pixels.");
        }
        else
        {
            mAllocator = allocator;
            mEncodeBuffer = static_cast<unsigned char *>(allocator->Alloc(mWidth * mHeight, "VP6 Encode Buffer", EA::Allocator::MEM_PERM));
            mARGB32ToYV12 = static_cast<ARGB32ToYV12 *>(allocator->Alloc(sizeof(ARGB32ToYV12), "ARGB32ToYV12 image converter", EA::Allocator::MEM_PERM, 4, 0));
            mARGB32ToYV12 = new (mARGB32ToYV12) ARGB32ToYV12(mAllocator, mWidth, mHeight);
            COMP_CONFIG_VP6 conf;
            SetupCompressionConfig(&conf);
            VPEInitLibrary();
            StartEncoder(&mCpInstance, &conf);
        }
    }
}

/// \brief Stops the VP6 encoder and frees the converter and the output buffer.
// 0x839E15E8
void VideoEncoder_Vp6::Shutdown()
{
    if (mAllocator == NULL)
    {
        ErrorMessage("VideoEncoder_Vp6: Allocator can not be NULL.");
    }
    else
    {
        StopEncoder(&mCpInstance);
        VPEDeInitLibrary();
        if (mARGB32ToYV12 != NULL)
        {
            mARGB32ToYV12->~ARGB32ToYV12();
            mAllocator->Free(mARGB32ToYV12, 0);
            mARGB32ToYV12 = NULL;
        }
        if (mEncodeBuffer != NULL)
        {
            mAllocator->Free(mEncodeBuffer, 0);
            mEncodeBuffer = NULL;
        }
    }
}

/// \brief Sets the function each encoded frame is handed to, with its user data.
// 0x839E1160
void VideoEncoder_Vp6::SetEncodedDataCallback(void (*callback)(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *), void *userData)
{
    mEncodedDataCallback = callback; mEncodedDataCallbackData = userData;
}
// 0x839E1170
void (*VideoEncoder_Vp6::GetEncodedDataCallback())(unsigned char *, unsigned int, unsigned int, IVideoEncoder::FrameType, void *) { return mEncodedDataCallback; }

/// \brief Sets the function error messages are handed to, with its user data.
// 0x839E1178
void VideoEncoder_Vp6::SetEncodingErrorCallback(void (*callback)(char *, void *), void *userData)
{
    mEncodingErrorCallback = callback; mEncodingErrorCallbackData = userData;
}

// 0x839E1188
void (*VideoEncoder_Vp6::GetEncodingErrorCallback())(char *, void *) { return mEncodingErrorCallback; }

/// \brief Sets the frame width (a non-zero multiple of 32; reported, then set anyway).
// 0x839E16B0
void VideoEncoder_Vp6::SetWidth(unsigned int width)
{
    if ((width == 0) || ((width & 31) != 0))
    {
        ErrorMessage("Frame width must be a non-zero multiple of 32 pixels.");
    }
    mWidth = width;
}

// 0x839E1190
unsigned int VideoEncoder_Vp6::GetWidth() { return mWidth; }

/// \brief Sets the frame height (a non-zero multiple of 16; reported, then set anyway).
// 0x839E1720
void VideoEncoder_Vp6::SetHeight(unsigned int height)
{
    if ((height == 0) || ((height & 15) != 0))
    {
        ErrorMessage("Frame height must be a non-zero multiple of 16 pixels.");
    }
    mHeight = height;
}

// 0x839E1198
unsigned int VideoEncoder_Vp6::GetHeight() { return mHeight; }

// 0x839E11A0
void VideoEncoder_Vp6::SetFramesPerSecond(float framesPerSecond) { mFramesPerSecond = framesPerSecond; }

// 0x839E11A8
float VideoEncoder_Vp6::GetFramesPerSecond() { return mFramesPerSecond; }

/// \brief Sets the target data rate (kept in Kb/s, at least 80).
// 0x839E11B0
void VideoEncoder_Vp6::SetBitsPerSecond(unsigned int bitsPerSecond)
{
    mKBitsPerSecond = bitsPerSecond / 1024;
    EA_ASSERT_MSG(mKBitsPerSecond >= 80, "VideoEncoder_Vp6: datarate must be at least 80 Kb/s.");
    if (mKBitsPerSecond < kMinKBitsPerSecond)
    {
        mKBitsPerSecond = kMinKBitsPerSecond;
    }
}

// 0x839E1240
unsigned int VideoEncoder_Vp6::GetBitsPerSecond() { return mKBitsPerSecond * 1024; }

// 0x839E1250
void VideoEncoder_Vp6::SetQuality(unsigned int quality) { mQuality = quality; }

// 0x839E1258
unsigned int VideoEncoder_Vp6::GetQuality() { return mQuality; }

// 0x839E1260
unsigned int VideoEncoder_Vp6::GetNumPlanes() { return 1; }

// 0x839E1268
unsigned int VideoEncoder_Vp6::GetBitsPerPixel() { return 32; }

/// \brief The size of one uncompressed frame.
// 0x839E1270
unsigned int VideoEncoder_Vp6::GetSuggestedDecoderBufferSize() { return GetWidth() * GetHeight() * (GetBitsPerPixel() / 8); }

// 0x839E12E8
unsigned int VideoEncoder_Vp6::GetHandlerFOURCC() { return CCUtils::MakeFOURCC('v', 'p', '6', '0'); }

// 0x839E12F8
unsigned int VideoEncoder_Vp6::GetFormatFOURCC() { return CCUtils::MakeFOURCC('V', 'P', '6', '0'); }

// 0x839E1308
void VideoEncoder_Vp6::BeginEncoding() { mFrameNumber = 0; }

// 0x839E1318
void VideoEncoder_Vp6::EndEncoding() {}

/**
  \brief Encodes a frame of the encoder's size (every frame a key frame with key frames only) and hands the
         compressed data to the encoded-data callback.
  \param frame  The ARGB32 frame.
*/
// 0x839E1790
void VideoEncoder_Vp6::Encode(VideoFrame &frame)
{
    if ((frame.width == mWidth) && (frame.height == mHeight))
    {
        if ((mARGB32ToYV12 != NULL) && (mEncodeBuffer != NULL))
        {
            if (mKeyFramesOnly)
            {
                ChangeCompressorSetting(mCpInstance, C_SET_KEY_FRAME, 0);
            }

            mARGB32ToYV12->Convert(frame);

            unsigned int isKey = 0;
            unsigned int size = EncodeFrameYuv(mCpInstance, mARGB32ToYV12, mEncodeBuffer, &isKey);
            if (mEncodedDataCallback != NULL)
            {
                IVideoEncoder::FrameType frameType = FRAMETYPE_PREDICTED_FRAME;
                if (isKey)
                {
                    frameType = FRAMETYPE_KEYFRAME;
                }
                mEncodedDataCallback(mEncodeBuffer, size, mFrameNumber, frameType, mEncodedDataCallbackData);
            }
            mFrameNumber++;
        }
    }
    else
    {
        ErrorMessage("VideoEncoder_Vp6: the supplied VideoFrame object has the wrong dimensions.");
    }
}


/**
  \brief Fills the VP6 encoder configuration from the settings: frame rate (rounded), size, quality, data rate,
         key frames (every frame, or every 4 seconds) and the mode the speed selects.
  \param conf  The configuration.
*/
// 0x839E1320
void VideoEncoder_Vp6::SetupCompressionConfig(COMP_CONFIG_VP6 *conf)
{
    conf->FrameSize = 0;
    comp_config_default_vp6(conf);

    conf->OutputFrameRate = static_cast<int>(mFramesPerSecond + 0.5f);
    conf->FrameRate = static_cast<unsigned int>(mFramesPerSecond + 0.5f);
    // Width in the high half, height in the low half.
    conf->FrameSize = (mARGB32ToYV12->YWidth << 16) + mARGB32ToYV12->YHeight;
    conf->Profile = 0;
    conf->QuickCompress = -999;
    conf->EndUsage = USAGE_LOCAL_FILE_PLAYBACK;
    conf->VBMode = 1;
    conf->Quality = kVp6MaxQuantizer - kVp6MaxQuantizer * mQuality / kMaxQuality;
    conf->TargetBitRate = mKBitsPerSecond;

    if (mKeyFramesOnly)
    {
        conf->KeyFrameFrequency = 1;
        conf->KeyFrameDataTarget = mKBitsPerSecond / conf->FrameRate;
    }
    else
    {
        conf->KeyFrameFrequency = 4 * conf->FrameRate;
        conf->KeyFrameDataTarget = mKBitsPerSecond / (conf->KeyFrameFrequency / 4 + 1);
    }

    if (mSpeed > kMaxSpeed)
    {
        mSpeed = kMaxSpeed;
    }

    if (mSpeed == 0)
    {
        conf->Mode = MODE_BESTQUALITY;
    }
    else if (mSpeed == 1)
    {
        conf->Mode = MODE_GOODQUALITY;
    }
    else
    {
        conf->Mode = MODE_REALTIME;
        conf->Speed = mSpeed - 2;
    }
}


/// \brief Hands an error message to the encoding-error callback, if there is one.
// 0x839E1470
void VideoEncoder_Vp6::ErrorMessage(char *message)
{
    if (mEncodingErrorCallback != NULL)
    {
        mEncodingErrorCallback(message, mEncodingErrorCallbackData);
    }
}

} // namespace movie
} // namespace rw
