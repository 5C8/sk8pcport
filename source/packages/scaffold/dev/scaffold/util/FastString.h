// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Util::FastString<size>: a string of up to size characters of [0-9A-Z_] (lower case is folded
/// to upper case), packed six characters to a 32-bit word, so that copies, comparisons and hashes
/// are a few integer operations.

#ifndef SCAFFOLD_UTIL_FASTSTRING_H
#define SCAFFOLD_UTIL_FASTSTRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/endianswap.h"
#include "xcore/impl/assert.h"

namespace Util {

template <int size>
class FastString;

/*
    The character codes of a FastString word: 0 ends the string, '0'-'9' are 1-10, 'A'-'Z' (and
    'a'-'z') are 11-36 and '_' is 37. A word holds six codes as the digits of a base 38 number,
    the first character in the highest digit (weight 38^5 = 79235168), so that comparing the words
    as integers compares the strings.

    FastString<1> to FastString<6> are one such word each. They are all written by the macro
    FASTSTRING_WORD_CLASS below, so every member of FastString<N> belongs to the line of the
    FASTSTRING_WORD_CLASS(N) that declares it: the asserts of FastString<6> report line 271.

    The members are __forceinline: the shipped code inlines every level of the recursion (the
    operator=(const char *) of FastString<60> holds ten copies of Assign), which the compiler's
    own inlining heuristics do not do.
*/

#define FASTSTRING_WORD_CLASS(N) \
/** One 32-bit word of up to six characters (the base of the FastString recursion). */ \
template <> \
class FastString<N> \
{ \
    typedef const FastString<N> &InParam; \
    typedef FastString<N> &OutParam; \
    typedef FastString<N> &InOutParam; \
    typedef unsigned int BaseType; \
public: \
    static const int MAX_SIZE = 7; \
    unsigned int mHead; \
 \
    __forceinline FastString() : mHead(0) \
    { \
    } \
 \
    FastString(const char *); \
 \
    FastString(void *); \
 \
    __forceinline FastString(unsigned int encodedStr) : mHead(encodedStr) \
    { \
    } \
 \
    FastString(const FastString<N> &); \
 \
    __forceinline unsigned int GetHash() const \
    { \
        return mHead; \
    } \
 \
    /** The word at mem, byte swapped when endianswap is set. */ \
    __forceinline void Read(void *mem, bool endianswap) \
    { \
        mHead = *static_cast<unsigned int *>(mem); \
        if (endianswap) \
        { \
            rw::ForcedEndianSwap(mHead); \
        } \
    } \
 \
    /** The word at mem, byte swapped when endianswap is set (n, the length, is not needed). */ \
    __forceinline void Read(void *mem, int n, bool endianswap) \
    { \
        mHead = *static_cast<unsigned int *>(mem); \
        if (endianswap) \
        { \
            rw::ForcedEndianSwap(mHead); \
        } \
    } \
 \
    void Write(void *, bool) const; \
 \
    /** Encodes the first six characters of src. Returns whether that was the whole string. */ \
    __forceinline bool Assign(const char *src) \
    { \
        XCORE_ASSERT_MSG(src != NULL, "FastString: trying to assign from a Null string"); \
        int count = 0; \
        unsigned int weight = 79235168; \
        mHead = 0; \
        int c = *src; \
        while (c != 0 && count < 6) \
        { \
            int code; \
            if (c >= 'a') \
            { \
                XCORE_ASSERT_MSG(c <= 'z', "FastString: character %c is not in FastString alphabet", c); \
                code = c - 'a' + 11; \
            } \
            else if (c <= '9') \
            { \
                XCORE_ASSERT_MSG(c >= '0', "FastString: character %c is not in FastString alphabet", c); \
                code = c - '0' + 1; \
            } \
            else if (c <= 'Z') \
            { \
                XCORE_ASSERT_MSG(c >= 'A', "FastString: character %c is not in FastString alphabet", c); \
                code = c - 'A' + 11; \
            } \
            else \
            { \
                XCORE_ASSERT_MSG(c == '_', "FastString: character %c is not in FastString alphabet", c); \
                code = c - '_' + 37; \
            } \
            mHead += code * weight; \
            ++src; \
            ++count; \
            weight /= 38; \
            c = *src; \
        } \
        return c == 0; \
    } \
 \
    __forceinline FastString<N> &operator=(const char *src) \
    { \
        Assign(src); \
        return *this; \
    } \
 \
    __forceinline FastString<N> &operator=(const FastString<N> &assigned) \
    { \
        mHead = assigned.mHead; \
        return *this; \
    } \
 \
    __forceinline FastString<N> &operator=(unsigned int str) \
    { \
        mHead = str; \
        return *this; \
    } \
 \
    bool operator==(unsigned int) const; \
 \
    __forceinline bool operator==(const FastString<N> &cmp) const \
    { \
        return mHead == cmp.mHead; \
    } \
 \
    bool operator!=(unsigned int) const; \
 \
    __forceinline bool operator!=(const FastString<N> &cmp) const \
    { \
        return mHead != cmp.mHead; \
    } \
 \
    bool operator>=(const FastString<N> &) const; \
 \
    bool operator<=(const FastString<N> &) const; \
 \
    __forceinline bool operator>(const FastString<N> &cmp) const \
    { \
        return mHead > cmp.mHead; \
    } \
 \
    __forceinline bool operator<(const FastString<N> &cmp) const \
    { \
        return mHead < cmp.mHead; \
    } \
 \
    __forceinline operator unsigned int() const \
    { \
        return mHead; \
    } \
 \
    /** -1, 0 or 1 as this string sorts before, equal to or after cmp. */ \
    __forceinline int StringCompare(const FastString<N> &cmp) const \
    { \
        return (mHead < cmp.mHead) ? -1 : (mHead != cmp.mHead); \
    } \
 \
    /** Decodes the six characters to dst (upper case, code 0 as '\0') and counts the others in length. */ \
    __forceinline void ToUpperString(char *dst, int &length) const \
    { \
        unsigned int value = mHead; \
        for (int i = 5; i >= 0; --i) \
        { \
            int c = value % 38; \
            if (c != 0) \
            { \
                if (c <= 10) \
                { \
                    c += '0' - 1; \
                } \
                else if (c == 37) \
                { \
                    c = '_'; \
                } \
                else \
                { \
                    c += 'A' - 11; \
                } \
                ++length; \
            } \
            dst[i] = static_cast<char>(c); \
            value /= 38; \
        } \
        dst[6] = 0; \
    } \
 \
    /** Decodes the six characters to dst (upper case, code 0 as '\0'), then a terminating 0. */ \
    __forceinline void ToUpperString(char *dst) const \
    { \
        unsigned int value = mHead; \
        for (int i = 5; i >= 0; --i) \
        { \
            int c = value % 38; \
            if (c != 0) \
            { \
                if (c <= 10) \
                { \
                    c += '0' - 1; \
                } \
                else if (c == 37) \
                { \
                    c = '_'; \
                } \
                else \
                { \
                    c += 'A' - 11; \
                } \
            } \
            dst[i] = static_cast<char>(c); \
            value /= 38; \
        } \
        dst[6] = 0; \
    } \
 \
    struct Hash \
    { \
        unsigned int operator()(const FastString<N> &) const; \
    }; \
};

FASTSTRING_WORD_CLASS(1)
FASTSTRING_WORD_CLASS(2)
FASTSTRING_WORD_CLASS(3)
FASTSTRING_WORD_CLASS(4)
FASTSTRING_WORD_CLASS(5)
// The members of FastString<6> in the binary:
// 0x827AE8B0: FastString()
// 0x827AE8C0: FastString(unsigned int)
// 0x8284AC60: Read(void *, bool)
// 0x8284ACA8: Read(void *, int, bool)
// 0x827AE8D0: Assign(const char *)
// 0x827AEAC0: operator=(const char *)
// 0x827AECA8: operator=(const FastString<6> &)
// 0x827AECB8: operator=(unsigned int)
// 0x827F2030: GetHash(), 0x82842830: operator unsigned int()
// 0x827F2048: operator==, 0x827F2068: operator!=, 0x82842810: operator<
// 0x82D562E0: StringCompare
// 0x82FD3A30: ToUpperString(char *, int &)
// 0x827F2090: ToUpperString(char *)
FASTSTRING_WORD_CLASS(6)

#undef FASTSTRING_WORD_CLASS

/// A string of up to size characters: the first six in mHead, the rest in mTail (a FastString of
/// size - 6, so the recursion ends at one of the one-word classes above). MAX_SIZE counts the
/// terminating 0 of the decoded string.
template <int size>
class FastString
{
    typedef const FastString<size> &InParam;
    typedef FastString<size> &OutParam;
    typedef FastString<size> &InOutParam;
    typedef unsigned int BaseType;
public:
    static const int MAX_SIZE = size + 1;
    FastString<6> mHead;
    FastString<size - 6> mTail;

