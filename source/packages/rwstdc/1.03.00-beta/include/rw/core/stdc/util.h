// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Small helpers of the RenderWare standard C layer: address alignment and Min.

#ifndef RW_CORE_STDC_UTIL_H
#define RW_CORE_STDC_UTIL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace stdc {

/**
  \brief Rounds an address up to the next multiple of an alignment.
  \param p          The address to align.
  \param alignment  The alignment in bytes; must be a power of two.
  \return           p if it is already aligned, otherwise the next aligned address above it.
*/
// 0x833D3118
inline void *AlignAddrUp(void *p, unsigned int alignment)
{
    return (void *)(((unsigned int)p + alignment - 1) & ~(alignment - 1));
}

/**
  \brief The smaller of two values.
  \param a  First value.
  \param b  Second value.
  \return   A reference to a if it is less than b, otherwise to b.
*/
// 0x833D3BF0: Min<unsigned int>
// 0x833D3C08: Min<unsigned __int64>
template <typename T>
inline const T &Min(const T &a, const T &b)
{
    return (a < b) ? a : b;
}

} // namespace stdc
} // namespace core
} // namespace rw

#endif // RW_CORE_STDC_UTIL_H
