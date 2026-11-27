// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ByteStream: reads and writes bytes, values and strings in a buffer the caller owns (network
/// messages, simulation commands, memory card replays, character recipes).

#ifndef UTIL_BYTESTREAM_H
#define UTIL_BYTESTREAM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "xcore/impl/assert.h"

namespace Sk8 {

/// A cursor over an attached byte buffer: reads and writes copy bytes at the current position and
/// advance it. A read or write that does not fit in what is left copies nothing and sets the error
/// flag. Values are copied as they are in memory (no byte swapping).
class ByteStream
{
    char *mData;
    unsigned int mSize;
    unsigned int mPos;
    bool mError;

    // Not copyable (declared, never defined).
    ByteStream(const ByteStream &);
    ByteStream &operator=(const ByteStream &);

public:
    ByteStream();

    ~ByteStream();

    /**
      \brief Starts reading or writing the buffer data of size bytes, at its start.
      \param data  The buffer (asserted non-NULL).
      \param size  Its size in bytes (asserted non-zero).
    */
    void Attach(char *data, unsigned int size);

    /**
      \brief Detaches the buffer: the stream is as a new one (no data, position 0, no error).
    */
    void Reset();

    /*
      Accessors:
        HadError           whether a read or write did not fit (ClearError resets the flag),
        GetSize            the size of the attached buffer,
        GetDataPtr         its start,
        GetCurrentDataPtr  the current position in it,
        GetPos             the current position (the bytes read or written so far),
        SetPos             moves the position (asserted inside the buffer),
        IsValid            whether a non-empty buffer is attached.
      Each sits on its original line (SetPos on 69, the line its assert reports); the comments
      give the addresses of their out-of-line copies.
    */

    bool HadError() const { return mError; }                                 // 0x82A5FFC8
    void ClearError() { mError = false; }                                    // 0x82CBE238
    unsigned int GetSize() const { return mSize; }                           // 0x82A15C38
    const char *GetDataPtr() const { return mData; }                         // 0x82C1D480
    const char *GetCurrentDataPtr() const { return &mData[mPos]; }           // 0x82EB6D50
    unsigned int GetPos() const { return mPos; }                             // 0x82A15C48
    void SetPos(unsigned int pos) { XCORE_ASSERT(pos<=mSize); mPos = pos; }  // 0x82CBE248
    bool IsValid() const { return mData != NULL && mSize != 0; }             // 0x833B1D78

    /**
      \brief Copies bytes from the stream to dest (asserts that they fit).
      \return  bytes, or 0 when fewer were left (nothing is copied and the error flag is set).
    */
    unsigned int ReadBytes(char *dest, unsigned int bytes);

    /**
      \brief Copies bytes from source to the stream.
      \return  bytes, or 0 when they do not fit (nothing is copied and the error flag is set).
    */
    unsigned int WriteBytes(const char *source, unsigned int bytes);

    unsigned int ReadString(char *buffer, unsigned int maxLength);

    unsigned int ReadString(eastl::basic_string<char,eastl::allocator> &str);

    /// Writes the length of buffer (4 bytes) and then its characters, without the terminator.
    unsigned int WriteString(const char *buffer);

    /// Reads count values of type T into dest (sizeof(T) * count bytes); returns ReadBytes' result.
    // 0x82A15958: Read<float>
    template <typename T>
    unsigned int Read(T *dest, unsigned int count)
    {
        return ReadBytes(reinterpret_cast<char *>(dest), sizeof(T) * count);
    }

    /// Reads one value of type T.
    // 0x82A16090: Read<unsigned int>
    template <typename T>
    unsigned int Read(T &dest)
    {
        return ReadBytes(reinterpret_cast<char *>(&dest), sizeof(T));
    }

    /// Reads an enumerator written by WriteEnum (4 bytes) straight into dest.
    // 0x82A16140: ReadEnum<Sk8::AI::AIClientType>
    template <typename T>
    unsigned int ReadEnum(T &dest)
    {
        return ReadBytes(reinterpret_cast<char *>(&dest), sizeof(int));
    }

    /// Writes count values of type T from src (sizeof(T) * count bytes); returns WriteBytes' result.
    // 0x82A15948: Write<float>
    template <typename T>
    unsigned int Write(const T *src, unsigned int count)
    {
        return WriteBytes(reinterpret_cast<const char *>(src), sizeof(T) * count);
    }

    /// Writes one value of type T.
    // 0x82A16070: Write<unsigned short>
    template <typename T>
    unsigned int Write(const T &src)
    {
        return WriteBytes(reinterpret_cast<const char *>(&src), sizeof(T));
    }

    /// Writes an enumerator as an int (4 bytes).
    // 0x82A16100: WriteEnum<Sk8::AI::AIClientType>
    template <typename T>
    unsigned int WriteEnum(const T &src)
    {
        const int value = src;
        return Write(value);
    }

    // 0x833B6E30
    unsigned int WriteString(const eastl::basic_string<char,eastl::allocator> &str)
    {
        return WriteString(str.c_str());
    }
};

} // namespace Sk8

#endif // UTIL_BYTESTREAM_H
