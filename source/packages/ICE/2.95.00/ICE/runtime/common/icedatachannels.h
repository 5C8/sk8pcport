// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE data channel constants: unit conversions used by the channel values.

#ifndef ICE_RUNTIME_COMMON_ICEDATACHANNELS_H
#define ICE_RUNTIME_COMMON_ICEDATACHANNELS_H

#if defined _MSC_VER
    #pragma once
#endif

// Namespace-scope consts have internal linkage: every translation unit that loads one from memory
// has its own copy (five in the binary, the first at 0x820A3DF8).

/// Kilometres per mile.
const float MILE = 1.609344f;
/// One revolution in ICE angle units (16-bit angles).
const float TWO_PI_ANGLE = 65536.0f;
/// One revolution in degrees.
const float TWO_PI_DEG = 360.0f;

#endif // ICE_RUNTIME_COMMON_ICEDATACHANNELS_H