    // 0x82848D30: FastString<12> (0x827DA2A0 <18>, 0x8284E700 <24>, 0x827E4B80 <30>, 0x82856B58 <36>,
    // 0x829FBE10 <42>, 0x829FF798 <48>, 0x82A02DB8 <54>, 0x82A08CF8 <60>)
    __forceinline FastString() : mHead(0u), mTail(0u)
    {
    }

    // 0x82856C18: FastString<30> (0x827E6398 <36>, 0x82A0CD60 <60>)
    __forceinline FastString(const char *src)
    {
        *this = src;
    }

    FastString(void *);

    // 0x827CD860: FastString<12> (0x8284CED0 <18>, 0x827E4248 <24>, 0x8284F9C0 <30>, 0x829F93E8 <36>,
    // 0x829FBE90 <42>, 0x829FF848 <48>, 0x82A02E90 <54>)
    __forceinline FastString(unsigned int encodedStr)
    {
        *this = encodedStr;
    }

    // 0x8284F760: FastString<30> (0x827E5598 <36>, 0x82A08E18 <60>)
    __forceinline FastString(const FastString<size> &str)
    {
        *this = str;
    }

    /// A copy of a FastString of another size, truncated or padded with code 0.
    // 0x82862620: FastString<30>(const FastString<30> &) (0x82DAF600 <30> from <36>, 0x82866BB0 <36>
    // from <36>, 0x82B4BA30 <36> from <30>)
    template <int otherSize>
    __forceinline FastString(const FastString<otherSize> &str)
    {
        Read(const_cast<FastString<otherSize> *>(&str), otherSize, false);
    }

