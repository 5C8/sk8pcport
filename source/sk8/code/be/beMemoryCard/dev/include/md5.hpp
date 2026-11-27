// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::MD5: MD5 message digest of memory card data (signatures, save checks).

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_MD5_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_MD5_HPP

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Memcard {

/// MD5 hasher (RFC 1321): Update with data, then GetRaw (16 bytes) or GetString (hex); the digest is
/// computed once, and the next Update starts a new hash.
class MD5
{
    unsigned int uCount;
    unsigned int uRegs[4];
    unsigned char strData[64];
    bool computed;
    unsigned char rawMD5[16];
    unsigned char strMD5[33];

public:
    MD5()
    {
        Reset();
    }

    virtual ~MD5()
    {
    }

    void Update(const void *buffer, int length);

    void *GetRaw();

    const char *GetString();

    const unsigned char operator[](int);

    operator const char *();

    operator const unsigned char *();

    int GetRawLength()
    {
        return computed ? 16 : 0;
    }

    int GetStringLength();

    void Reset()
    {
        uCount = 0;
        uRegs[0] = 0x67452301;
        uRegs[1] = 0xEFCDAB89;
        uRegs[2] = 0x98BADCFE;
        uRegs[3] = 0x10325476;
        computed = false;
    }

private:
    void _Transform();

    void _Final();
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_MD5_HPP
