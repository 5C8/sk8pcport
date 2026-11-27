// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ByteStream's out-of-line members: construction, attaching and detaching a buffer, and the
/// byte and string reads and writes the inline accessors and templates are built on.

#include "ByteStream.h"

#include <string.h>

namespace Sk8 {

/**
  \brief Creates a stream with no buffer attached (Attach gives it one).
*/
// 0x833B2DC8
ByteStream::ByteStream()
:   mData(NULL),
    mSize(0),
    mPos(0),
    mError(false)
{
}

/**
  \brief Detaches the buffer; the stream never owns it, so nothing is freed.
*/
// 0x833B3E08
ByteStream::~ByteStream()
{
    mData = NULL;
    mSize = 0;
    mPos = 0;
    mError = false;
}

/**
  \brief Starts reading or writing the buffer data, at its start.
  \param data  The buffer (asserted non-NULL).
  \param size  Its size in bytes (asserted non-zero).
*/
// 0x833B3E20
// (#line: body from line 36 as in the original file; the assert reports line 37.)
void ByteStream::Attach(char *data, unsigned int size)
#line 36
{
    XCORE_ASSERT(data && size);
    mData = data;
    mSize = size;
    mPos = 0;
    mError = false;
}

/**
  \brief Detaches the buffer: the stream is as a new one (no data, position 0, no error).
*/
// 0x833B2DE0
void ByteStream::Reset()
{
    mData = NULL;
    mSize = 0;
    mPos = 0;
    mError = false;
}

/**
  \brief Copies bytes from the current position to dest and advances past them.
  \param dest   Where the bytes go.
  \param bytes  How many bytes to read.
  \return       bytes, or 0 when fewer are left (asserts; nothing is copied, the error flag is set).
*/
// 0x833B2DF8
// (#line: body on lines 56-71 as in the original file; the asserts report lines 57 and 67.)
unsigned int ByteStream::ReadBytes(char *dest, unsigned int bytes)
#line 56
{
    XCORE_ASSERT(IsValid());

    if (mSize - mPos >= bytes)
    {
        memcpy(dest, &mData[mPos], bytes);
        mPos += bytes;
        return bytes;
    }
    else
    {
        XCORE_ASSERT(0);
        mError = true;
        return 0;
    }
}

/**
  \brief Copies bytes from source to the current position and advances past them.
  \param source  The bytes to write.
  \param bytes   How many bytes to write.
  \return        bytes, or 0 when they do not fit (nothing is copied, the error flag is set).
*/
// 0x833B2EC0
// (#line: body from line 76 as in the original file; the assert reports line 77.)
unsigned int ByteStream::WriteBytes(const char *source, unsigned int bytes)
#line 76
{
    XCORE_ASSERT(IsValid());

    if (mSize - mPos >= bytes)
    {
        memcpy(&mData[mPos], source, bytes);
        mPos += bytes;
        return bytes;
    }
    else
    {
        // Unlike ReadBytes, a write that does not fit does not assert: only the error flag
        // reports it (HadError).
        mError = true;
        return 0;
    }
}

/**
  \brief Reads a string written by WriteString: its length (4 bytes), then its characters.
  \param str  Receives the characters. Its size becomes the length + 1: the terminator written
              after the characters stays in the string as its last character.
  \return     The bytes read (fewer than 4 + the length when the data ran out).
*/
// 0x833B7A78
unsigned int ByteStream::ReadString(eastl::basic_string<char,eastl::allocator> &str)
{
    unsigned int length = 0;
    unsigned int bytesRead = ReadBytes((char *)&length, sizeof(length));

    str.resize(length + 1);
    bytesRead += ReadBytes(&str[0], length);
    str[length] = 0;
    return bytesRead;
}

/**
  \brief Reads a string written by WriteString into a buffer of maxLength + 1 characters.
  \param buffer     Receives at most maxLength characters and a terminator.
  \param maxLength  The most characters to read.
  \return           The bytes read.
*/
// 0x833B6BA0
unsigned int ByteStream::ReadString(char *buffer, unsigned int maxLength)
{
    unsigned int length = 0;
    unsigned int bytesRead = ReadBytes((char *)&length, sizeof(length));

    // A longer string is cut to maxLength characters; the rest of it is not skipped, so the next
    // read starts there.
    if (length > maxLength)
        length = maxLength;
    bytesRead += ReadBytes(buffer, length);
    buffer[length] = 0;
    return bytesRead;
}

/**
  \brief Writes buffer as its length (4 bytes) and then its characters, without the terminator.
  \param buffer  The string to write.
  \return        The bytes written (0 for a part that did not fit).
*/
// 0x833B6C00
unsigned int ByteStream::WriteString(const char *buffer)
{
    unsigned int length = strlen(buffer);
    unsigned int bytesWritten = WriteBytes((const char *)&length, sizeof(length));

    bytesWritten += WriteBytes(buffer, length);
    return bytesWritten;
}

} // namespace Sk8
