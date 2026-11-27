// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Four-character codes of the game's network messages and blobs.

#ifndef NET_NETFOURCC_H
#define NET_NETFOURCC_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Net {

/// A four-character code as a big-endian integer, NUL-terminated so c_str() can print it.
class FourCC
{
    unsigned int mCode;
    unsigned int mNull;

public:
    FourCC(unsigned int code)
    : mCode(code),
      mNull(0)
    {
    }

    FourCC(const char (&)[2]);

    FourCC(const char (&)[3]);

    FourCC(const char (&code)[4])
    : mCode(0),
      mNull(0)
    {
        // A three-letter code is padded with a space.
        mCode = (code[0] << 24) | (code[1] << 16) | (code[2] << 8) | ' ';
    }

    FourCC(const char (&code)[5])
    : mCode(0),
      mNull(0)
    {
        mCode = (((((code[0] << 8) | code[1]) << 8) | code[2]) << 8) | code[3];
    }

    operator unsigned int() const
    {
        return mCode;
    }

    unsigned int value() const
    {
        return mCode;
    }

    const char *c_str() const
    {
        // mCode is followed by mNull, so the code reads as a C string (in big-endian byte order).
        return (const char *)this;
    }
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETFOURCC_H
