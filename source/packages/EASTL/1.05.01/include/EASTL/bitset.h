// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL bitset: a fixed-size set of N bits much like std::bitset, held in 64-bit words.
///
/// The generated file had explicit specializations for BitsetBase<1>, BitsetBase<2> and bitset<16>
/// (the game's only bitset; 10 functions in the binary); these are the EASTL 1.05 templates they
/// came from. That version is the EASTL 1.11 bitset without find_first/find_next/find_last/
/// find_prev (and the BitsetBase DoFind* helpers), data() and the size_type typedefs (PDB member
/// lists), with kSize/kNW as protected static constants (COMDAT data in the binary), and with no
/// out of range assertions (bitset<16>::set and test in the binary have none).

#ifndef EASTL_BITSET_H
#define EASTL_BITSET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/algorithm.h"
#include <stddef.h>
#include <string.h>

namespace eastl {

/// BitsetWordType
///
/// Defines the integral data type used by bitset. The C++ standard specifies that the std::bitset
/// word type be unsigned long, but that isn't necessarily the most efficient data type for the
/// given platform: the Xbox 360 has 64-bit registers, so bitset uses 64-bit words.
#if (EA_PLATFORM_WORD_SIZE == 4)
    typedef uint32_t BitsetWordType;
    const   uint32_t kBitsPerWord      = 32;
    const   uint32_t kBitsPerWordMask  = 31;
    const   uint32_t kBitsPerWordShift =  5;
#else
    typedef uint64_t BitsetWordType;
    const   uint32_t kBitsPerWord      = 64;
    const   uint32_t kBitsPerWordMask  = 63;
    const   uint32_t kBitsPerWordShift =  6;
#endif

/// BITSET_WORD_COUNT
///
/// Defines the number of words we use, based on the number of bits.
#define BITSET_WORD_COUNT(nBitCount) (N == 0 ? 1 : ((N - 1) / (8 * sizeof(BitsetWordType)) + 1))


/// BitsetBase
///
/// The words of a bitset and the operations on them; this is a default implementation that works
/// for any number of words.
template <size_t NW> // Templated on the number of words used to hold the bitset.
struct BitsetBase
{
    typedef BitsetWordType word_type;
    typedef BitsetBase<NW> this_type;

    word_type mWord[NW];

    BitsetBase();
    BitsetBase(uint32_t value);

    void operator&=(const this_type &x);
    void operator|=(const this_type &x);
    void operator^=(const this_type &x);

    void operator<<=(size_t n);
    void operator>>=(size_t n);

    void flip();
    void set();
    void set(size_t i, bool value);
    void reset();

    bool operator==(const this_type &x) const;

    bool   any() const;
    size_t count() const;

    unsigned long to_ulong() const;

    word_type &DoGetWord(size_t i);
    word_type  DoGetWord(size_t i) const;
};


/// BitsetBase<1>
///
/// This is a specialization for a bitset that fits within one word.
template <>
struct BitsetBase<1>
{
    typedef BitsetWordType word_type;
    typedef BitsetBase<1>  this_type;

    word_type mWord[1]; // Defined as an array of 1 so that bitset can treat this BitsetBase like others.

    BitsetBase();
    BitsetBase(uint32_t value);

    void operator&=(const this_type &x);
    void operator|=(const this_type &x);
    void operator^=(const this_type &x);

    void operator<<=(size_t n);
    void operator>>=(size_t n);

    void flip();
    void set();
    void set(size_t i, bool value);
    void reset();

    bool operator==(const this_type &x) const;

    bool   any() const;
    size_t count() const;

    unsigned long to_ulong() const;

    word_type &DoGetWord(size_t);
    word_type  DoGetWord(size_t) const;
};


/// BitsetBase<2>
///
/// This is a specialization for a bitset that fits within two words. The difference here is that
/// we avoid branching (ifs and loops).
template <>
struct BitsetBase<2>
{
    typedef BitsetWordType word_type;
    typedef BitsetBase<2>  this_type;

