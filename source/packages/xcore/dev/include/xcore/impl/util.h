// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore utilities: range clamping, power-of-two and alignment tests, container helpers and the
/// MemBase liveness check.

#ifndef XCORE_IMPL_UTIL_H
#define XCORE_IMPL_UTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include "xcore/impl/assert.h"

namespace xcore {

/// Function object that deletes the object a pointer owns (e.g. for eastl::for_each over a
/// container of owned pointers).
struct DeleteItem
{
    /**
      \brief Deletes item (nothing when it is NULL).
    */
    // 0x8296EB40: operator()<Sk8::Camera::ICamera> (and 9 more)
    template <typename T>
    void operator()(T *item) const
    {
        delete item;
    }
};

/// Base of objects that can check they are still alive: mMagic is MAGIC_INIT from construction
/// until destruction, which overwrites it with MAGIC_BAD.
class MemBase
{
public:
    enum
    {
        MAGIC_INIT = 1376848001,
        MAGIC_BAD = -16843010,
    };

private:
    int mMagic;

public:
    // 0x82A1B9E0
    MemBase()
    : mMagic(MAGIC_INIT)
    {
    }

    // 0x82A1BA08
    virtual ~MemBase()
    {
        mMagic = MAGIC_BAD;
    }

    // 0x82A1BA30
    bool Valid() const
    {
        return mMagic == MAGIC_INIT;
    }
};

int stricmp(const char *a, const char *b);

int strnicmp(const char *a, const char *b, int size);

/**
  \brief v limited to the range [lo, hi].
*/
// 0x8390FB20
inline unsigned __int64 bracket(unsigned __int64 lo, unsigned __int64 v, unsigned __int64 hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

/**
  \brief v limited to the range [lo, hi] (a NaN comes back unchanged).
*/
// 0x82A7C450
inline float bracket(float lo, float v, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

/**
  \brief val limited to the range [minVal, maxVal].
*/
// 0x8373A368: Clamp<int>
template <typename T>
inline T Clamp(const T &minVal, const T &val, const T &maxVal)
{
    return val < minVal ? minVal : (val > maxVal ? maxVal : val);
}

/**
  \brief Whether size is a power of two (0 counts as one).
*/
// 0x8390FB40
inline bool IsPower2(unsigned int size)
{
    return ((size - 1) & size) == 0;
}

/**
  \brief Whether t (an address or an offset) is a multiple of align, a power of two.
*/
// 0x83914018: IsAligned<unsigned char *>
// 0x83914080: IsAligned<unsigned int>
// (#line: the shipped header has this function on line 88, the assert on line 89.)
#line 86
template <typename T>
inline bool IsAligned(T t, unsigned int align)
{
    XCORE_ASSERT(IsPower2( align ));
    return ((unsigned int)t & (align - 1)) == 0;
}

/**
  \brief Erases the element it points at from a vector without moving the elements after it: the
         last element is moved into its place, so the order is not kept.
  \param cont  The vector (not empty).
  \param it    The element to erase (not end()).
  \return      it, which now holds what was the last element (end() when it was the last one).
*/
// 0x8297FEB8: vector_eraseback<eastl::fixed_vector<Sk8::ISkaterObserver *,10,1,eastl::allocator>,Sk8::ISkaterObserver * *> (and 13 more)
// (#line: the shipped header has this function on line 134, the asserts on lines 135 and 136.)
#line 132
template <typename Container, typename Iterator>
inline Iterator vector_eraseback(Container &cont, Iterator it)
{
    XCORE_ASSERT(!cont.empty());
    XCORE_ASSERT(it != cont.end());
    *it = cont.back();
    cont.pop_back();
    return it;
}

} // namespace xcore

#endif // XCORE_IMPL_UTIL_H
