// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Util::PooledString: strings interned in a global pool, compared and hashed by their hash.
///
/// The inline members sit on the lines of the shipped header (~SharedString's assert passes its
/// __LINE__, 61); the address comments are at the line ends to keep them there.

#ifndef SCAFFOLD_UTIL_STRINGPOOL_H
#define SCAFFOLD_UTIL_STRINGPOOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "stringhash.h"
#include "EASTL/intrusive_ptr.h"
#include "EASTL/string.h"
#include "eathread/eathread_spinlock.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/impl/assert.h"
#include <string.h>

namespace Util {

/// A string interned in a global pool: all PooledStrings of equal text share one reference-counted
/// SharedString, which the pool finds by the text's stringhash32. Equality is a pointer compare;
/// ordering and hashing use the hash. A default PooledString is "" with hash 0.
class PooledString
{
public:
    PooledString() {}                                                                               // 0x82E048F0
    PooledString(const char *str) : mString(GetString(str, str ? strlen(str) : 0)) {}               // 0x828E8AC0
    PooledString(const char *str, unsigned int len) : mString(GetString(str, len)) {}               // 0x82EBFA48
    PooledString(const eastl::basic_string<char,eastl::allocator> &);
    PooledString(const PooledString &src) { mString = src.mString; }                                // 0x82B573E0

    // The text ("" when there is none) and its hash (0 when there is none).
    const char *c_str() const { return mString ? mString->c_str() : ""; }                          // 0x82ADECC8
    unsigned int hash_value() const { return mString ? mString->hash_value() : 0; }                // 0x82BF8338
    unsigned int length() const;
    bool empty() const;
    PooledString &sprintf(const char *fmt, ...);

    PooledString &operator=(const PooledString &src) { mString = src.mString; return *this; }       // 0x82B56990
    PooledString &operator=(const eastl::basic_string<char,eastl::allocator> &);
    PooledString &operator=(const char *str) { mString = GetString(str, strlen(str)); return *this; }  // 0x82EBFAC0
    bool operator==(const PooledString &str) const { return mString == str.mString; }              // 0x82B54530
    bool operator==(const char *src) const { return GetStringHash(src, strlen(src)) == hash_value(); }  // 0x82EBCE98
    bool operator!=(const PooledString &str) const { return mString != str.mString; }              // 0x82E4B730
    bool operator<(const PooledString &src) const { return hash_value() < src.hash_value(); }      // 0x82EBCF48

    static unsigned int GetStringHash(const char *k, unsigned int bytes) { return stringhash32(k, bytes); }  // 0x82EB64F8

    /// One pooled text: the characters (owned by the pool), their length and hash, and the number
    /// of PooledStrings referring to it. Releasing the last reference deletes it; the destructor
    /// takes it out of the pool.
    struct SharedString
    {
        SharedString(const char *str, unsigned int size, unsigned int hash) : mRefCount(0), mString(str), mLength(size), mHash(hash) {}  // 0x8373A970
        ~SharedString() { XCORE_ASSERT(mRefCount.GetValue() == 0); PooledString::RmvString(mHash); }  // 0x828CCFD8

        const char *c_str() const { return mString; }                                                   // 0x82AC6EB0
        unsigned int hash_value() const { return mHash; }                                               // 0x82BE9028
        unsigned int length() const;

        void AddRef() { mRefCount.Increment(); }                                                        // 0x828CD070
        void Release() { if (mRefCount.Decrement() == 0) delete this; }                                 // 0x828D72D8

    private:
        EA::Thread::AtomicInt<int> mRefCount;
        const char *mString;
        unsigned int mLength;
        unsigned int mHash;
    };

    typedef eastl::intrusive_ptr<PooledString::SharedString> SharedStringPtr;
    typedef xcore::xhash_map<unsigned int,PooledString::SharedString *,19,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0> SharedStringMap;

private:
    static PooledString::SharedString *GetString(const char *str, unsigned int len);
    static void RmvString(unsigned int hash);
    static EA::Thread::SpinLock &GetLock() { static EA::Thread::SpinLock sSpinLock; return sSpinLock; }    // 0x8373A9A0
    static SharedStringMap &GetStrings() { static SharedStringMap sStrings; return sStrings; }             // 0x837481C0

    SharedStringPtr mString;
};

} // namespace Util

namespace eastl {

/// Hashes a PooledString by its string hash (the order PooledString::operator< uses).
template <>
struct hash<Util::PooledString>
{
    size_t operator()(const Util::PooledString &x) const { return x.hash_value(); }                 // 0x82BF8370
};

} // namespace eastl

#endif // SCAFFOLD_UTIL_STRINGPOOL_H