    word_type mWord[2];

    BitsetBase();
    BitsetBase(uint32_t value);

    void operator&=(const this_type &x);
    void operator|=(const this_type &x);
    void operator^=(const this_type &x);

    void operator<<=(size_t n);
    void operator>>=(size_t n);

    void flip();
    void set();
    void set(size_t i, bool value);
    void reset();

    bool operator==(const this_type &x) const;

    bool   any() const;
    size_t count() const;

    unsigned long to_ulong() const;

    word_type &DoGetWord(size_t);
    word_type  DoGetWord(size_t) const;
};


/// bitset
///
/// Implements a bitset much like the C++ std::bitset.
///
/// Note: bitset shifts of a magnitude >= sizeof(BitsetWordType) (e.g. shift of 32 on a 32 bit
/// system) are not guaranteed to work properly. This is because some systems (e.g. Intel x86)
/// take the shift value and mod it to the word size and thus a shift of 32 can become a shift of
/// 0 on a 32 bit system. We don't attempt to resolve this behaviour in this class because doing
/// so would lead to a less efficient implementation and the vast majority of the time the user
/// doesn't do shifts of >= word size.
///
template <size_t N>
class bitset : private BitsetBase<BITSET_WORD_COUNT(N)>
{
public:
    typedef BitsetBase<BITSET_WORD_COUNT(N)> base_type;
    typedef bitset<N>                        this_type;
    typedef BitsetWordType                   word_type;

protected:
    static const size_t kSize = N;
    static const size_t kNW   = BITSET_WORD_COUNT(N);

public:
    using base_type::mWord;
    using base_type::DoGetWord;

    /// reference
    ///
    /// A reference is a reference to a specific bit in the bitset. The C++ standard specifies that
    /// this be a nested class, though it is not clear if a non-nested reference implementation
    /// would be non-conforming.
    class reference
    {
    protected:
        friend class bitset;

        word_type *mpBitWord;
        size_t     mnBitIndex;

        reference() {} // The C++ standard specifies that this is private.

    public:
        reference(const bitset &x, size_t i);

        reference &operator=(bool value);
        reference &operator=(const reference &x);

        bool operator~() const;
        operator bool() const
            { return (*mpBitWord & (static_cast<word_type>(1) << (mnBitIndex & kBitsPerWordMask))) != 0; }

        reference &flip();
    };

public:
    friend class reference;

    bitset();
    bitset(uint32_t value);

    // We don't define copy constructor and operator= because
    // the compiler-generated versions will suffice.

    this_type &operator&=(const this_type &x);
    this_type &operator|=(const this_type &x);
    this_type &operator^=(const this_type &x);

    this_type &operator<<=(size_t n);
    this_type &operator>>=(size_t n);

    this_type &set();
    this_type &set(size_t i, bool value = true);

    this_type &reset();
    this_type &reset(size_t i);

    this_type &flip();
    this_type &flip(size_t i);
    this_type  operator~() const;

    reference operator[](size_t i);
    bool      operator[](size_t i) const;

    unsigned long to_ulong() const;

    size_t count() const;
    size_t size() const;

    bool operator==(const this_type &x) const;
    bool operator!=(const this_type &x) const;

    bool test(size_t i) const;
    bool any() const;
    bool none() const;

