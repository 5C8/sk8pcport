// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Endian swapping: the forced swaps, which always reverse the bytes, and EndianSwap, which
/// converts data to the byte order of the target it is built for. This build is native (host
/// and target are both big-endian), so EndianSwap does nothing.

#ifndef RW_CORE_BASE_ENDIANSWAP_H
#define RW_CORE_BASE_ENDIANSWAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"

/* Forcible endian-swap routines for use on any host */
#define RWFORCEDENDIANSWAP16(_x)                        \
    rw::ForcedEndianSwap16(_x)

#define RWFORCEDENDIANSWAP32(_x)                        \
    rw::ForcedEndianSwap32(_x)

#define RWFORCEDENDIANSWAP64(_x)                        \
    rw::ForcedEndianSwap64(_x)

#define RWFORCEDENDIANSWAP128(_x)                       \
    rw::ForcedEndianSwap128(_x)

/* Conversion to the byte order of the target: none is needed when the data is built for the
   host itself (the Xbox 360 game: both big-endian; the PC game: both little-endian, its arenas
   are converted to the PC layout before they are loaded). */
#if rwHOST_ENDIAN == rwTARGET_ENDIAN
#define RWENDIANSWAP16(_x)
#define RWENDIANSWAP32(_x)
#define RWENDIANSWAP64(_x)
#define RWENDIANSWAP128(_x)
#else
/* Host and target byte orders differ (data built on this host for another target): swap. */
#define RWENDIANSWAP16(_x)  RWFORCEDENDIANSWAP16(_x)
#define RWENDIANSWAP32(_x)  RWFORCEDENDIANSWAP32(_x)
#define RWENDIANSWAP64(_x)  RWFORCEDENDIANSWAP64(_x)
#define RWENDIANSWAP128(_x) RWFORCEDENDIANSWAP128(_x)
#endif

