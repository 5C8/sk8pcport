// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lion maths constants (pi and its multiples, as the single-precision literals the code uses).
/// The Lion library shipped without debug information: this header was rebuilt from the binary.

#ifndef EXT_INCLUDE_MATHS_MATHSCONSTANTS_H
#define EXT_INCLUDE_MATHS_MATHSCONSTANTS_H

#if defined _MSC_VER
    #pragma once
#endif

// Literals, not const objects: the binary's code loads them from the compiler's pooled
// __real@ constants.
#define LION_PI          3.14159274f   // 0x40490FDB
#define LION_TWO_PI      6.28318548f   // 0x40C90FDB
#define LION_HALF_PI     1.57079637f   // 0x3FC90FDB
#define LION_RECIP_TWO_PI 0.159154937f // 0x3E22F983, 1 / (2 pi)

#endif // EXT_INCLUDE_MATHS_MATHSCONSTANTS_H
