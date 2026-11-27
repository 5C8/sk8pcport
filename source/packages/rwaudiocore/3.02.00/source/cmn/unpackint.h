// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Unpack0: decodes integers packed into one to five bytes (the Pack0 format).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\unpackint.h and its PDB the class's members; the code and comments
/// follow EAAudioCore's unpackint.h (the same code). The constants have storage (.rdata 0x8229FB28..0x8229FB54, in
/// declaration order). UnpackUInt32 (Skate 2 PDB, EAAudioCore) is left out: Skate 1 has no copy of it.

#ifndef RW_AUDIO_CORE_UNPACKINT_H
#define RW_AUDIO_CORE_UNPACKINT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

/// Static decoder of the Pack0 format: integers with a higher probability of being close to zero are packed into
/// fewer whole bytes. The packing scheme is documented in the packint.h header of the Simex package.
class Unpack0
{
public:
    // the maximum size of a packed int in bytes
    static const int MAX_READ = 5;
private:
    // (no mask) 1100000 S
    static const int SIGNED_RANGE_1 = 96;
    static const unsigned int UNSIGNED_RANGE_1 = SIGNED_RANGE_1 * 2;

    // (11) 1100000000000 S
    static const int SIGNED_RANGE_2 = 6144 + 96;
    static const unsigned int UNSIGNED_RANGE_2 = SIGNED_RANGE_2 * 2;
    static const int MASK_2 = 0xC000;

    // (1111) 1100000000000000000 S
    static const int SIGNED_RANGE_3 = 393216 + 6144 + 96;
    static const unsigned int UNSIGNED_RANGE_3 = SIGNED_RANGE_3 * 2;
    static const int MASK_3 = 0xF00000;

    // (111111) 1100000000000000000000000 S
    static const int SIGNED_RANGE_4 = 25165824 + 393216 + 6144 + 96;
    static const unsigned int UNSIGNED_RANGE_4 = SIGNED_RANGE_4 * 2;
    static const int MASK_4 = 0xFC000000;

public:
    /**
      \brief Unpacks a signed 32-bit integer.
      \param pSrcBuffer  The packed bytes.
      \param pSymbol     Receives the value.
      \return            The number of bytes consumed from pSrcBuffer.
    */
    // 0x83147CD8
    static int UnpackInt32(void *pSrcBuffer, int *pSymbol)
    {
        unsigned char *pSrc = static_cast<unsigned char *>(pSrcBuffer);
        int bytesRead = 0;
        int maskedByte = pSrc[0];
        int signBit = 0;
        int value = 0;

        if (maskedByte < 0xC0)
        {
            // value is packed into 1 byte without a mask
            value = pSrc[0] >> 1;
            signBit = pSrc[0] & 1;
            bytesRead = 1;
        }
        else if (maskedByte < 0xF0)
        {
            // value is packed into 2 bytes
            value = pSrc[0] << 8;
            value |= pSrc[1];
            value &= ~MASK_2;
            value >>= 1;
            value += SIGNED_RANGE_1;
            signBit = pSrc[1] & 1;
            bytesRead = 2;
        }
        else if (maskedByte < 0xFC)
        {
            // value is packed into 3 bytes
            value = pSrc[0] << 16;
            value |= pSrc[1] << 8;
            value |= pSrc[2];
            value &= ~MASK_3;
            value >>= 1;
            value += SIGNED_RANGE_2;
            signBit = pSrc[2] & 1;
            bytesRead = 3;
        }
        else if (maskedByte < 0xFF)
        {
            // value is packed into 4 bytes
            value = pSrc[0] << 24;
            value |= pSrc[1] << 16;
            value |= pSrc[2] << 8;
            value |= pSrc[3];
            value &= ~MASK_4;
            value >>= 1;
            value += SIGNED_RANGE_3;
            signBit = pSrc[3] & 1;
            bytesRead = 4;
        }
        else
        {
            // value is in raw form following the escape byte
            value = pSrc[1] << 24;
            value |= pSrc[2] << 16;
            value |= pSrc[3] << 8;
            value |= pSrc[4];
            bytesRead = 5;
        }

        // correct for sign if the value was negative
        if (signBit != 0)
        {
            value = -value;
            --value;
        }

        // write out the unpacked value
        *pSymbol = value;
        return bytesRead;
    }
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_UNPACKINT_H
