// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMsgReader: reads the ids, lengths and values of Juice messages out of a receive buffer.

#include "juicecore/juicemsgreader.h"
#include "juicecore/juiceutil.h"
#include "juicecore/juicedebugsystem.h"

#include <string.h>

namespace Juice {

/**
  \brief JuiceMsgReader constructor; InitReader sets up the buffer.
*/
// 0x83713C90
JuiceMsgReader::JuiceMsgReader()
{
}

/**
  \brief JuiceMsgReader destructor; the buffer belongs to the caller.
*/
// 0x83713CB0
JuiceMsgReader::~JuiceMsgReader()
{
}

/**
  \brief Prepares the reader for use.
  \param pBuffer            The block of memory the reader parses.
  \param size               The size of pBuffer.
  \param preLoadedDataSize  How much data is already in the buffer, likely 0.
*/
// 0x83713CC8
void JuiceMsgReader::InitReader(char *pBuffer, unsigned int size, unsigned int preLoadedDataSize)
{
    JUICE_ASSERT(preLoadedDataSize <= size);
    mInitialized = true;
    mpBuffer = pBuffer;
    mBufferSize = size;
    mBufferCursor = 0;
    mBufferFilledLength = preLoadedDataSize;
    mCommandLength = 0;
    mExpectedCommandLength = 0;
}

/**
  \brief Starts reading from the beginning of data that was received straight into the buffer.
  \param preLoadedDataSize  How many bytes the buffer now holds.
*/
// 0x83713D60
void JuiceMsgReader::LoadData(unsigned int preLoadedDataSize)
{
    JUICE_ASSERT(preLoadedDataSize <= mBufferSize);
    mBufferCursor = 0;
    mBufferFilledLength = preLoadedDataSize;
    mCommandLength = 0;
    mExpectedCommandLength = 0;
}

/**
  \brief Copies data into the buffer and starts reading from its beginning.
  \param pData  The data to read.
  \param size   The size of pData in bytes.
*/
// 0x83713DD0
void JuiceMsgReader::LoadData(const char *pData, unsigned int size)
{
    JUICE_ASSERT(size <= mBufferSize);
    mBufferCursor = 0;
    mBufferFilledLength = size;
    mCommandLength = 0;
    mExpectedCommandLength = 0;
    memcpy(mpBuffer, pData, mBufferFilledLength);
}

/**
  \brief Checks whether at least length bytes are still unread.
  \param length  The number of bytes wanted.
  \return        true if at least length unread bytes are in the buffer.
*/
// 0x83713E58
bool JuiceMsgReader::HasNBytes(unsigned int length)
{
    JUICE_ASSERT(mInitialized);
    ReadEvent();
    if ((mBufferFilledLength - mBufferCursor) >= length)
    {
        return true;
    }
    else
    {
        return false;
    }
}

/**
  \brief Checks whether any byte is still unread.
  \return  true if the buffer holds unread bytes.
*/
// 0x83713ED8
bool JuiceMsgReader::HasUnprocessedMsg()
{
    return HasNBytes(1);
}

/**
  \brief Reads the length of the next message; called first for each message, after the
         previous one has been read completely.
  \return  The message length, also kept as the length expected to be read for it.
*/
// 0x83713F08
unsigned int JuiceMsgReader::GetMsgLength()
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT((mBufferCursor + sizeof(int)) <= mBufferFilledLength);
    // Was all of the previous message read?
    JUICE_ASSERT(mExpectedCommandLength == mCommandLength);
    mCommandLength = 0;
    mExpectedCommandLength = GetInt();
    return mExpectedCommandLength;
}

/**
  \brief Reads the next 4 bytes as an int (the server sends ints little-endian) and advances.
  \return  The int.
*/
// 0x83713FA0
int JuiceMsgReader::GetInt()
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT((mBufferCursor + sizeof(int)) <= mBufferFilledLength);
    int ret = 0;

    ret = 0x000000FF & (mpBuffer[mBufferCursor]);
    ret += 0x0000FF00 & (mpBuffer[mBufferCursor + 1] << 8);
    ret += 0x00FF0000 & (mpBuffer[mBufferCursor + 2] << 16);
    ret += 0xFF000000 & (mpBuffer[mBufferCursor + 3] << 24);

    mBufferCursor += sizeof(int);
    mCommandLength += sizeof(int);
    ReadEvent();
    return ret;
}