    /// The sum of the words.
    // 0x827FCE68: GetHash<12> (0x8280A1E0 <18>, 0x8281B060 <24>, 0x82824778 <30>, 0x8282BDA0 <36>)
    __forceinline unsigned int GetHash() const
    {
        return mHead.GetHash() + mTail.GetHash();
    }

    void Read(void *, bool);

    /**
      \brief Reads the words of a q-character string at mem (byte swapped when endianswap is
             set); the words past q characters are set to 0.
    */
    // 0x8284D3D8: Read<12> (0x8284EC20 <18>, 0x8284FDA8 <24>, 0x82857D98 <30>, 0x828628C0 <36>)
    __forceinline void Read(void *mem, int q, bool endianswap)
    {
        mHead.Read(mem, endianswap);
        const int tailLength = q - 6;
        if (tailLength > 0)
        {
            mTail.Read(static_cast<unsigned int *>(mem) + 1, tailLength, endianswap);
        }
        else
        {
            mTail = 0u;
        }
    }

    void Write(void *, bool) const;

    /// Encodes src: six characters per word, the words past its end set to 0.
    // 0x827CD898: operator=<12> (0x827DA2E8 <18>, 0x827E42B0 <24>, 0x827E4BC8 <30>, 0x827E5648 <36>,
    // 0x829FBFF8 <42>, 0x829FF9E8 <48>, 0x82A03040 <54>, 0x82A09050 <60>)
    __forceinline FastString<size> &operator=(const char *src)
    {
        if (!mHead.Assign(src))
        {
            mTail = src + 6;
        }
        else
        {
            mTail = 0u;
        }
        return *this;
    }

