// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RwReal16: the 16 bit floating point number of the 16 bit float image formats (private to the pixel movers).

#ifndef IMAGEOPERATE_BASE_PIXELMOVER_PRIVATE_REAL16_H
#define IMAGEOPERATE_BASE_PIXELMOVER_PRIVATE_REAL16_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace graphics {
namespace imageoperate {

/// 16 bit floating point number (half float: 1 sign bit, 5 exponent bits, 10 mantissa bits) of the 16 bit float image formats.
/// The pixel movers convert with the static Tofloat32_t and Fromfloat32_t; the three constructors are inline in the original and
/// were inlined into every caller (no symbols in the binary).
class RwReal16
{
    unsigned short mData;

public:
    RwReal16(const float &);

    RwReal16(const RwReal16 &);

    RwReal16();

    static void Tofloat32_t(float *out, const RwReal16 &in);

    static void Fromfloat32_t(RwReal16 *out, const float &in);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // IMAGEOPERATE_BASE_PIXELMOVER_PRIVATE_REAL16_H
