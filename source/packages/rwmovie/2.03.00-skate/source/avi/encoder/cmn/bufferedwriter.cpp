// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::BufferedWriter: the output buffer of the AVI movie encoder, which hands its contents with their
/// file position to the encoded-data callback whenever it fills or the write position moves outside it.
/// The rwmovie_avi library shipped without debug info, so this file was rebuilt from the binary (layout, names of
/// locals are reconstructions; parameter names from the Skate 2 PDB, rwmovie 3.01.01).

#include "rwmovie/encoders/bufferedwriter.h"

#include <string.h>

#if defined(EA_PLATFORM_XENON)
#include "endian/big/endian.h"
#else
#include "endian/endian.h"      // the host's byte order (big/ or little/endian.h)
#endif

namespace rw {
namespace movie {

/**
  \brief Constructs a writer with no callback and no buffer.
*/
// 0x839DB270
BufferedWriter::BufferedWriter()
    : mEncodedDataCallback(0)
    , mEncodedDataCallbackData(0)
    , mBuffer(0)
    , mBufferSize(0)
    , mBufferPos(0)
    , mBufferRemotePos(0)
    , mRemoteSize(0)
    , mRemotePos(0)
{
}

/**
  \brief Destroys the writer (the buffer belongs to the caller).
*/
// 0x839DB298
BufferedWriter::~BufferedWriter()
{
}

/**
  \brief Sets the callback that receives the buffered data.
  \param callback      Called with the data, its size, a seek offset, the offset's origin and callbackData.
  \param callbackData  Passed to the callback.
*/
// 0x839DB2A0
void BufferedWriter::SetEncodedDataCallback(void (*callback)(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *),
                                            void *callbackData)
{
    mEncodedDataCallback = callback;
    mEncodedDataCallbackData = callbackData;
}

/**
  \brief Returns the callback that receives the buffered data.
*/
// 0x839DB2B0
void (*BufferedWriter::GetEncodedDataCallback())(unsigned char *, unsigned int, int, IMovieEncoder::DataWriteOrigin, void *)
{
    return mEncodedDataCallback;
}

/**
  \brief Sets the buffer to collect the data in and empties it.
  \param buffer      The buffer.
  \param bufferSize  Its size in bytes.
*/
// 0x839DB2B8
void BufferedWriter::SetBuffer(unsigned char *buffer, unsigned int bufferSize)
{
    mBuffer = buffer;
    mBufferSize = bufferSize;
    mBufferPos = 0;
}

/**
  \brief Returns the buffer the data is collected in.
*/
// 0x839DB2D0
unsigned char *BufferedWriter::GetBuffer()
{
    return mBuffer;
}

/**
  \brief Hands the buffered data to the callback and empties the buffer. The data goes to the file position the
         buffer started at: when that is where the last flush ended, the callback is told the start, the end or the
         current position, otherwise the offset to seek from the current position first.
*/
// 0x839DB2D8
void BufferedWriter::FlushBuffer()
{
    if (mEncodedDataCallback)
    {
        if (mRemotePos == mBufferRemotePos)
        {
            if (mRemotePos == 0)
            {
                mEncodedDataCallback(mBuffer, mBufferPos, 0, IMovieEncoder::DATAWRITEORIGIN_START, mEncodedDataCallbackData);
                mRemotePos += mBufferPos;
            }
            else if (mRemotePos == mRemoteSize)
            {
                mEncodedDataCallback(mBuffer, mBufferPos, 0, IMovieEncoder::DATAWRITEORIGIN_END, mEncodedDataCallbackData);
                mRemotePos += mBufferPos;
            }
            else
            {
                mEncodedDataCallback(mBuffer, mBufferPos, 0, IMovieEncoder::DATAWRITEORIGIN_CURRENT, mEncodedDataCallbackData);
                mRemotePos += mBufferPos;
            }
        }
        else
        {
            mEncodedDataCallback(mBuffer, mBufferPos, mBufferRemotePos - mRemotePos, IMovieEncoder::DATAWRITEORIGIN_CURRENT,
                                 mEncodedDataCallbackData);
            mRemotePos = mBufferPos + mBufferRemotePos;
        }

        if (mRemotePos > mRemoteSize)
        {
            mRemoteSize = mRemotePos;
        }
        mBufferRemotePos += mBufferPos;
        mBufferPos = 0;
    }
}

/**
  \brief Moves the write position. A move that stays inside the buffer (and the buffer is at the end of the
         data) only moves the buffer position; otherwise the buffer is flushed and starts at the new position.
  \param offset  The new position, relative to origin.
  \param origin  Start of the data, its end, or the current position.
*/
// 0x839DB3E0
void BufferedWriter::Seek(int offset, IMovieEncoder::DataWriteOrigin origin)
{
    // The move relative to the current write position.
    int delta = offset;
    if (origin == IMovieEncoder::DATAWRITEORIGIN_START)
    {
        delta = offset - mBufferRemotePos - mBufferPos;
    }
    else if (origin == IMovieEncoder::DATAWRITEORIGIN_END)
    {
        delta = mRemoteSize - mBufferRemotePos - mBufferPos + offset;
    }

    if (delta != 0)
    {
        int newBufferPos = mBufferPos + delta;
        if (newBufferPos > 0 && newBufferPos < mBufferSize && mBufferRemotePos == mRemoteSize)
        {
            mBufferPos = newBufferPos;
        }
        else
        {
            FlushBuffer();
            mBufferRemotePos += delta;
        }
    }
}

/**
  \brief Writes bytes, flushing the buffer each time it fills.
  \param data      The bytes.
  \param numBytes  How many.
*/
// 0x839DB4A0
void BufferedWriter::Write(unsigned char *data, unsigned int numBytes)
{
    for (int bytesLeft = numBytes; bytesLeft > 0;)
    {
        int chunkSize = mBufferSize - mBufferPos;
        if (chunkSize > bytesLeft)
        {
            chunkSize = bytesLeft;
        }
        memcpy(mBuffer + mBufferPos, data, chunkSize);
        mBufferPos += chunkSize;
        if (mBufferPos == mBufferSize)
        {
            FlushBuffer();
        }
        bytesLeft -= chunkSize;
        data += chunkSize;
    }
}

/**
  \brief Moves the write position, then writes bytes there.
  \param data      The bytes.
  \param numBytes  How many.
  \param offset    The position, relative to origin.
  \param origin    Start of the data, its end, or the current position.
*/
// 0x839DB528
void BufferedWriter::Write(unsigned char *data, unsigned int numBytes, int offset, IMovieEncoder::DataWriteOrigin origin)
{
    Seek(offset, origin);
    Write(data, numBytes);
}

/**
  \brief Writes a byte value count times, flushing the buffer each time it fills.
  \param byte   The value.
  \param count  How many times.
*/
// 0x839DB568
void BufferedWriter::Write(unsigned char byte, unsigned int count)
{
    for (int bytesLeft = count; bytesLeft > 0;)
    {
        int chunkSize = mBufferSize - mBufferPos;
        if (chunkSize > bytesLeft)
        {
            chunkSize = bytesLeft;
        }
        memset(mBuffer + mBufferPos, byte, chunkSize);
        mBufferPos += chunkSize;
        if (mBufferPos == mBufferSize)
        {
            FlushBuffer();
        }
        bytesLeft -= chunkSize;
    }
}

/**
  \brief Writes a 16-bit value in little-endian byte order.
  \param data  The value.
*/
// 0x839DB5E8
void BufferedWriter::WriteLE(unsigned short data)
{
    if (mBufferSize - mBufferPos < static_cast<int>(sizeof(data)))
    {
        FlushBuffer();
    }
    *reinterpret_cast<unsigned short *>(mBuffer + mBufferPos) = EA::Endian::little_endian(data);
    mBufferPos += sizeof(data);
}

/**
  \brief Writes a 32-bit value in little-endian byte order.
  \param data  The value.
*/
// 0x839DB660
void BufferedWriter::WriteLE(unsigned int data)
{
    if (mBufferSize - mBufferPos < static_cast<int>(sizeof(data)))
    {
        FlushBuffer();
    }
    *reinterpret_cast<unsigned int *>(mBuffer + mBufferPos) = EA::Endian::little_endian(data);
    mBufferPos += sizeof(data);
}

/**
  \brief Meant to write a 16-bit value in big-endian byte order.
  \param data  The value.
*/
// 0x839DB6E0
void BufferedWriter::WriteBE(unsigned short data)
{
    if (mBufferSize - mBufferPos < static_cast<int>(sizeof(data)))
    {
        FlushBuffer();
    }
    // Binary bug, kept: the binary byte-swaps here too (the same code as WriteLE), so on this big-endian host
    // the value is written little-endian. Nothing in the binary calls WriteBE.
    *reinterpret_cast<unsigned short *>(mBuffer + mBufferPos) = EA::Endian::little_endian(data);
    mBufferPos += sizeof(data);
}

/**
  \brief Meant to write a 32-bit value in big-endian byte order.
  \param data  The value.
*/
// 0x839DB758
void BufferedWriter::WriteBE(unsigned int data)
{
    if (mBufferSize - mBufferPos < static_cast<int>(sizeof(data)))
    {
        FlushBuffer();
    }
    // Binary bug, kept: byte-swapped like WriteLE (see WriteBE(unsigned short)).
    *reinterpret_cast<unsigned int *>(mBuffer + mBufferPos) = EA::Endian::little_endian(data);
    mBufferPos += sizeof(data);
}

} // namespace movie
} // namespace rw
