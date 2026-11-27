// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Endian conversion for a big-endian host (Xbox 360): big-endian data is read as is, little-endian data is
/// byte-swapped, and values of
/// 1 to 4 (or any number of) big-endian bytes are packed and unpacked; little-endian ones are read byte by byte.

#ifndef ENDIAN_BIG_ENDIAN_H
#define ENDIAN_BIG_ENDIAN_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Endian {

/**
  \brief Converts a little-endian 32-bit value to the host's (big-endian) order: swaps its bytes.
  \param x  The little-endian value.
  \return   x byte-swapped.
*/
// 0x839D8BF8
inline unsigned int little_endian(const unsigned int x)
{
    return ((x & 0xff) << 24) | ((x & 0xff00) << 8) | ((x >> 8) & 0xff00) | ((x >> 24) & 0xff);
}

/**
  \brief Converts a little-endian 16-bit value to the host's (big-endian) order: swaps its bytes.
  \param x  The little-endian value.
  \return   x byte-swapped.
*/
// 0x839D8C18
inline unsigned short little_endian(const unsigned short x)
{
    return static_cast<unsigned short>(((x & 0xff) << 8) | ((x >> 8) & 0xff));
}

/**
  \brief Converts a little-endian signed 32-bit value to the host's (big-endian) order: swaps its bytes.
  \param x  The little-endian value.
  \return   x byte-swapped.
*/
// not in the binary
inline int little_endian(const int x)
{
    return ((x & 0xff) << 24) | ((x & 0xff00) << 8) | ((x >> 8) & 0xff00) | ((x >> 24) & 0xff);
}

/**
  \brief Converts a little-endian signed 16-bit value to the host's (big-endian) order: swaps its bytes.
  \param x  The little-endian value.
  \return   x byte-swapped.
*/
// 0x839DE518
inline short little_endian(const short x)
{
    return static_cast<short>(((x & 0xff) << 8) | ((x >> 8) & 0xff));
}

/**
  \brief Converts a big-endian 32-bit value to the host's order (the host is big-endian: no change).
  \param x  The big-endian value.
  \return   x.
*/
// 0x833D2F30
inline unsigned int big_endian(const unsigned int x)
{
    return x;
}

/**
  \brief Converts a big-endian 16-bit value to the host's order (no change).
  \param x  The big-endian value.
  \return   x.
*/
// 0x839DBFE0
inline unsigned short big_endian(const unsigned short x)
{
    return x;
}

/**
  \brief Converts a big-endian signed 16-bit value to the host's order (no change).
  \param x  The big-endian value.
  \return   x.
*/
// 0x839DF080
inline short big_endian(const short x)
{
    return x;
}

/**
  \brief Converts a big-endian 64-bit value to the host's order (no change).
  \param x  The big-endian value.
  \return   x.
*/
// 0x839DBFE8
inline unsigned __int64 big_endian(const unsigned __int64 x)
{
    return x;
}

/**
  \brief Packs four characters into a 32-bit identifier, the first one in the most significant byte
         (make_id32('B', 'I', 'G', 'F') is 'BIGF' as stored big-endian).
  \param a  Most significant byte.
  \param b  Second byte.
  \param c  Third byte.
  \param d  Least significant byte.
  \return   The identifier.
*/
// 0x833D2F38
inline unsigned int make_id32(unsigned char a, unsigned char b, unsigned char c, unsigned char d)
{
    return (static_cast<unsigned int>(a) << 24) | (static_cast<unsigned int>(b) << 16) | (static_cast<unsigned int>(c) << 8) |
           static_cast<unsigned int>(d);
}

/**
  \brief Stores the n low bytes of data at dst, most significant first.
  \param dst   Where to store (any alignment the n-byte store allows).
  \param data  The value.
  \param n     Byte count: 1 to 4; anything else stores nothing.
*/
// 0x833F7190
inline void big_put(void *dst, unsigned int data, int n)
{
    if (n == 1)
    {
        static_cast<unsigned char *>(dst)[0] = static_cast<unsigned char>(data);
    }
    else if (n == 2)
    {
        static_cast<unsigned short *>(dst)[0] = static_cast<unsigned short>(data);
    }
    else if (n == 4)
    {
        static_cast<unsigned int *>(dst)[0] = data;
    }
    else if (n == 3)
    {
        static_cast<unsigned char *>(dst)[0] = static_cast<unsigned char>(data >> 16);
        static_cast<unsigned char *>(dst)[1] = static_cast<unsigned char>(data >> 8);
        static_cast<unsigned char *>(dst)[2] = static_cast<unsigned char>(data);
    }
}

/**
  \brief Reads an n-byte big-endian value.
  \param src  The bytes.
  \param n    Byte count: 1 to 4 (3 reads a whole word and drops its last byte).
  \return     The value, or 0 for any other n.
*/
// 0x833D2F58
inline unsigned int big_get(const void *src, int n)
{
    if (n == 1)
    {
        return *static_cast<const unsigned char *>(src);
    }
    else if (n == 2)
    {
        return *static_cast<const unsigned short *>(src);
    }
    else if (n == 3)
    {
        return *static_cast<const unsigned int *>(src) >> 8;
    }
    else if (n == 4)
    {
        return *static_cast<const unsigned int *>(src);
    }

    return 0;
}

/**
  \brief Reads an n-byte little-endian value byte by byte (any alignment).
  \param src  The bytes, least significant first.
  \param n    Byte count: 1 to 4.
  \return     The value, or 0 for any other n.
*/
// 0x83A43C20
inline unsigned int little_get(const void *src, int n)
{
    if (n == 1)
    {
        return static_cast<unsigned int>(*static_cast<const unsigned char *>(src));
    }
    else if (n == 2)
    {
        return (static_cast<unsigned int>(static_cast<const unsigned char *>(src)[1]) << 8) |
               static_cast<unsigned int>(static_cast<const unsigned char *>(src)[0]);
    }
    else if (n == 3)
    {
        return (static_cast<unsigned int>(static_cast<const unsigned char *>(src)[2]) << 16) |
               (static_cast<unsigned int>(static_cast<const unsigned char *>(src)[1]) << 8) |
               static_cast<unsigned int>(static_cast<const unsigned char *>(src)[0]);
    }
    else if (n == 4)
    {
        return (static_cast<unsigned int>(static_cast<const unsigned char *>(src)[3]) << 24) |
               (static_cast<unsigned int>(static_cast<const unsigned char *>(src)[2]) << 16) |
               (static_cast<unsigned int>(static_cast<const unsigned char *>(src)[1]) << 8) |
               static_cast<unsigned int>(static_cast<const unsigned char *>(src)[0]);
    }

    return 0;
}

/**
  \brief Reads an n-byte big-endian value byte by byte (any length up to 8, any alignment).
  \param src  The bytes.
  \param n    Byte count.
  \return     The value (0 when n is 0 or less).
*/
// 0x833D2FA8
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

#endif // ENDIAN_BIG_ENDIAN_H