    // 0x827CD840: operator=<12> (0x827DA278 <18>, 0x827E4210 <24>, 0x827E4B30 <30>, 0x82856BB8 <36>,
    // 0x829FBF38 <42>, 0x829FF910 <48>, 0x82A02FA0 <54>, 0x82A08FA0 <60>)
    __forceinline FastString<size> &operator=(const FastString<size> &assigned)
    {
        mHead = assigned.mHead;
        mTail = assigned.mTail;
        return *this;
    }

    /// The encoded first word str; the other words are set to 0.
    // 0x827CD880: operator=<12> (0x827DA2C8 <18>, 0x827E4288 <24>, 0x827E54D0 <30>, 0x829F9460 <36>,
    // 0x829FBFB0 <42>, 0x829FF998 <48>, 0x82A04098 <54>)
    __forceinline FastString<size> &operator=(unsigned int str)
    {
        mHead = str;
        mTail = 0u;
        return *this;
    }

    bool operator==(unsigned int) const;

    // 0x827FBBE8: operator==<12> (0x82809720 <18>, 0x8281A288 <24>, 0x82824208 <30>, 0x8282B2E8 <36>,
    // 0x82A64C08 <42>, 0x82A65EC0 <48>, 0x82A66FE8 <54>, 0x82A67470 <60>)
    __forceinline bool operator==(const FastString<size> &cmp) const
    {
        return (mHead != cmp.mHead) ? false : (mTail == cmp.mTail);
    }

    bool operator!=(unsigned int) const;

    // 0x82848D48: operator!=<12> (0x8284CEF8 <18>, 0x8284E730 <24>, 0x8284F7D8 <30>, 0x82B3F748 <36>)
    __forceinline bool operator!=(const FastString<size> &cmp) const
    {
        return (mHead != cmp.mHead) ? true : (mTail != cmp.mTail);
    }

    bool operator>=(const FastString<size> &) const;

    bool operator<=(const FastString<size> &) const;

    bool operator>(const FastString<size> &) const;

    // 0x82848D90: FastString<12>::operator< (0x8284CF50 <18>, 0x8284E7A8 <24>, 0x8284F870 <30>, 0x8284FCD8 <36>)
    __forceinline bool operator<(const FastString<size> &cmp) const
    {
        return (mHead > cmp.mHead) ? false : ((mHead < cmp.mHead) ? true : (mTail < cmp.mTail));
    }

    /// -1, 0 or 1 as this string sorts before, equal to or after cmp.
    // 0x82D57848: StringCompare<12> (0x82D5B800 <18>, 0x82D606F0 <24>, 0x82D62D58 <30>, 0x82D64DE8 <36>)
    __forceinline int StringCompare(const FastString<size> &cmp) const
    {
        return (mHead > cmp.mHead) ? 1 : ((mHead < cmp.mHead) ? -1 : mTail.StringCompare(cmp.mTail));
    }

    /**
      \brief Decodes the string to dst, six characters per word (upper case, code 0 as '\0'),
             then a terminating 0; length is increased by the number of characters.
    */
    // 0x82FD3EF8: ToUpperString<12> (0x82FD4A38 <18>, 0x82FD5540 <24>, 0x82FD6400 <30>, 0x82FD7288 <36>)
    __forceinline void ToUpperString(char *dst, int &length) const
    {
        mHead.ToUpperString(dst, length);
        mTail.ToUpperString(dst + 6, length);
    }

    /// Decodes the string to dst, six characters per word (upper case, code 0 as '\0'), then a
    /// terminating 0.
    // 0x827FBC28: ToUpperString<12> (0x82809770 <18>, 0x8281A2F8 <24>, 0x82824378 <30>, 0x8282B398 <36>)
    __forceinline void ToUpperString(char *dst) const
    {
        mHead.ToUpperString(dst);
        mTail.ToUpperString(dst + 6);
    }

    /// Hash function object for hash containers: GetHash.
    struct Hash
    {
        // 0x82831160: Hash<36>
        unsigned int operator()(const FastString<size> &val) const
        {
            return val.GetHash();
        }
    };
};

} // namespace Util

#endif // SCAFFOLD_UTIL_FASTSTRING_H