    this_type operator<<(size_t n) const;
    this_type operator>>(size_t n) const;
};


// The bits set in each value of a nibble: count() adds these up four bits at a time.
// const static char kBitsPerUint16[16] = { 0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4 };
#define EASTL_BITSET_COUNT_STRING "\0\1\1\2\1\2\2\3\1\2\2\3\2\3\3\4"


///////////////////////////////////////////////////////////////////////////
// BitsetBase
//
// We tried two forms of array access here:
//     for(word_type *pWord(mWord), *pWordEnd(mWord + NW); pWord < pWordEnd; ++pWord)
//         *pWord = ...
// and
//     for(size_t i = 0; i < NW; i++)
//         mWord[i] = ...
//
// For our tests (~NW < 16), the latter (using []) access resulted in faster code.
///////////////////////////////////////////////////////////////////////////

template <size_t NW>
inline BitsetBase<NW>::BitsetBase()
{
    reset();
}

template <size_t NW>
inline BitsetBase<NW>::BitsetBase(uint32_t value)
{
    // This implementation assumes that sizeof(value) <= sizeof(BitsetWordType).
    reset();
    mWord[0] = static_cast<word_type>(value);
}

template <size_t NW>
inline void BitsetBase<NW>::operator&=(const this_type &x)
{
    for (size_t i = 0; i < NW; i++)
        mWord[i] &= x.mWord[i];
}

template <size_t NW>
inline void BitsetBase<NW>::operator|=(const this_type &x)
{
    for (size_t i = 0; i < NW; i++)
        mWord[i] |= x.mWord[i];
}

template <size_t NW>
inline void BitsetBase<NW>::operator^=(const this_type &x)
{
    for (size_t i = 0; i < NW; i++)
        mWord[i] ^= x.mWord[i];
}

template <size_t NW>
inline void BitsetBase<NW>::operator<<=(size_t n)
{
    const size_t nWordShift = (size_t)(n >> kBitsPerWordShift);

    if (nWordShift)
    {
        for (int i = (int)(NW - 1); i >= 0; --i)
            mWord[i] = (nWordShift <= (size_t)i) ? mWord[i - nWordShift] : (word_type)0;
    }

    if (n &= kBitsPerWordMask)
    {
        for (size_t i = (NW - 1); i > 0; --i)
            mWord[i] = (word_type)((mWord[i] << n) | (mWord[i - 1] >> (kBitsPerWord - n)));
        mWord[0] <<= n;
    }

    // We let the parent class turn off any upper bits.
}

template <size_t NW>
inline void BitsetBase<NW>::operator>>=(size_t n)
{
    const size_t nWordShift = (size_t)(n >> kBitsPerWordShift);

    if (nWordShift)
    {
        for (size_t i = 0; i < NW; ++i)
            mWord[i] = ((nWordShift < (NW - i)) ? mWord[i + nWordShift] : (word_type)0);
    }

    if (n &= kBitsPerWordMask)
    {
        for (size_t i = 0; i < (NW - 1); ++i)
            mWord[i] = (word_type)((mWord[i] >> n) | (mWord[i + 1] << (kBitsPerWord - n)));
        mWord[NW - 1] >>= n;
    }
}

template <size_t NW>
inline void BitsetBase<NW>::flip()
{
    for (size_t i = 0; i < NW; i++)
        mWord[i] = ~mWord[i];
    // We let the parent class turn off any upper bits.
}

template <size_t NW>
inline void BitsetBase<NW>::set()
{
    for (size_t i = 0; i < NW; i++)
        mWord[i] = ~static_cast<word_type>(0);
    // We let the parent class turn off any upper bits.
}

template <size_t NW>
inline void BitsetBase<NW>::set(size_t i, bool value)
{
    if (value)
        mWord[i >> kBitsPerWordShift] |=  (static_cast<word_type>(1) << (i & kBitsPerWordMask));
    else
        mWord[i >> kBitsPerWordShift] &= ~(static_cast<word_type>(1) << (i & kBitsPerWordMask));
}

template <size_t NW>
inline void BitsetBase<NW>::reset()
{
    if (NW > 16) // This is a constant expression and should be optimized away.
    {
        // This will be fastest if compiler intrinsic function optimizations are enabled.
        memset(mWord, 0, sizeof(mWord));
    }
    else
    {
        for (size_t i = 0; i < NW; i++)
            mWord[i] = 0;
    }
}

template <size_t NW>
inline bool BitsetBase<NW>::operator==(const this_type &x) const
{
    for (size_t i = 0; i < NW; i++)
    {
        if (mWord[i] != x.mWord[i])
            return false;
    }
    return true;
}

template <size_t NW>
inline bool BitsetBase<NW>::any() const
{
    for (size_t i = 0; i < NW; i++)
    {
        if (mWord[i])
            return true;
    }
    return false;
}

template <size_t NW>
inline size_t BitsetBase<NW>::count() const
{
    size_t n = 0;

    for (size_t i = 0; i < NW; i++)
    {
        for (word_type w = mWord[i]; w; w >>= 4)
            n += EASTL_BITSET_COUNT_STRING[w & 0xF];
    }
    return n;
}

template <size_t NW>
inline unsigned long BitsetBase<NW>::to_ulong() const
{
    return (unsigned long)mWord[0]; // Todo: We need to deal with the case whereby sizeof(word_type) < sizeof(unsigned long)
}

template <size_t NW>
inline typename BitsetBase<NW>::word_type &
BitsetBase<NW>::DoGetWord(size_t i)
{
    return mWord[i >> kBitsPerWordShift];
}

template <size_t NW>
inline typename BitsetBase<NW>::word_type
BitsetBase<NW>::DoGetWord(size_t i) const
{
    return mWord[i >> kBitsPerWordShift];
}


///////////////////////////////////////////////////////////////////////////
// BitsetBase<1>
///////////////////////////////////////////////////////////////////////////

// 0x82DF0B68
inline BitsetBase<1>::BitsetBase()
{
    mWord[0] = 0;
}

inline BitsetBase<1>::BitsetBase(uint32_t value)
{
    // This implementation assumes that sizeof(value) <= sizeof(BitsetWordType).
    mWord[0] = static_cast<word_type>(value);
}

inline void BitsetBase<1>::operator&=(const this_type &x)
{
    mWord[0] &= x.mWord[0];
}

inline void BitsetBase<1>::operator|=(const this_type &x)
{
    mWord[0] |= x.mWord[0];
}

inline void BitsetBase<1>::operator^=(const this_type &x)
{
    mWord[0] ^= x.mWord[0];
}

inline void BitsetBase<1>::operator<<=(size_t n)
{
    mWord[0] <<= n;
    // We let the parent class turn off any upper bits.
}

inline void BitsetBase<1>::operator>>=(size_t n)
{
    mWord[0] >>= n;
}

inline void BitsetBase<1>::flip()
{
    mWord[0] = ~mWord[0];
    // We let the parent class turn off any upper bits.
}

inline void BitsetBase<1>::set()
{
    mWord[0] = ~static_cast<word_type>(0);
    // We let the parent class turn off any upper bits.
}

// 0x82FC21F8
inline void BitsetBase<1>::set(size_t i, bool value)
{
    if (value)
        mWord[0] |=  (static_cast<word_type>(1) << i);
    else
        mWord[0] &= ~(static_cast<word_type>(1) << i);
}

// 0x8309E9B0
inline void BitsetBase<1>::reset()
{
    mWord[0] = 0;
}

// 0x82DF0B78
inline bool BitsetBase<1>::operator==(const this_type &x) const
{
    return mWord[0] == x.mWord[0];
}

inline bool BitsetBase<1>::any() const
{
    return mWord[0] != 0;
}

inline size_t BitsetBase<1>::count() const
{
    size_t n = 0;
    for (word_type w = mWord[0]; w; w >>= 4)
        n += EASTL_BITSET_COUNT_STRING[w & 0xF];
    return n;
}

inline unsigned long BitsetBase<1>::to_ulong() const
{
    return static_cast<unsigned long>(mWord[0]);
}

inline BitsetBase<1>::word_type &
BitsetBase<1>::DoGetWord(size_t)
{
    return mWord[0];
}

// 0x8309E9C0
inline BitsetBase<1>::word_type
BitsetBase<1>::DoGetWord(size_t) const
{
    return mWord[0];
}


///////////////////////////////////////////////////////////////////////////
// BitsetBase<2>
///////////////////////////////////////////////////////////////////////////

inline BitsetBase<2>::BitsetBase()
{
    mWord[0] = 0;
    mWord[1] = 0;
}

inline BitsetBase<2>::BitsetBase(uint32_t value)
{
    // This implementation assumes that sizeof(value) <= sizeof(BitsetWordType).
    mWord[0] = static_cast<word_type>(value);
    mWord[1] = 0;
}

inline void BitsetBase<2>::operator&=(const this_type &x)
{
    mWord[0] &= x.mWord[0];
    mWord[1] &= x.mWord[1];
}

inline void BitsetBase<2>::operator|=(const this_type &x)
{
    mWord[0] |= x.mWord[0];
    mWord[1] |= x.mWord[1];
}

inline void BitsetBase<2>::operator^=(const this_type &x)
{
    mWord[0] ^= x.mWord[0];
    mWord[1] ^= x.mWord[1];
}

inline void BitsetBase<2>::operator<<=(size_t n)
{
    if (n >= kBitsPerWord) // parent expected to handle high bits and n >= 64
    {
        mWord[1] = mWord[0];
        mWord[0] = 0;
        n -= kBitsPerWord;
    }

    mWord[1] = (mWord[1] << n) | (mWord[0] >> (kBitsPerWord - n)); // Intentionally use | instead of +.
    mWord[0] <<= n;
    // We let the parent class turn off any upper bits.
}

inline void BitsetBase<2>::operator>>=(size_t n)
{
    if (n >= kBitsPerWord) // parent expected to handle n >= 64
    {
        mWord[0] = mWord[1];
        mWord[1] = 0;
        n -= kBitsPerWord;
    }

    mWord[0] = (mWord[0] >> n) | (mWord[1] << (kBitsPerWord - n)); // Intentionally use | instead of +.
    mWord[1] >>= n;
}

inline void BitsetBase<2>::flip()
{
    mWord[0] = ~mWord[0];
    mWord[1] = ~mWord[1];
    // We let the parent class turn off any upper bits.
}

inline void BitsetBase<2>::set()
{
    mWord[0] = ~static_cast<word_type>(0);
    mWord[1] = ~static_cast<word_type>(0);
    // We let the parent class turn off any upper bits.
}

inline void BitsetBase<2>::set(size_t i, bool value)
{
    if (value)
        mWord[i >> kBitsPerWordShift] |=  (static_cast<word_type>(1) << (i & kBitsPerWordMask));
    else
        mWord[i >> kBitsPerWordShift] &= ~(static_cast<word_type>(1) << (i & kBitsPerWordMask));
}

inline void BitsetBase<2>::reset()
{
    mWord[0] = 0;
    mWord[1] = 0;
}

inline bool BitsetBase<2>::operator==(const this_type &x) const
{
    return (mWord[0] == x.mWord[0]) && (mWord[1] == x.mWord[1]);
}

inline bool BitsetBase<2>::any() const
{
    // Or with two branches: { return (mWord[0] != 0) || (mWord[1] != 0); }
    return (mWord[0] | mWord[1]) != 0;
}

inline size_t BitsetBase<2>::count() const
{
    size_t n = 0;
    for (word_type w = mWord[0]; w; w >>= 4)
        n += EASTL_BITSET_COUNT_STRING[w & 0xF];
    for (word_type w = mWord[1]; w; w >>= 4)
        n += EASTL_BITSET_COUNT_STRING[w & 0xF];
    return n;
}

inline unsigned long BitsetBase<2>::to_ulong() const
{
    return (unsigned long)mWord[0];
}

inline BitsetBase<2>::word_type &
BitsetBase<2>::DoGetWord(size_t i)
{
    return mWord[i >> kBitsPerWordShift];
}

inline BitsetBase<2>::word_type
BitsetBase<2>::DoGetWord(size_t i) const
{
    return mWord[i >> kBitsPerWordShift];
}


///////////////////////////////////////////////////////////////////////////
// bitset::reference
///////////////////////////////////////////////////////////////////////////

template <size_t N>
inline bitset<N>::reference::reference(const bitset &x, size_t i)
    : mpBitWord(&const_cast<bitset &>(x).DoGetWord(i)),
      mnBitIndex(i & kBitsPerWordMask)
{   // We have an issue here because the above is casting away the const-ness of the source bitset.
    // Empty
}

template <size_t N>
inline typename bitset<N>::reference &
bitset<N>::reference::operator=(bool value)
{
    if (value)
        *mpBitWord |=  (static_cast<word_type>(1) << (mnBitIndex & kBitsPerWordMask));
    else
        *mpBitWord &= ~(static_cast<word_type>(1) << (mnBitIndex & kBitsPerWordMask));
    return *this;
}

template <size_t N>
inline typename bitset<N>::reference &
bitset<N>::reference::operator=(const reference &x)
{
    if (*x.mpBitWord & (static_cast<word_type>(1) << (x.mnBitIndex & kBitsPerWordMask)))
        *mpBitWord |=  (static_cast<word_type>(1) << (mnBitIndex & kBitsPerWordMask));
    else
        *mpBitWord &= ~(static_cast<word_type>(1) << (mnBitIndex & kBitsPerWordMask));
    return *this;
}

template <size_t N>
inline bool bitset<N>::reference::operator~() const
{
    return (*mpBitWord & (static_cast<word_type>(1) << (mnBitIndex & kBitsPerWordMask))) == 0;
}

template <size_t N>
inline typename bitset<N>::reference &
bitset<N>::reference::flip()
{
    *mpBitWord ^= static_cast<word_type>(1) << (mnBitIndex & kBitsPerWordMask);
    return *this;
}


///////////////////////////////////////////////////////////////////////////
// bitset
///////////////////////////////////////////////////////////////////////////

// 0x82DF3448: bitset<16>
template <size_t N>
inline bitset<N>::bitset()
    : base_type()
{
    // Empty. The base class will set all bits to zero.
}

template <size_t N>
inline bitset<N>::bitset(uint32_t value)
    : base_type(value)
{
    if ((N & kBitsPerWordMask) || (N == 0)) // If there are any high bits to clear... (If we didn't have this check, then the code below would do the wrong thing when N == 32.
        mWord[kNW - 1] &= ~(~static_cast<word_type>(0) << (N & kBitsPerWordMask)); // This clears any high unused bits.
}

template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::operator&=(const this_type &x)
{
    base_type::operator&=(x);
    return *this;
}

template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::operator|=(const this_type &x)
{
    base_type::operator|=(x);
    return *this;
}

template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::operator^=(const this_type &x)
{
    base_type::operator^=(x);
    return *this;
}

template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::operator<<=(size_t n)
{
    if ((intptr_t)n < (intptr_t)N)
    {
        base_type::operator<<=(n);
        if ((N & kBitsPerWordMask) || (N == 0)) // If there are any high bits to clear... (If we didn't have this check, then the code below would do the wrong thing when N == 32.
            mWord[kNW - 1] &= ~(~static_cast<word_type>(0) << (N & kBitsPerWordMask)); // This clears any high unused bits. We need to do this so that shift operations proceed correctly.
    }
    else
        base_type::reset();
    return *this;
}

template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::operator>>=(size_t n)
{
    if (n < N)
        base_type::operator>>=(n);
    else
        base_type::reset();
    return *this;
}

template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::set()
{
    base_type::set(); // This sets all bits.
    if ((N & kBitsPerWordMask) || (N == 0)) // If there are any high bits to clear... (If we didn't have this check, then the code below would do the wrong thing when N == 32.
        mWord[kNW - 1] &= ~(~static_cast<word_type>(0) << (N & kBitsPerWordMask)); // This clears any high unused bits. We need to do this so that shift operations proceed correctly.
    return *this;
}

/// Sets bit i to value; an index out of range is ignored.
// 0x82FC3118: bitset<16>
template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::set(size_t i, bool value)
{
    if (i < N)
        base_type::set(i, value);
    return *this;
}

// 0x8309EC80: bitset<16>
template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::reset()
{
    base_type::reset();
    return *this;
}

/// Clears bit i; an index out of range is ignored.
template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::reset(size_t i)
{
    if (i < N)
        DoGetWord(i) &= ~(static_cast<word_type>(1) << (i & kBitsPerWordMask));
    return *this;
}

template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::flip()
{
    base_type::flip();
    if ((N & kBitsPerWordMask) || (N == 0)) // If there are any high bits to clear... (If we didn't have this check, then the code below would do the wrong thing when N == 32.
        mWord[kNW - 1] &= ~(~static_cast<word_type>(0) << (N & kBitsPerWordMask)); // This clears any high unused bits. We need to do this so that shift operations proceed correctly.
    return *this;
}

/// Toggles bit i; an index out of range is ignored.
template <size_t N>
inline typename bitset<N>::this_type &
bitset<N>::flip(size_t i)
{
    if (i < N)
        DoGetWord(i) ^= (static_cast<word_type>(1) << (i & kBitsPerWordMask));
    return *this;
}

template <size_t N>
inline typename bitset<N>::this_type
bitset<N>::operator~() const
{
    return this_type(*this).flip();
}

template <size_t N>
inline typename bitset<N>::reference
bitset<N>::operator[](size_t i)
{
    return reference(*this, i);
}

template <size_t N>
inline bool bitset<N>::operator[](size_t i) const
{
    return (DoGetWord(i) & (static_cast<word_type>(1) << (i & kBitsPerWordMask))) != 0;
}

template <size_t N>
inline unsigned long bitset<N>::to_ulong() const
{
    return base_type::to_ulong();
}

template <size_t N>
inline size_t bitset<N>::count() const
{
    return base_type::count();
}

template <size_t N>
inline size_t bitset<N>::size() const
{
    return (size_t)N;
}

template <size_t N>
inline bool bitset<N>::operator==(const this_type &x) const
{
    return base_type::operator==(x);
}

// 0x82DF3458: bitset<16>
template <size_t N>
inline bool bitset<N>::operator!=(const this_type &x) const
{
    return !base_type::operator==(x);
}

/// Returns bit i; false for an index out of range.
// 0x8309EC90: bitset<16>
template <size_t N>
inline bool bitset<N>::test(size_t i) const
{
    if (i < N)
        return (DoGetWord(i) & (static_cast<word_type>(1) << (i & kBitsPerWordMask))) != 0;
    return false;
}

template <size_t N>
inline bool bitset<N>::any() const
{
    return base_type::any();
}

template <size_t N>
inline bool bitset<N>::none() const
{
    return !base_type::any();
}

template <size_t N>
inline typename bitset<N>::this_type
bitset<N>::operator<<(size_t n) const
{
    return this_type(*this).operator<<=(n);
}

template <size_t N>
inline typename bitset<N>::this_type
bitset<N>::operator>>(size_t n) const
{
    return this_type(*this).operator>>=(n);
}


///////////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////////

template <size_t N>
inline bitset<N> operator&(const bitset<N> &a, const bitset<N> &b)
{
    // We get better inlining when we don't declare temporary variables.
    return bitset<N>(a).operator&=(b);
}

template <size_t N>
inline bitset<N> operator|(const bitset<N> &a, const bitset<N> &b)
{
    return bitset<N>(a).operator|=(b);
}

template <size_t N>
inline bitset<N> operator^(const bitset<N> &a, const bitset<N> &b)
{
    return bitset<N>(a).operator^=(b);
}

} // namespace eastl

#endif // EASTL_BITSET_H
