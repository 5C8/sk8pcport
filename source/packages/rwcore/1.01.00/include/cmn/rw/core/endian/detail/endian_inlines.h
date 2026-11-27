// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Inline implementation of the endian-conversion functions (rw::core::endian), in their form for a
/// big-endian host such as the Xbox 360: big endian data is already in host order, little endian data
/// is byte-reversed.

#ifndef RW_CORE_ENDIAN_DETAIL_ENDIAN_INLINES_H
#define RW_CORE_ENDIAN_DETAIL_ENDIAN_INLINES_H

#if defined _MSC_VER
    #pragma once
#endif

// The host byte order comes from EABase (EA_SYSTEM_BIG_ENDIAN / EA_SYSTEM_LITTLE_ENDIAN). The
// big-endian branches are the Xbox 360 code; the little-endian ones were added for the PC port.
#include "eabase/eabase.h"

// The #line directives put the functions the binary has out of line on the lines the PDB gives them
// (the lines of the RenderWare 1.04.02 file, which has the same layout).

namespace rw {
namespace core {
namespace endian {

#if defined(EA_SYSTEM_BIG_ENDIAN)

/**
  \brief Converts a little endian 32 bit unsigned value to host order.
  \param x  The little endian value.
  \return   The value in host order.
*/
inline unsigned int ConvertLittle(const unsigned int x)
{
    return ((x & 0xff) << 24) | ((x & 0xff00) << 8) | ((x >> 8) & 0xff00) | ((x >> 24) & 0xff);
}

/**
  \brief Converts a little endian 16 bit unsigned value to host order.
  \param x  The little endian value.
  \return   The value in host order.
*/
inline unsigned short ConvertLittle(const unsigned short x)
{
    return (unsigned short)(((x & 0xff) << 8) | ((x >> 8) & 0xff));
}

/**
  \brief Converts a little endian 32 bit signed value to host order.
  \param x  The little endian value.
  \return   The value in host order.
*/
// 0x833B7EA0
#line 37
inline int ConvertLittle(const int x)
{
    return ((x & 0xff) << 24) | ((x & 0xff00) << 8) | ((x >> 8) & 0xff00) | ((x >> 24) & 0xff);
}

/**
  \brief Converts a little endian 16 bit signed value to host order.
  \param x  The little endian value.
  \return   The value in host order.
*/
inline short ConvertLittle(const short x)
{
    return (short)(((x & 0xff) << 8) | ((x >> 8) & 0xff));
}

/**
  \brief Converts a little endian 64 bit unsigned value to host order.
  \param x  The little endian value.
  \return   The value in host order.
*/
inline unsigned __int64 ConvertLittle(const unsigned __int64 x)
{
    return ((x & 0xff) << 56) |
           ((x & 0xff00) << 40) |
           ((x & 0xff0000) << 24) |
           ((x & 0xff000000) << 8) |
           ((x >> 8) & 0xff000000) |
           ((x >> 24) & 0xff0000) |
           ((x >> 40) & 0xff00) |
           ((x >> 56) & 0xff);
}

/**
  \brief Converts a little endian 64 bit signed value to host order.
  \param x  The little endian value.
  \return   The value in host order.
*/
inline __int64 ConvertLittle(const __int64 x)
{
    return ((x & 0xff) << 56) |
           ((x & 0xff00) << 40) |
           ((x & 0xff0000) << 24) |
           ((x & 0xff000000) << 8) |
           ((x >> 8) & 0xff000000) |
           ((x >> 24) & 0xff0000) |
           ((x >> 40) & 0xff00) |
           ((x >> 56) & 0xff);
}

/**
  \brief Converts a big endian 32 bit unsigned value to host order (no change on this host).
  \param x  The big endian value.
  \return   The value in host order.
*/
inline unsigned int ConvertBig(const unsigned int x)
{
    return x;
}

/**
  \brief Converts a big endian 16 bit unsigned value to host order (no change on this host).
  \param x  The big endian value.
  \return   The value in host order.
*/
inline unsigned short ConvertBig(const unsigned short x)
{
    return x;
}

/**
  \brief Converts a big endian 32 bit signed value to host order (no change on this host).
  \param x  The big endian value.
  \return   The value in host order.
*/
inline int ConvertBig(const int x)
{
    return x;
}

/**
  \brief Converts a big endian 16 bit signed value to host order (no change on this host).
  \param x  The big endian value.
  \return   The value in host order.
*/
inline short ConvertBig(const short x)
{
    return x;
}

/**
  \brief Converts a big endian 64 bit unsigned value to host order (no change on this host).
  \param x  The big endian value.
  \return   The value in host order.
*/
inline unsigned __int64 ConvertBig(const unsigned __int64 x)
{
    return x;
}

/**
  \brief Converts a big endian 64 bit signed value to host order (no change on this host).
  \param x  The big endian value.
  \return   The value in host order.
*/
inline __int64 ConvertBig(const __int64 x)
{
    return x;
}

/**
  \brief Combines four 8 bit values into one 32 bit identifier whose bytes are a, b, c, d in memory.
  \return The identifier.
*/
inline unsigned int make_id32(unsigned char a, unsigned char b, unsigned char c, unsigned char d)
{
    return ((unsigned int)a << 24) | ((unsigned int)b << 16) | ((unsigned int)c << 8) | (unsigned int)d;
}

/**
  \brief Writes the low n (1..4) bytes of a value to memory in big endian order. 2 and 4 byte
         writes are single stores, so dst must be aligned to n.
  \param dst   The destination.
  \param data  The value.
  \param n     The number of bytes; any other count writes nothing.
*/
// 0x83444720
#line 200
inline void PutBig(void *dst, unsigned int data, int n)
{
    if (n == 1)
    {
        ((unsigned char *)dst)[0] = (unsigned char)data;
    }
    else if (n == 2)
    {
        ((unsigned short *)dst)[0] = (unsigned short)data;
    }
    else if (n == 4)
    {
        ((unsigned int *)dst)[0] = data;
    }
    else if (n == 3)
    {
        ((unsigned char *)dst)[0] = (unsigned char)(data >> 16);
        ((unsigned char *)dst)[1] = (unsigned char)(data >> 8);
        ((unsigned char *)dst)[2] = (unsigned char)data;
    }
}

#else // little-endian host (PC port)

namespace detail {

inline unsigned short Swap16(unsigned short x)
{
    return (unsigned short)(((x & 0xff) << 8) | ((x >> 8) & 0xff));
}

inline unsigned int Swap32(unsigned int x)
{
    return ((x & 0xff) << 24) | ((x & 0xff00) << 8) | ((x >> 8) & 0xff00) | ((x >> 24) & 0xff);
}

inline unsigned __int64 Swap64(unsigned __int64 x)
{
    return ((unsigned __int64)Swap32((unsigned int)x) << 32) | Swap32((unsigned int)(x >> 32));
}

} // namespace detail

// A little endian value is already in host order.
inline unsigned int ConvertLittle(const unsigned int x)         { return x; }
inline unsigned short ConvertLittle(const unsigned short x)     { return x; }
inline int ConvertLittle(const int x)                           { return x; }
inline short ConvertLittle(const short x)                       { return x; }
inline unsigned __int64 ConvertLittle(const unsigned __int64 x) { return x; }
inline __int64 ConvertLittle(const __int64 x)                   { return x; }

// A big endian value has its bytes reversed.
inline unsigned int ConvertBig(const unsigned int x)         { return detail::Swap32(x); }
inline unsigned short ConvertBig(const unsigned short x)     { return detail::Swap16(x); }
inline int ConvertBig(const int x)                           { return (int)detail::Swap32((unsigned int)x); }
inline short ConvertBig(const short x)                       { return (short)detail::Swap16((unsigned short)x); }
inline unsigned __int64 ConvertBig(const unsigned __int64 x) { return detail::Swap64(x); }
inline __int64 ConvertBig(const __int64 x)                   { return (__int64)detail::Swap64((unsigned __int64)x); }

/**
  \brief Combines four 8 bit values into one 32 bit identifier whose bytes are a, b, c, d in memory.
  \return The identifier.
*/
inline unsigned int make_id32(unsigned char a, unsigned char b, unsigned char c, unsigned char d)
{
    return ((unsigned int)d << 24) | ((unsigned int)c << 16) | ((unsigned int)b << 8) | (unsigned int)a;
}

/**
  \brief Writes the low n (1..4) bytes of a value to memory in big endian order, a byte at a time.
  \param dst   The destination.
  \param data  The value.
  \param n     The number of bytes; any other count writes nothing.
*/
inline void PutBig(void *dst, unsigned int data, int n)
{
    if ((n >= 1) && (n <= 4))
    {
        for (int i = n - 1; i >= 0; i--)
        {
            ((unsigned char *)dst)[i] = (unsigned char)data;
            data >>= 8;
        }
    }
}

#endif // EA_SYSTEM_BIG_ENDIAN

/**
  \brief Writes the low n (1..4) bytes of a value to memory in little endian order, a byte at a time.
  \param dst   The destination.
  \param data  The value.
  \param n     The number of bytes; any other count writes nothing.
*/
// 0x833B7EC0
#line 249
inline void PutLittle(void *dst, unsigned int data, int n)
{
    if (n == 1)
    {
        ((unsigned char *)dst)[0] = (unsigned char)data;
    }
    else if (n == 2)
    {
        ((unsigned char *)dst)[0] = (unsigned char)data;
        ((unsigned char *)dst)[1] = (unsigned char)(data >> 8);
    }
    else if (n == 4)
    {
        ((unsigned char *)dst)[0] = (unsigned char)data;
        ((unsigned char *)dst)[1] = (unsigned char)(data >> 8);
        ((unsigned char *)dst)[2] = (unsigned char)(data >> 16);
        ((unsigned char *)dst)[3] = (unsigned char)(data >> 24);
    }
    else if (n == 3)
    {
        ((unsigned char *)dst)[0] = (unsigned char)data;
        ((unsigned char *)dst)[1] = (unsigned char)(data >> 8);
        ((unsigned char *)dst)[2] = (unsigned char)(data >> 16);
    }
}

#if defined(EA_SYSTEM_BIG_ENDIAN)

/**
  \brief Reads n (1..4) bytes of a big endian value from memory. The reads are single loads (3
         bytes: a 4 byte load shifted down), so src must be aligned.
  \param src  The source.
  \param n    The number of bytes.
  \return     The value, or 0 for any other count.
*/
// 0x83444770
#line 315
inline unsigned int GetBig(const void *src, int n)
{
    if (n == 1)
    {
        return *(const unsigned char *)src;
    }
    else if (n == 2)
    {
        return *(const unsigned short *)src;
    }
    else if (n == 3)
    {
        return *(const unsigned int *)src >> 8;
    }
    else if (n == 4)
    {
        return *(const unsigned int *)src;
    }

    return 0;
}

#else // little-endian host (PC port)

/**
  \brief Reads n (1..4) bytes of a big endian value from memory, a byte at a time.
  \param src  The source.
  \param n    The number of bytes.
  \return     The value, or 0 for any other count.
*/
inline unsigned int GetBig(const void *src, int n)
{
    unsigned int result = 0;

    if ((n >= 1) && (n <= 4))
    {
        for (int i = 0; i < n; i++)
            result = (result << 8) | ((const unsigned char *)src)[i];
    }

    return result;
}

#endif // EA_SYSTEM_BIG_ENDIAN

/**
  \brief Reads n (1..4) bytes of a little endian value from memory, a byte at a time.
  \param src  The source.
  \param n    The number of bytes.
  \return     The value, or 0 for any other count.
*/
// 0x833B7F08
#line 366
inline unsigned int GetLittle(const void *src, int n)
{
    const unsigned char *bytes = (const unsigned char *)src;

    if (n == 1)
    {
        return bytes[0];
    }
    else if (n == 2)
    {
        return ((unsigned int)bytes[1] << 8) | bytes[0];
    }
    else if (n == 3)
    {
        return ((unsigned int)bytes[2] << 16) | ((unsigned int)bytes[1] << 8) | bytes[0];
    }
    else if (n == 4)
    {
        return ((unsigned int)bytes[3] << 24) | ((unsigned int)bytes[2] << 16) |
               ((unsigned int)bytes[1] << 8) | bytes[0];
    }

    return 0;
}

/**
  \brief Writes the low n (1..8) bytes of a 64 bit value to memory in big endian order.
  \param dst   The destination (byte writes: no alignment needed).
  \param data  The value.
  \param n     The number of bytes.
*/
inline void PutBig64(void *dst, unsigned __int64 data, int n)
{
    while (n--)
    {
        ((unsigned char *)dst)[n] = (unsigned char)data;
        data >>= 8;
    }
}

/**
  \brief Writes the low n (1..8) bytes of a 64 bit value to memory in little endian order.
  \param dst   The destination (byte writes: no alignment needed).
  \param data  The value.
  \param n     The number of bytes.
*/
// 0x833B7F98
#line 433
inline void PutLittle64(void *dst, unsigned __int64 data, int n)
{
    for (int i = 0; i < n; i++)
    {
        ((unsigned char *)dst)[i] = (unsigned char)data;
        data >>= 8;
    }
}

/**
  \brief Reads n (1..8) bytes of a big endian 64 bit value from memory.
  \param src  The source (byte reads: no alignment needed).
  \param n    The number of bytes.
  \return     The value.
*/
inline unsigned __int64 GetBig64(const void *src, int n)
{
    unsigned __int64 result = 0;

    for (int i = 0; i < n; i++)
    {
        result <<= 8;
        result |= ((const unsigned char *)src)[i];
    }

    return result;
}

/**
  \brief Reads n (1..8) bytes of a little endian 64 bit value from memory.
  \param src  The source (byte reads: no alignment needed).
  \param n    The number of bytes.
  \return     The value.
*/
// 0x833B7FC0
#line 458
inline unsigned __int64 GetLittle64(const void *src, int n)
{
    unsigned __int64 result = 0;

    while (n--)
    {
        result <<= 8;
        result |= ((const unsigned char *)src)[n];
    }

    return result;
}

} // namespace endian
} // namespace core
} // namespace rw

#endif // RW_CORE_ENDIAN_DETAIL_ENDIAN_INLINES_H