namespace rw
{

/**
 \brief Reverses the bytes of a 16 bit value.
 \param _x  The value (of any 16 bit type).
*/
// 0x82EE5C18: ForcedEndianSwap16<unsigned short>
template <typename T>
inline void ForcedEndianSwap16(T &_x)
{
    ((*((unsigned short *)(&(_x)))) = (unsigned short)
     (((*((unsigned short *)(&(_x)))) >> 8) |
      ((*((unsigned short *)(&(_x)))) << 8)));
}

/**
 \brief Reverses the bytes of a 32 bit value.
 \param _x  The value (of any 32 bit type).
*/
// 0x82842840: ForcedEndianSwap32<unsigned int>
// 0x830FA278: ForcedEndianSwap32<int> (from an unoptimized object)
// 0x83457898: ForcedEndianSwap32<float>
template <typename T>
inline void ForcedEndianSwap32(T &_x)
{
    (((*(unsigned int *)(&(_x)))) =
     ((((*(unsigned int *)(&(_x))) >> 24))              |
      (((*(unsigned int *)(&(_x))) >>  8) & 0xff00UL)   |
      (((*(unsigned int *)(&(_x))) <<  8) & 0xff0000UL) |
      (((*(unsigned int *)(&(_x))) << 24))));
}

/**
 \brief Reverses the bytes of a 64 bit value.
 \param _x  The value (of any 64 bit type).
*/
template <typename T>
inline void ForcedEndianSwap64(T &_x)
{
    char *endianSwap64begin = (char *)&(_x);
    char *endianSwap64end = endianSwap64begin + 7;
    while (endianSwap64begin < endianSwap64end)
    {
        const char endianSwap64temp = *endianSwap64begin;
        *endianSwap64begin = *endianSwap64end;
        *endianSwap64end = endianSwap64temp;
        endianSwap64begin++;
        endianSwap64end--;
    }
}

/**
 \brief Reverses the bytes of a 128 bit value.
 \param _x  The value (of any 128 bit type).
*/
template <typename T>
inline void ForcedEndianSwap128(T &_x)
{
    char *endianSwap128begin = (char *)&(_x);
    char *endianSwap128end = endianSwap128begin + 15;
    while (endianSwap128begin < endianSwap128end)
    {
        const char endianSwap128temp = *endianSwap128begin;
        *endianSwap128begin = *endianSwap128end;
        *endianSwap128end = endianSwap128temp;
        endianSwap128begin++;
        endianSwap128end--;
    }
}

// EndianSwap converts a value to the byte order of the target. The data is built for the host
// here, so there is nothing to do for any type; the overloads let code call EndianSwap on every
// member whatever its size, and keep working when it is built for another target.

inline void EndianSwap(signed char &)
{
    // nothing to do
}

// 0x8375DF28
inline void EndianSwap(unsigned char &)
{
    // nothing to do
}

// 0x8375DF30
inline void EndianSwap(short &t)
{
    RWENDIANSWAP16(t);
}

// 0x833EAB10
inline void EndianSwap(unsigned short &t)
{
    RWENDIANSWAP16(t);
}

// 0x833F96F0
inline void EndianSwap(int &t)
{
    RWENDIANSWAP32(t);
}

// 0x82880A20
inline void EndianSwap(unsigned int &t)
{
    RWENDIANSWAP32(t);
}

// 0x833F96F8
inline void EndianSwap(float &t)
{
    RWENDIANSWAP32(t);
}

// 0x8375DF38
inline void EndianSwap(__int64 &t)
{
    RWENDIANSWAP64(t);
}

// 0x8375DF40
inline void EndianSwap(unsigned __int64 &t)
{
    RWENDIANSWAP64(t);
}

inline void EndianSwap(double &t)
{
    RWENDIANSWAP64(t);
}

inline void EndianSwap(int128_t &t)
{
    RWENDIANSWAP128(t);
}

inline void EndianSwap(uint128_t &t)
{
    RWENDIANSWAP128(t);
}

/**
 \brief Converts a pointer (as an address) to the byte order of the target.
 \param ptr  The pointer.
*/
// 0x833E13E0: EndianSwap<void> (and the other 86, for the pointers in the arena, collision,
// physics, renderengine and pegasus data: all empty)
template <typename T>
inline void EndianSwap(T *&ptr)
{
    EndianSwap(*reinterpret_cast<HostPtr *>(&ptr));
}

/**
 \brief Converts the elements of an array to the byte order of the target.
 \param array  The first element.
 \param size   The number of elements.
*/
// 0x833EAE18: EndianSwapArray<unsigned int>
// 0x833EAE28: EndianSwapArray<unsigned short>
// 0x833FFE30: EndianSwapArray<float>
// 0x83412FA8: EndianSwapArray<int>
// 0x834266C8: EndianSwapArray<rw::math::vpu::Vector3>
// 0x834266D0: EndianSwapArray<rw::collision::TriangleKDTreeProcedural::Triangle>
// 0x83428588: EndianSwapArray<rw::collision::KDTree::BranchNode>
template <typename T>
inline void EndianSwapArray(T * /*array*/, unsigned int /*size*/)
{
    // Every element would be passed to EndianSwap: nothing to do for the host's own byte order.
}

// ForcedEndianSwap always reverses the bytes of a value, whatever the target (e.g. to read data
// written on a little-endian machine).

inline void ForcedEndianSwap(signed char &)
{
    // nothing to do
}

inline void ForcedEndianSwap(unsigned char &)
{
    // nothing to do
}

inline void ForcedEndianSwap(short &t)
{
    RWFORCEDENDIANSWAP16(t);
}

// 0x8345B9C0
inline void ForcedEndianSwap(unsigned short &t)
{
    RWFORCEDENDIANSWAP16(t);
}

inline void ForcedEndianSwap(int &t)
{
    RWFORCEDENDIANSWAP32(t);
}

// 0x82848CF8
inline void ForcedEndianSwap(unsigned int &t)
{
    RWFORCEDENDIANSWAP32(t);
}

// 0x8345B9E0
inline void ForcedEndianSwap(float &t)
{
    RWFORCEDENDIANSWAP32(t);
}

inline void ForcedEndianSwap(__int64 &t)
{
    RWFORCEDENDIANSWAP64(t);
}

inline void ForcedEndianSwap(unsigned __int64 &t)
{
    RWFORCEDENDIANSWAP64(t);
}

inline void ForcedEndianSwap(double &t)
{
    RWFORCEDENDIANSWAP64(t);
}

inline void ForcedEndianSwap(int128_t &t)
{
    RWFORCEDENDIANSWAP128(t);
}

inline void ForcedEndianSwap(uint128_t &t)
{
    RWFORCEDENDIANSWAP128(t);
}

/**
 \brief Reverses the bytes of a pointer (as an address).
 \param ptr  The pointer.
*/
template <typename T>
inline void ForcedEndianSwap(T *&ptr)
{
    ForcedEndianSwap(reinterpret_cast<HostPtr &>(ptr));
}

/**
 \brief Reverses the bytes of each element of an array.
 \param array  The first element.
 \param size   The number of elements.
*/
// 0x8346C0F8: ForcedEndianSwapArray<unsigned short>
// 0x8346C138: ForcedEndianSwapArray<unsigned int>
// 0x8346D848: ForcedEndianSwapArray<float>
template <typename T>
inline void ForcedEndianSwapArray(T *array, unsigned int size)
{
    for (unsigned int i = 0; i < size; ++i)
    {
        ForcedEndianSwap(*(array + i));
    }
}

} // namespace rw

#endif // RW_CORE_BASE_ENDIANSWAP_H
