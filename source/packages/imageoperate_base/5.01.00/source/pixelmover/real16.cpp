// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RwReal16 conversions: 16 bit (half) floats to 32 bit floats and back, bit by bit.

#include "private_real16.h"

#include "rw/core/debug/debug.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Converts a half float to a float.
  \param out  The float to write.
  \param in   The half float (1 sign bit, 5 exponent bits biased by 15, 10 mantissa bits).
*/
// 0x8346BDB8
void RwReal16::Tofloat32_t(float *out, const RwReal16 &in)




{
    unsigned int result;



    rwASSERT(out != NULL);
    const unsigned int half = in.mData;
    unsigned int exponent = (half >> 10) & 0x1F;
    unsigned int mantissa = half & 0x3FF;
    const unsigned int sign = (half & 0x8000) << 16;

    if (exponent == 31)
    {
        // Infinity or NaN. The exponent field is set to 0xFF << 10 (not << 23) as the binary does,
        // so the result is a small number, not an infinity.
        if (mantissa != 0)
        {
            result = (mantissa << 13) | sign | (0xFF << 10);
        }
        else
        {
            result = sign | (0xFF << 10);
        }
    }
    else
    {
        if (exponent != 0)
        {
            // Normal: rebias the exponent from 15 to 127.
            exponent += 127 - 15;
            mantissa <<= 13;
        }
        else if (mantissa != 0)
        {
            // Denormal: shift the mantissa up until its leading one reaches the implicit bit.
            mantissa <<= 13;
            exponent = 127 - 15 + 1;
            while ((mantissa & 0x400000) == 0)
            {
                mantissa <<= 1;
                --exponent;
            }
            --exponent;
            mantissa = (mantissa << 1) & 0x7FFFFF;
        }

        result = (exponent << 23) | (mantissa | sign);
    }

    *reinterpret_cast<unsigned int *>(out) = result;
}

/**
  \brief Converts a float to a half float, truncating the mantissa.
  \param out  The half float to write.
  \param in   The float.
*/
// 0x8346BED0
void RwReal16::Fromfloat32_t(RwReal16 *out, const float &in)











































{
    unsigned short result;



    rwASSERT(out != NULL);
    const unsigned int bits = *reinterpret_cast<const unsigned int *>(&in);
    unsigned int exponent = (bits >> 23) & 0xFF;
    unsigned int mantissa = bits & 0x7FFFFF;
    const unsigned short sign = static_cast<unsigned short>((bits >> 16) & 0x8000);

    if (exponent == 0xFF)
    {
        if (mantissa != 0)
        {
            // NaN: keep a nonzero mantissa so that it stays a NaN.
            const unsigned int halfMantissa = mantissa >> 13;
            result = halfMantissa | (halfMantissa == 0) | sign | 0x7C00;
        }
        else
        {
            result = sign | 0x7C00;
        }
    }
    else
    {
        if (exponent != 0)
        {
            // Rebias the exponent from 127 to 15 (unsigned: compared before taking the bias off).
            exponent += 15;
            if (exponent < 127)
            {
                // Below the normal half range: a denormal with the implicit bit shifted in.
                mantissa = (mantissa | 0x800000) >> (128 - exponent);
                exponent = 0;
            }
            else
            {
                exponent -= 127;
                if (exponent >= 31)
                {
                    // Above the half range: infinity.
                    out->mData = static_cast<unsigned short>(sign | 0x7C00);
                    return;
                }
            }
        }

        result = (mantissa >> 13) | (exponent << 10) | sign;
    }

    out->mData = static_cast<unsigned short>(result);
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
