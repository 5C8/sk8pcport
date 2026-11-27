// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::BitGetter, a big endian bit stream reader.

#ifndef RW_AUDIO_CORE_PRIVATE_BITGETTER_H
#define RW_AUDIO_CORE_PRIVATE_BITGETTER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

/// Reads bit fields most significant bit first from a byte buffer (the MPEG decoders' bit reader).
class BitGetter
{
    unsigned char *mpBitBuffer;
    unsigned int mBitPosition;

public:
    // 0x83128658
    BitGetter()
    {
    }

    // 0x83128660
    ~BitGetter()
    {
    }

    // 0x83128668
    void SetBitBuffer(void *pBuffer)
    {
        mpBitBuffer = static_cast<unsigned char *>(pBuffer);
        mBitPosition = 0;
    }

    // 0x83128678
    unsigned int GetBitPosition()
    {
        return mBitPosition;
    }

    /**
      \brief Reads the next bits of the stream, a byte at a time.
      \param numBits  Number of bits (at most 32).
      \return         The bits, the first one read in the highest position.
    */
    // 0x83128680
    unsigned int GetBits(unsigned int numBits)
    {
        unsigned int val = 0;

        while (numBits > 0)
        {
            unsigned index = mBitPosition / 8;
            unsigned bitpos = mBitPosition % 8;
            // bits left in this byte, at most the ones still wanted
            unsigned nbits = 8 - bitpos;

            if (nbits > numBits)
                nbits = numBits;

            val = (val << nbits) | ((mpBitBuffer[index] >> (8 - bitpos - nbits)) & ((1 << nbits) - 1));
            mBitPosition += nbits;
            numBits -= nbits;
        }
        return val;
    }
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_BITGETTER_H
