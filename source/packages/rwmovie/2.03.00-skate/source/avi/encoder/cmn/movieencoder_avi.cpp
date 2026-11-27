// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieEncoder_Avi: writes the frames of a video encoder and the blocks of an audio encoder into an
/// AVI (RIFF) file: the headers, the interleaved "movi" chunks and the chunk index.
/// The rwmovie_avi library shipped without debug info, so this file was rebuilt from the binary (definition order
/// from the Skate 2 PDB lines; the timer functions are not in Skate 2; names of locals are reconstructions).

#include "rwmovie/encoders/movieencoder_avi.h"

#include <new>

#include "coreallocator/icoreallocator_interface.h"
#include "endian/endian.h"
#include "rw/core/timer/stopwatch.h"
#include "rwmovie/utils/ccutils.h"

namespace rw {
namespace movie {

// WaveFormatEx::formatTag (WAVE_FORMAT_ of mmreg.h).
enum
{
    kWaveFormatPcm = 0x0001,
    kWaveFormatImaAdpcm = 0x0011
};

enum
{
    kMicrosecondsPerSecond = 1000000,
    kIndexBlockMicroseconds = 60 * kMicrosecondsPerSecond, // one index block holds a minute of frames
    kHeaderAlignment = 2048                                   // the headers are padded to this size
};

/**
  \brief Destroys the encoder; Shutdown frees the buffers, EndEncoding the index.
*/
// 0x839D9AF0
MovieEncoder_Avi::~MovieEncoder_Avi()
{
}

/**
  \brief Constructs the encoder with no allocator, encoders or stopwatch yet.
  \param bufferSize  Size of the output buffer Init allocates.
*/
// 0x839DABE0
MovieEncoder_Avi::MovieEncoder_Avi(unsigned int bufferSize)
{
    mBufferSize = bufferSize;
    mAllocator = NULL;
    mEncodingErrorCallback = NULL;
    mAudioEncoder = NULL;
    mVideoEncoder = NULL;
    mStopwatch = NULL;
    mFirstIndexBlock.Reset();
}

/**
  \brief Allocates the output buffer and the stopwatch; the frame rate must be known (SetVideoEncoder).
  \param allocator  Allocator of the buffers.
*/
// 0x839DB108
void MovieEncoder_Avi::Init(EA::Allocator::ICoreAllocator *allocator)
{
    mAllocator = allocator;
    AllocateBuffer();

    mNumAVIIndexEntriesPerBlock = kIndexBlockMicroseconds / mMicrosecondsPerFrame;

    mStopwatch = static_cast<rw::core::timer::Stopwatch *>(mAllocator->Alloc(sizeof(rw::core::timer::Stopwatch), "Stopwatch", EA::Allocator::MEM_PERM, 4, 0));
    mStopwatch = new (mStopwatch) rw::core::timer::Stopwatch(rw::core::timer::Stopwatch::UnitsMicroseconds, false);
}

/**
  \brief Destroys the stopwatch and frees the output buffer.
*/
// 0x839DAC58
void MovieEncoder_Avi::Shutdown()
{
    if (mStopwatch != NULL)
    {
        mStopwatch->~Stopwatch();
        mAllocator->Free(mStopwatch, 0);
        mStopwatch = NULL;
    }
    FreeBuffer();
}

/**
  \brief Sets the callback that receives the file data (with its file position).
*/
// 0x839D9B38
void MovieEncoder_Avi::SetEncodedDataCallback(void (*callback)(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *), void *userData)
{
    mBufferedWriter.SetEncodedDataCallback(callback, userData);
}

/**
  \brief Returns the callback that receives the file data.
*/
// 0x839D9B40
void (*MovieEncoder_Avi::GetEncodedDataCallback())(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *)
{
    return mBufferedWriter.GetEncodedDataCallback();
}

/**
  \brief Sets the callback that receives error messages (with userData).
*/
// 0x839D9B48
void MovieEncoder_Avi::SetEncodingErrorCallback(void (*callback)(char *, void *), void *userData)
{
    mEncodingErrorCallback = callback;
    mEncodingErrorCallbackData = userData;
}

/**
  \brief Returns the callback that receives error messages.
*/
// 0x839D9B58
void (*MovieEncoder_Avi::GetEncodingErrorCallback())(char *, void *)
{
    return mEncodingErrorCallback;
}

/**
  \brief Sets the audio encoder (NULL: no audio stream) and routes its blocks into the file.
*/
// 0x839DB1B8
void MovieEncoder_Avi::SetAudioEncoder(IAudioEncoder *audioEncoder)
{
    mAudioEncoder = audioEncoder;
    if (audioEncoder != NULL)
    {
        audioEncoder->SetEncodedDataCallback(EncodeAudioData, this);
    }
}

/**
  \brief Returns the audio encoder.
*/
// 0x839D9B60
IAudioEncoder *MovieEncoder_Avi::GetAudioEncoder()
{
    return mAudioEncoder;
}

/**
  \brief Sets the video encoder, takes the frame duration from its frame rate and routes its frames into the file.
*/
// 0x839DB1F0
void MovieEncoder_Avi::SetVideoEncoder(IVideoEncoder *videoEncoder)
{
    mVideoEncoder = videoEncoder;
    if (videoEncoder != NULL)
    {
        mMicrosecondsPerFrame = static_cast<unsigned int>(1000000.0f / videoEncoder->GetFramesPerSecond());
        mVideoEncoder->SetEncodedDataCallback(EncodeVideoData, this);
    }
}

/**
  \brief Returns the video encoder.
*/
// 0x839D9B68
IVideoEncoder *MovieEncoder_Avi::GetVideoEncoder()
{
    return mVideoEncoder;
}

/**
  \brief Starts a file: resets the counters and the index and writes the headers (rewritten by EndEncoding with
         the final counts).
*/
// 0x839DA648
void MovieEncoder_Avi::BeginEncoding()
{
    mStopwatch->Reset();
    mStopwatch->Start();

    if (mVideoEncoder != NULL)
    {
        mMicrosecondsAudioBuffered = 0;
        mTotalFrames = 0;
        mTotalAudioBlocks = 0;
        mNumAVIIndexEntries = 0;
        mRiffChunkSize = 0;
        mActiveAVIIndexBlock = &mFirstIndexBlock;
        // Index offsets count from the "movi" four character code.
        mNextChunkOffset = sizeof(unsigned int);

        // The RIFF size does not count the RIFF chunk header itself.
        unsigned int headersSize = WriteAVIHeaders();
        mRiffChunkSize += headersSize - sizeof(RIFFUtils::RIFFChunkHeader);
        mVideoEncoder->BeginEncoding();
    }

    if (mAudioEncoder != NULL)
    {
        mAudioEncoder->BeginEncoding();
    }

    mStopwatch->Stop();
}

/**
  \brief Ends the file: ends both encoders, writes the index, rewrites the headers with the final counts and
         flushes the buffer.
*/
// 0x839DACD0
void MovieEncoder_Avi::EndEncoding()
{
    mStopwatch->Start();

    if (mAudioEncoder != NULL)
    {
        mAudioEncoder->EndEncoding();
    }

    if (mVideoEncoder != NULL)
    {
        mVideoEncoder->EndEncoding();

        mBufferedWriter.WriteLE(AVIUtils::FCC_idx1);
        mBufferedWriter.WriteLE(mNumAVIIndexEntries * sizeof(AVIUtils::AVIIndexEntry));
        for (AVIIndexBlock *block = &mFirstIndexBlock; block != NULL; block = block->nextBlock)
        {
            if (block->entries != NULL)
            {
                for (unsigned int i = 0; i < block->numEntries; ++i)
                {
                    mBufferedWriter.WriteLE(block->entries[i].chunkID);
                    mBufferedWriter.WriteLE(block->entries[i].flags);
                    mBufferedWriter.WriteLE(block->entries[i].chunkOffset);
                    mBufferedWriter.WriteLE(block->entries[i].chunkLength);
                }
            }
        }
        mRiffChunkSize += mNumAVIIndexEntries * sizeof(AVIUtils::AVIIndexEntry) + sizeof(RIFFUtils::RIFFChunkHeader);

        mBufferedWriter.Seek(0, IMovieEncoder::DATAWRITEORIGIN_START);
        WriteAVIHeaders();
        mBufferedWriter.FlushBuffer();
        FreeAVIIndexEntries();
    }

    mStopwatch->Stop();
}

/**
  \brief Tells which data the encoder wants next: audio until it has as much audio as one frame lasts.
*/
// 0x839D9B70
IMovieEncoder::DataExpected MovieEncoder_Avi::NextDataExpected()
{
    if (mAudioEncoder != NULL && mMicrosecondsAudioBuffered < mMicrosecondsPerFrame)
    {
        return DATAEXPECTED_AUDIOSAMPLES;
    }
    return DATAEXPECTED_VIDEOFRAME;
}

/**
  \brief Encodes audio samples and counts how long they last.
  \param audioSamples  The samples.
*/
// 0x839DA730
void MovieEncoder_Avi::AddAudioSamples(AudioSamples &audioSamples)
{
    mStopwatch->Start();

    if (mAudioEncoder != NULL)
    {
        mAudioEncoder->Encode(audioSamples);
        // The binary subtracts the negated duration.
        mMicrosecondsAudioBuffered -= static_cast<unsigned int>(static_cast<float>(audioSamples.numSamples) / static_cast<float>(audioSamples.samplesPerSecond) * -1000000.0f);
    }

    mStopwatch->Stop();
}

/**
  \brief Encodes a video frame; it uses up one frame duration of the buffered audio.
  \param videoFrame  The frame.
*/
// 0x839DA808
void MovieEncoder_Avi::AddVideoFrame(VideoFrame &videoFrame)
{
    mStopwatch->Start();

    if (mVideoEncoder != NULL)
    {
        mVideoEncoder->Encode(videoFrame);
        ++mTotalFrames;
        mMicrosecondsAudioBuffered -= mMicrosecondsPerFrame;
    }

    mStopwatch->Stop();
}

/**
  \brief Returns the time spent encoding, in seconds.
*/
// 0x839D9B98
float MovieEncoder_Avi::GetTotalElapsedTime()
{
    return mStopwatch->GetElapsedTimeFloat() * 0.000001f;
}

/**
  \brief Starts the encoding stopwatch.
*/
// 0x839DA8A8
void MovieEncoder_Avi::StartTimer()
{
    mStopwatch->Start();
}

/**
  \brief Stops the encoding stopwatch.
*/
// 0x839D9BC8
void MovieEncoder_Avi::StopTimer()
{
    mStopwatch->Stop();
}

/**
  \brief Writes the RIFF header, the header list ("hdrl": the main header and a stream list per stream), a JUNK
         chunk up to kHeaderAlignment and the head of the "movi" list.
  \return  Number of bytes written.
*/
// 0x839D9BD0
unsigned int MovieEncoder_Avi::WriteAVIHeaders()
{
    // The audio format: PCM ("raw "), or IMA ADPCM, whose format carries the samples per block.
    unsigned short formatTag = 0;
    unsigned int extendedSize = 0;
    unsigned char extendedWAVEInfo[32];
    if (mAudioEncoder != NULL)
    {
        if (mAudioEncoder->GetFormatFOURCC() == CCUtils::MakeFOURCC('r', 'a', 'w', ' '))
        {
            formatTag = kWaveFormatPcm;
        }
        else if (mAudioEncoder->GetFormatFOURCC() == CCUtils::MakeFOURCC('m', 's', 0x00, 0x11))
        {
            formatTag = kWaveFormatImaAdpcm;
            extendedSize = sizeof(unsigned short);
            *reinterpret_cast<unsigned short *>(extendedWAVEInfo) = EA::Endian::little_endian(static_cast<unsigned short>(mAudioEncoder->GetSamplesPerBlock()));
        }
    }

    mBufferedWriter.WriteLE(AVIUtils::FCC_RIFF);
    mBufferedWriter.WriteLE(mRiffChunkSize);
    mBufferedWriter.WriteLE(AVIUtils::FCC_AVI);

    // "hdrl": its code, the main header chunk and the video stream list (and the audio stream list).
    mBufferedWriter.WriteLE(AVIUtils::FCC_LIST);
    unsigned int hdrlSize = 192;
    if (mAudioEncoder != NULL)
    {
        hdrlSize = 294 + extendedSize;
    }
    mBufferedWriter.WriteLE(hdrlSize);
    mBufferedWriter.WriteLE(AVIUtils::FCC_hdrl);

    mBufferedWriter.WriteLE(AVIUtils::FCC_avih);
    mBufferedWriter.WriteLE(static_cast<unsigned int>(sizeof(AVIUtils::AVIHeader)));
    AVIUtils::AVIHeader aviHeader;
    aviHeader.microsecondsPerFrame = mMicrosecondsPerFrame;
    aviHeader.maxBytesPerSecond = 0;
    aviHeader.paddingGranularity = 0;
    aviHeader.flags = AVIUtils::AVIHEADERFLAG_HASINDEX | AVIUtils::AVIHEADERFLAG_COPYRIGHTED;
    if (mAudioEncoder != NULL)
    {
        aviHeader.flags |= AVIUtils::AVIHEADERFLAG_ISINTERLEAVED;
    }
    aviHeader.totalFrames = mTotalFrames;
    aviHeader.initialFrames = 0;
    aviHeader.streams = (mAudioEncoder != NULL) ? 2 : 1;
    aviHeader.suggestedBufferSize = mVideoEncoder->GetSuggestedDecoderBufferSize();
    if (mAudioEncoder != NULL)
    {
        IVideoEncoder *videoEncoder = mVideoEncoder;
        unsigned int audioBufferSize = mAudioEncoder->GetSuggestedDecoderBufferSize();
        if (audioBufferSize > videoEncoder->GetSuggestedDecoderBufferSize())
        {
            aviHeader.suggestedBufferSize = mAudioEncoder->GetSuggestedDecoderBufferSize();
        }
    }
    aviHeader.width = mVideoEncoder->GetWidth();
    aviHeader.height = mVideoEncoder->GetHeight();
    aviHeader.reserved[0] = 0;
    aviHeader.reserved[1] = 0;
    aviHeader.reserved[2] = 0;
    aviHeader.reserved[3] = 0;
    mBufferedWriter.WriteLE(aviHeader.microsecondsPerFrame);
    mBufferedWriter.WriteLE(aviHeader.maxBytesPerSecond);
    mBufferedWriter.WriteLE(aviHeader.paddingGranularity);
    mBufferedWriter.WriteLE(aviHeader.flags);
    mBufferedWriter.WriteLE(aviHeader.totalFrames);
    mBufferedWriter.WriteLE(aviHeader.initialFrames);
    mBufferedWriter.WriteLE(aviHeader.streams);
    mBufferedWriter.WriteLE(aviHeader.suggestedBufferSize);
    mBufferedWriter.WriteLE(aviHeader.width);
    mBufferedWriter.WriteLE(aviHeader.height);
    mBufferedWriter.WriteLE(aviHeader.reserved[0]);
    mBufferedWriter.WriteLE(aviHeader.reserved[1]);
    mBufferedWriter.WriteLE(aviHeader.reserved[2]);
    mBufferedWriter.WriteLE(aviHeader.reserved[3]);

    // The video stream list: "strl", the stream header and the bitmap format.
    mBufferedWriter.WriteLE(AVIUtils::FCC_LIST);
    mBufferedWriter.WriteLE(116u);
    mBufferedWriter.WriteLE(AVIUtils::FCC_strl);
    mBufferedWriter.WriteLE(AVIUtils::FCC_strh);
    mBufferedWriter.WriteLE(static_cast<unsigned int>(sizeof(AVIUtils::AVIStreamHeader)));
    AVIUtils::AVIStreamHeader videoStreamHeader;
    videoStreamHeader.fccType = AVIUtils::FCC_vids;
    videoStreamHeader.fccHandler = mVideoEncoder->GetHandlerFOURCC();
    videoStreamHeader.flags = 0;
    videoStreamHeader.priority = 0;
    videoStreamHeader.language = 0;
    videoStreamHeader.initialFrames = 0;
    videoStreamHeader.scale = mMicrosecondsPerFrame;
    videoStreamHeader.rate = kMicrosecondsPerSecond;
    videoStreamHeader.start = 0;
    videoStreamHeader.length = mTotalFrames;
    videoStreamHeader.suggestedBufferSize = mVideoEncoder->GetSuggestedDecoderBufferSize();
    videoStreamHeader.quality = mVideoEncoder->GetQuality();
    videoStreamHeader.sampleSize = 0;
    videoStreamHeader.frame.x = 0;
    videoStreamHeader.frame.y = 0;
    videoStreamHeader.frame.width = static_cast<unsigned short>(mVideoEncoder->GetWidth());
    videoStreamHeader.frame.height = static_cast<unsigned short>(mVideoEncoder->GetHeight());
    mBufferedWriter.WriteLE(videoStreamHeader.fccType);
    mBufferedWriter.WriteLE(videoStreamHeader.fccHandler);
    mBufferedWriter.WriteLE(videoStreamHeader.flags);
    mBufferedWriter.WriteLE(videoStreamHeader.priority);
    mBufferedWriter.WriteLE(videoStreamHeader.language);
    mBufferedWriter.WriteLE(videoStreamHeader.initialFrames);
    mBufferedWriter.WriteLE(videoStreamHeader.scale);
    mBufferedWriter.WriteLE(videoStreamHeader.rate);
    mBufferedWriter.WriteLE(videoStreamHeader.start);
    mBufferedWriter.WriteLE(videoStreamHeader.length);
    mBufferedWriter.WriteLE(videoStreamHeader.suggestedBufferSize);
    mBufferedWriter.WriteLE(videoStreamHeader.quality);
    mBufferedWriter.WriteLE(videoStreamHeader.sampleSize);
    mBufferedWriter.WriteLE(videoStreamHeader.frame.x);
    mBufferedWriter.WriteLE(videoStreamHeader.frame.y);
    mBufferedWriter.WriteLE(videoStreamHeader.frame.width);
    mBufferedWriter.WriteLE(videoStreamHeader.frame.height);

    mBufferedWriter.WriteLE(AVIUtils::FCC_strf);
    mBufferedWriter.WriteLE(static_cast<unsigned int>(sizeof(AVIUtils::BitmapInfoHeader)));
    AVIUtils::BitmapInfoHeader bitmapInfoHeader;
    bitmapInfoHeader.size = sizeof(AVIUtils::BitmapInfoHeader);
    bitmapInfoHeader.width = mVideoEncoder->GetWidth();
    bitmapInfoHeader.height = mVideoEncoder->GetHeight();
    bitmapInfoHeader.planes = static_cast<unsigned short>(mVideoEncoder->GetNumPlanes());
    bitmapInfoHeader.bitsPerPixel = static_cast<unsigned short>(mVideoEncoder->GetBitsPerPixel());
    bitmapInfoHeader.compression = mVideoEncoder->GetFormatFOURCC();
    bitmapInfoHeader.sizeImage = mVideoEncoder->GetWidth() * mVideoEncoder->GetHeight() * mVideoEncoder->GetBitsPerPixel() / 8;
    bitmapInfoHeader.xPelsPerMeter = 0;
    bitmapInfoHeader.yPelsPerMeter = 0;
    bitmapInfoHeader.colorsUsed = 0;
    bitmapInfoHeader.colorsImportant = 0;
    mBufferedWriter.WriteLE(bitmapInfoHeader.size);
    mBufferedWriter.WriteLE(bitmapInfoHeader.width);
    mBufferedWriter.WriteLE(bitmapInfoHeader.height);
    mBufferedWriter.WriteLE(bitmapInfoHeader.planes);
    mBufferedWriter.WriteLE(bitmapInfoHeader.bitsPerPixel);
    mBufferedWriter.WriteLE(bitmapInfoHeader.compression);
    mBufferedWriter.WriteLE(bitmapInfoHeader.sizeImage);
    mBufferedWriter.WriteLE(bitmapInfoHeader.xPelsPerMeter);
    mBufferedWriter.WriteLE(bitmapInfoHeader.yPelsPerMeter);
    mBufferedWriter.WriteLE(bitmapInfoHeader.colorsUsed);
    mBufferedWriter.WriteLE(bitmapInfoHeader.colorsImportant);

    if (mAudioEncoder != NULL)
    {
        // The audio stream list: "strl", the stream header and the wave format with its extension.
        mBufferedWriter.WriteLE(AVIUtils::FCC_LIST);
        mBufferedWriter.WriteLE(94 + extendedSize);
        mBufferedWriter.WriteLE(AVIUtils::FCC_strl);
        mBufferedWriter.WriteLE(AVIUtils::FCC_strh);
        mBufferedWriter.WriteLE(static_cast<unsigned int>(sizeof(AVIUtils::AVIStreamHeader)));
        AVIUtils::AVIStreamHeader audioStreamHeader;
        audioStreamHeader.fccType = AVIUtils::FCC_auds;
        audioStreamHeader.fccHandler = 0;
        audioStreamHeader.flags = 0;
        audioStreamHeader.priority = 0;
        audioStreamHeader.language = 0;
        audioStreamHeader.initialFrames = 0;
        audioStreamHeader.scale = mAudioEncoder->GetBlockSize();
        audioStreamHeader.rate = mAudioEncoder->GetBitsPerSecond() / 8;
        audioStreamHeader.start = 0;
        audioStreamHeader.length = mTotalAudioBlocks;
        audioStreamHeader.suggestedBufferSize = mAudioEncoder->GetSuggestedDecoderBufferSize();
        audioStreamHeader.quality = mAudioEncoder->GetQuality();
        audioStreamHeader.sampleSize = mAudioEncoder->GetBlockSize();
        audioStreamHeader.frame.x = 0;
        audioStreamHeader.frame.y = 0;
        audioStreamHeader.frame.width = 0;
        audioStreamHeader.frame.height = 0;
        mBufferedWriter.WriteLE(audioStreamHeader.fccType);
        mBufferedWriter.WriteLE(audioStreamHeader.fccHandler);
        mBufferedWriter.WriteLE(audioStreamHeader.flags);
        mBufferedWriter.WriteLE(audioStreamHeader.priority);
        mBufferedWriter.WriteLE(audioStreamHeader.language);
        mBufferedWriter.WriteLE(audioStreamHeader.initialFrames);
        mBufferedWriter.WriteLE(audioStreamHeader.scale);
        mBufferedWriter.WriteLE(audioStreamHeader.rate);
        mBufferedWriter.WriteLE(audioStreamHeader.start);
        mBufferedWriter.WriteLE(audioStreamHeader.length);
        mBufferedWriter.WriteLE(audioStreamHeader.suggestedBufferSize);
        mBufferedWriter.WriteLE(audioStreamHeader.quality);
        mBufferedWriter.WriteLE(audioStreamHeader.sampleSize);
        mBufferedWriter.WriteLE(audioStreamHeader.frame.x);
        mBufferedWriter.WriteLE(audioStreamHeader.frame.y);
        mBufferedWriter.WriteLE(audioStreamHeader.frame.width);
        mBufferedWriter.WriteLE(audioStreamHeader.frame.height);

        mBufferedWriter.WriteLE(AVIUtils::FCC_strf);
        mBufferedWriter.WriteLE(sizeof(AVIUtils::WaveFormatEx_NoPadding) + extendedSize);
        AVIUtils::WaveFormatEx waveFormat;
        waveFormat.formatTag = formatTag;
        waveFormat.channels = static_cast<unsigned short>(mAudioEncoder->GetNumChannels());
        waveFormat.samplesPerSec = mAudioEncoder->GetSamplesPerSecond();
        waveFormat.averageBytesPerSec = mAudioEncoder->GetBitsPerSecond() / 8;
        waveFormat.blockAlign = static_cast<unsigned short>(mAudioEncoder->GetBlockSize());
        waveFormat.bitsPerSample = static_cast<unsigned short>(mAudioEncoder->GetBitsPerSample());
        waveFormat.extendedSize = static_cast<unsigned short>(extendedSize);
        mBufferedWriter.WriteLE(waveFormat.formatTag);
        mBufferedWriter.WriteLE(waveFormat.channels);
        mBufferedWriter.WriteLE(waveFormat.samplesPerSec);
        mBufferedWriter.WriteLE(waveFormat.averageBytesPerSec);
        mBufferedWriter.WriteLE(waveFormat.blockAlign);
        mBufferedWriter.WriteLE(waveFormat.bitsPerSample);
        mBufferedWriter.WriteLE(waveFormat.extendedSize);
        if (extendedSize != 0)
        {
            mBufferedWriter.Write(extendedWAVEInfo, extendedSize);
        }
    }

    // A JUNK chunk pads the headers (RIFF header, hdrl list, JUNK and movi list heads: hdrlSize + 40 bytes) to
    // kHeaderAlignment. Binary bug, kept: its padded size is kHeaderAlignment only for headers shorter than
    // that (they are at most 336 bytes), 0 for longer ones.
    mBufferedWriter.WriteLE(AVIUtils::FCC_JUNK);
    unsigned int headersSize = hdrlSize + 40;
    unsigned int paddedSize = !((headersSize / kHeaderAlignment) + !(headersSize % kHeaderAlignment)) * kHeaderAlignment;
    mBufferedWriter.WriteLE(paddedSize - headersSize);
    mBufferedWriter.Write(static_cast<unsigned char>(0), paddedSize - headersSize);

    mBufferedWriter.WriteLE(AVIUtils::FCC_LIST);
    mBufferedWriter.WriteLE(mNextChunkOffset);
    mBufferedWriter.WriteLE(AVIUtils::FCC_movi);
    return paddedSize;
}

/**
  \brief Hands an audio block to the file as a "01wb" chunk (padded to an even size) and indexes it.
  \param data      The encoded block.
  \param numBytes  Its size.
  \param userData  The MovieEncoder_Avi.
*/
// 0x839DAE60
void MovieEncoder_Avi::EncodeAudioData(unsigned char *data, unsigned int numBytes, void *userData)
{
    if (userData != NULL)
    {
        MovieEncoder_Avi *movieEncoder = static_cast<MovieEncoder_Avi *>(userData);
        movieEncoder->mBufferedWriter.WriteLE(CCUtils::MakeStreamFOURCC('0', '1', AVIUtils::TCC_chunkTypeWAVEbytes));
        movieEncoder->mBufferedWriter.WriteLE(numBytes);
        movieEncoder->mBufferedWriter.Write(data, numBytes);
        movieEncoder->mTotalAudioBlocks += numBytes / movieEncoder->mAudioEncoder->GetBlockSize();
        unsigned int padding = movieEncoder->PadBuffer(numBytes, 2);

        AVIUtils::AVIIndexEntry indexEntry;
        indexEntry.chunkID = CCUtils::MakeStreamFOURCC('0', '1', AVIUtils::TCC_chunkTypeWAVEbytes);
        indexEntry.flags = AVIUtils::AVIINDEXFLAG_KEYFRAME | AVIUtils::AVIINDEXFLAG_NOTIME;
        indexEntry.chunkOffset = movieEncoder->mNextChunkOffset;
        indexEntry.chunkLength = numBytes;
        movieEncoder->AddAVIIndexEntry(indexEntry);

        movieEncoder->mNextChunkOffset += padding + numBytes + sizeof(RIFFUtils::RIFFChunkHeader);
        movieEncoder->mRiffChunkSize += padding + numBytes + sizeof(RIFFUtils::RIFFChunkHeader);
    }
}

/**
  \brief Hands a video frame to the file as a "00dc" chunk (padded to an even size) and indexes it.
  \param data         The encoded frame.
  \param numBytes     Its size.
  \param frameNumber  Not used.
  \param frameType    Key frames are flagged in the index.
  \param userData     The MovieEncoder_Avi.
*/
// 0x839DAF70
void MovieEncoder_Avi::EncodeVideoData(unsigned char *data, unsigned int numBytes, unsigned int frameNumber, IVideoEncoder::FrameType frameType, void *userData)
{
    if (userData != NULL)
    {
        MovieEncoder_Avi *movieEncoder = static_cast<MovieEncoder_Avi *>(userData);
        movieEncoder->mBufferedWriter.WriteLE(CCUtils::MakeStreamFOURCC('0', '0', AVIUtils::TCC_chunkTypeDIBcompressed));
        movieEncoder->mBufferedWriter.WriteLE(numBytes);
        movieEncoder->mBufferedWriter.Write(data, numBytes);
        unsigned int padding = movieEncoder->PadBuffer(numBytes, 2);

        AVIUtils::AVIIndexEntry indexEntry;
        indexEntry.chunkID = CCUtils::MakeStreamFOURCC('0', '0', AVIUtils::TCC_chunkTypeDIBcompressed);
        indexEntry.flags = (frameType == IVideoEncoder::FRAMETYPE_KEYFRAME) ? AVIUtils::AVIINDEXFLAG_KEYFRAME : 0;
        indexEntry.chunkOffset = movieEncoder->mNextChunkOffset;
        indexEntry.chunkLength = numBytes;
        movieEncoder->AddAVIIndexEntry(indexEntry);

        movieEncoder->mNextChunkOffset += padding + numBytes + sizeof(RIFFUtils::RIFFChunkHeader);
        movieEncoder->mRiffChunkSize += padding + numBytes + sizeof(RIFFUtils::RIFFChunkHeader);
    }
}

/**
  \brief Writes 0xFF bytes up to the next multiple of an alignment.
  \param size       Bytes written so far.
  \param alignment  The alignment (a power of two).
  \return           Number of bytes written.
*/
// 0x839DA508
unsigned int MovieEncoder_Avi::PadBuffer(unsigned int size, unsigned int alignment)
{
    unsigned int padding = ((size + alignment - 1) & ~(alignment - 1)) - size;
    mBufferedWriter.Write(static_cast<unsigned char>(0xFF), padding);
    return padding;
}

/**
  \brief Allocates the output buffer (freeing the previous one).
*/
// 0x839DB060
void MovieEncoder_Avi::AllocateBuffer()
{
    FreeBuffer();
    if (mAllocator != NULL)
    {
        unsigned char *buffer = static_cast<unsigned char *>(mAllocator->Alloc(mBufferSize, "AVI Compression Buffer", EA::Allocator::MEM_PERM));
        mBufferedWriter.SetBuffer(buffer, mBufferSize);
    }
    else
    {
        ErrorMessage("MovieEncoder_Avi: Allocator is NULL - unable to allocate compression buffer.");
    }
}

/**
  \brief Frees the output buffer (the writer keeps its pointer).
*/
// 0x839DA908
void MovieEncoder_Avi::FreeBuffer()
{
    unsigned char *buffer = mBufferedWriter.GetBuffer();
    if (buffer != NULL)
    {
        if (mAllocator != NULL)
        {
            mAllocator->Free(buffer, 0);
        }
        else
        {
            ErrorMessage("MovieEncoder_Avi: Allocator is NULL - unable to free compression buffer.");
        }
    }
}

/**
  \brief Appends an index entry; a full index block gets a new one linked after it.
  \param entry  The entry.
*/
// 0x839DA9A0
void MovieEncoder_Avi::AddAVIIndexEntry(AVIUtils::AVIIndexEntry &entry)
{
    if (mActiveAVIIndexBlock != NULL)
    {
        if (mActiveAVIIndexBlock->numEntries == mNumAVIIndexEntriesPerBlock)
        {
            if (mAllocator != NULL)
            {
                mActiveAVIIndexBlock->nextBlock = static_cast<AVIIndexBlock *>(mAllocator->Alloc(sizeof(AVIIndexBlock), "AVI Index Block", EA::Allocator::MEM_PERM));
                mActiveAVIIndexBlock->nextBlock->Reset();
            }
            else
            {
                ErrorMessage("MovieEncoder_Avi: Allocator is NULL - unable to allocate index block.");
            }
            mActiveAVIIndexBlock = mActiveAVIIndexBlock->nextBlock;
        }

        if (mActiveAVIIndexBlock != NULL)
        {
            if (mActiveAVIIndexBlock->entries == NULL)
            {
                if (mAllocator != NULL)
                {
                    mActiveAVIIndexBlock->entries = static_cast<AVIUtils::AVIIndexEntry *>(mAllocator->Alloc(mNumAVIIndexEntriesPerBlock * sizeof(AVIUtils::AVIIndexEntry), "AVI Index Buffer", EA::Allocator::MEM_PERM));
                }
                else
                {
                    ErrorMessage("MovieEncoder_Avi: Allocator is NULL - unable to allocate index buffer.");
                }
            }

            if (mActiveAVIIndexBlock->entries != NULL)
            {
                mActiveAVIIndexBlock->entries[mActiveAVIIndexBlock->numEntries] = entry;
                ++mActiveAVIIndexBlock->numEntries;
                ++mNumAVIIndexEntries;
            }
        }
    }
}

/**
  \brief Frees the index: every block's entries and every block after the first.
*/
// 0x839DAB20
void MovieEncoder_Avi::FreeAVIIndexEntries()
{
    if (mAllocator != NULL)
    {
        for (mActiveAVIIndexBlock = &mFirstIndexBlock; mActiveAVIIndexBlock != NULL;)
        {
            if (mActiveAVIIndexBlock->entries != NULL)
            {
                mAllocator->Free(mActiveAVIIndexBlock->entries, 0);
            }
            AVIIndexBlock *nextBlock = mActiveAVIIndexBlock->nextBlock;
            if (mActiveAVIIndexBlock != &mFirstIndexBlock)
            {
                mAllocator->Free(mActiveAVIIndexBlock, 0);
            }
            mActiveAVIIndexBlock = nextBlock;
        }
        mActiveAVIIndexBlock = &mFirstIndexBlock;
    }
    else
    {
        ErrorMessage("MovieEncoder_Avi: Allocator is NULL - unable to free index buffers.");
    }
}

/**
  \brief Hands a message to the encoding error callback, if one is set.
  \param message  The message.
*/
// 0x839DA558
void MovieEncoder_Avi::ErrorMessage(char *message)
{
    if (mEncodingErrorCallback != NULL)
    {
        mEncodingErrorCallback(message, mEncodingErrorCallbackData);
    }
}

} // namespace movie
} // namespace rw
