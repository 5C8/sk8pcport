// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Endian functions for little-endian hosts (endian.h selects this file through
/// EA_LITTLE_ENDIAN_INC when EABase defines EA_SYSTEM_LITTLE_ENDIAN).
///
/// PC port: twin of big/endian.h (the tree shipped with the big-endian file only). The same
/// functions with the same meaning: little_endian() / big_endian() convert a value read in that
/// byte order to the host's order, the put / get functions move byte strings of a stated order.

#ifndef ENDIAN_LITTLE_ENDIAN_H
#define ENDIAN_LITTLE_ENDIAN_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Endian {

namespace detail {

inline unsigned short swap16(unsigned short x)
{
    return static_cast<unsigned short>(((x & 0xff) << 8) | ((x >> 8) & 0xff));
}

inline unsigned int swap32(unsigned int x)
{
    return ((x & 0xff) << 24) | ((x & 0xff00) << 8) | ((x >> 8) & 0xff00) | ((x >> 24) & 0xff);
}

} // namespace detail

/// Converts a little-endian value to the host's (little-endian) order: no change.
inline unsigned int little_endian(const unsigned int x)     { return x; }
inline unsigned short little_endian(const unsigned short x) { return x; }
inline int little_endian(const int x)                       { return x; }
inline short little_endian(const short x)                   { return x; }

/// Converts a big-endian value to the host's (little-endian) order: swaps its bytes.
inline unsigned int big_endian(const unsigned int x)
{
    return detail::swap32(x);
}

inline unsigned short big_endian(const unsigned short x)
{
    return detail::swap16(x);
}

inline short big_endian(const short x)
{
    return static_cast<short>(detail::swap16(static_cast<unsigned short>(x)));
}

inline unsigned __int64 big_endian(const unsigned __int64 x)
{
    return (static_cast<unsigned __int64>(detail::swap32(static_cast<unsigned int>(x))) << 32) |
           detail::swap32(static_cast<unsigned int>(x >> 32));
}

/**
  \brief Packs four characters into a 32-bit identifier whose bytes in memory are a, b, c, d, so it
         compares equal to an identifier read from a file as a raw 32-bit word (as on big-endian
         hosts, where a lands in the most significant byte).
*/
inline unsigned int make_id32(unsigned char a, unsigned char b, unsigned char c, unsigned char d)
{
    return (static_cast<unsigned int>(d) << 24) | (static_cast<unsigned int>(c) << 16) | (static_cast<unsigned int>(b) << 8) |
           static_cast<unsigned int>(a);
}

/**
  \brief Stores the n low bytes of data at dst, most significant first.
  \param dst   Where to store (any alignment).
  \param data  The value.
  \param n     Byte count: 1 to 4; anything else stores nothing.
*/
inline void big_put(void *dst, unsigned int data, int n)
{
    if ((n >= 1) && (n <= 4))
    {
        for (int i = n - 1; i >= 0; i--)
        {
            static_cast<unsigned char *>(dst)[i] = static_cast<unsigned char>(data);
            data >>= 8;
        }
    }
}

/**
  \brief Reads an n-byte big-endian value.
  \param src  The bytes, most significant first (any alignment).
  \param n    Byte count: 1 to 4.
  \return     The value, or 0 for any other n.
*/
inline unsigned int big_get(const void *src, int n)
{
    unsigned int result = 0;
    if ((n >= 1) && (n <= 4))
    {
        for (int i = 0; i < n; i++)
            result = (result << 8) | static_cast<const unsigned char *>(src)[i];
    }

    return result;
}

/**
  \brief Reads an n-byte little-endian value byte by byte (any alignment).
  \param src  The bytes, least significant first.
  \param n    Byte count: 1 to 4.
  \return     The value, or 0 for any other n.
*/
inline unsigned int little_get(const void *src, int n)
{
    unsigned int result = 0;
    if ((n >= 1) && (n <= 4))
    {
        for (int i = n - 1; i >= 0; i--)
            result = (result << 8) | static_cast<const unsigned char *>(src)[i];
    }

    return result;
}

/**
  \brief Reads an n-byte big-endian value byte by byte (any length up to 8, any alignment).
  \param src  The bytes.
  \param n    Byte count.
  \return     The value (0 when n is 0 or less).
*/
inline unsigned __int64 big_get64(const void *src, int n)
{
    unsigned __int64 result = 0;
    for (int i = 0; i < n; i++)
    {
        result <<= 8;
        result |= static_cast<const unsigned char *>(src)[i];
    }

    return result;
}

} // namespace Endian
} // namespace EA

#endif // ENDIAN_LITTLE_ENDIAN_H