/**
  \brief Reads the next byte as a char and advances.
  \return  The char.
*/
// 0x837140F0
char JuiceMsgReader::GetChar()
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT((mBufferCursor + sizeof(char)) <= mBufferFilledLength);
    char retChar = mpBuffer[mBufferCursor];
    mBufferCursor += sizeof(char);
    mCommandLength += sizeof(char);
    ReadEvent();
    return retChar;
}

/**
  \brief Reads the next 4 bytes as a float (sent little-endian) and advances.
  \return  The float.
*/
// 0x837141A0
float JuiceMsgReader::GetFloat()
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT((mBufferCursor + sizeof(float)) <= mBufferFilledLength);
    const float *fPtr = reinterpret_cast<const float *>(&mpBuffer[mBufferCursor]);

    // The bytes are swapped in place, in the message buffer itself, and then copied out.
    Util::EndianSwitch(&mpBuffer[mBufferCursor], sizeof(float));
    float f;
    memcpy(&f, fPtr, sizeof(float));

    mBufferCursor += sizeof(float);
    mCommandLength += sizeof(float);
    ReadEvent();
    return f;
}

/**
  \brief Reads a null-terminated string and advances past its terminator.
  \return  The string, inside the message buffer: copy it if it is needed after the next read,
           the buffer is reused.
*/
// 0x83714280
char *JuiceMsgReader::GetString()
{
    JUICE_ASSERT(mInitialized);
    char *retString = &mpBuffer[mBufferCursor];
    int length = strlen(retString) + 1;
    JUICE_ASSERT((mBufferCursor + length) <= mBufferFilledLength);
    mBufferCursor += length;
    mCommandLength += length;
    ReadEvent();
    return retString;
}

/**
  \brief Reads a byte count (an int) and then that many bytes, and advances.
  \param length  Receives the byte count.
  \return        The bytes, inside the message buffer (valid until the buffer is reused).
*/
// 0x83714350
char *JuiceMsgReader::GetBytes(unsigned int &length)
{
    length = GetInt();
    JUICE_ASSERT((mBufferCursor + length) <= mBufferFilledLength);
    mBufferCursor += length;
    mCommandLength += length;
    ReadEvent();
    return &mpBuffer[mBufferCursor - length];
}

/**
  \brief Reads length bytes and advances.
  \param length  The number of bytes to read.
  \return        The bytes, inside the message buffer (valid until the buffer is reused).
*/
// 0x83714420
char *JuiceMsgReader::GetNBytes(unsigned int length)
{
    JUICE_ASSERT((mBufferCursor + length) <= mBufferFilledLength);
    mBufferCursor += length;
    mCommandLength += length;
    ReadEvent();
    return &mpBuffer[mBufferCursor - length];
}

/**
  \brief Reads the id of the message (an int) and advances.
  \return  The Command the message carries.
*/
// 0x837144D0
Command JuiceMsgReader::GetMsgID()
{
    JUICE_ASSERT(mInitialized);
    JUICE_ASSERT((mBufferCursor + sizeof(int)) <= mBufferFilledLength);
    int ret = GetInt();
    return static_cast<Command>(ret);
}

/**
  \brief Returns the next byte as a char without advancing.
  \return  The char.
*/
// 0x83714538
char JuiceMsgReader::PeekChar()
{
    JUICE_ASSERT((mBufferCursor + sizeof(char)) <= mBufferFilledLength);
    char retChar = mpBuffer[mBufferCursor];
    return retChar;
}

/**
  \brief Empties the buffer: all data in it is dropped.
*/
// 0x83714598
void JuiceMsgReader::ResetReadBuffer()
{
    mBufferFilledLength = 0;
    mBufferCursor = 0;
    mCommandLength = 0;
    mExpectedCommandLength = 0;
}

} // namespace Juice
