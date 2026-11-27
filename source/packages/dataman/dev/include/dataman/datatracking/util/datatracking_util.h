// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Bit utilities of the data tracking system (DataSystem): BitCount and static_pow2.

#ifndef DATAMAN_DATATRACKING_UTIL_DATATRACKING_UTIL_H
#define DATAMAN_DATATRACKING_UTIL_DATATRACKING_UTIL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace DataSystem {

// Number of bits set in bits.
int BitCount(unsigned int bits);

/// 2 to the power N as a compile-time constant (FrameHeader::Pin's assert; the PDB has the
/// instances static_pow2<16> and static_pow2<25>, each with only an unnamed enum).
template <unsigned int N>
struct static_pow2
{
    enum { value = 1 << N };
};

} // namespace DataSystem

#endif // DATAMAN_DATATRACKING_UTIL_DATATRACKING_UTIL_H
