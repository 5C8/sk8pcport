// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::DigitalSig: signature of a memory card save.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_DIGITALSIG_H
#define BE_BEMEMORYCARD_DEV_INCLUDE_DIGITALSIG_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Memcard {

/// 16-byte signature of a block of save data (MD5 hashes RSA-transformed with the game's key), stored in
/// the save and compared on load.
class DigitalSig
{
public:
    enum
    {
        SIG_BYTES = 16,
    };

private:
    unsigned char mBytes[16];

public:
    DigitalSig()
    {
    }

    bool operator==(const DigitalSig &) const;

    void Calculate(unsigned char *data, int numBytes);
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_DIGITALSIG_H
