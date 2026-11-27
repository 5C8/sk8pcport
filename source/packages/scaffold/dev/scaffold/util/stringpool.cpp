// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Util::PooledString's string pool: texts interned as reference-counted SharedStrings, kept in a
/// hash map under their string hash and guarded by a spin lock.

#include "StringPool.h"
#include "singletonholder.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/xallocator.h"
#include "rw/core/stdc/string.h"

#include <new>
#include <stdarg.h>

namespace Util {

/**
  \brief Sets the string to printf-style formatted text.
  \param fmt  The printf format, followed by its arguments.
  \return     This string.
*/
// 0x83749080
PooledString &PooledString::sprintf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);

    eastl::string str;
    str.sprintf_va_list(fmt, args);
    va_end(args);

    mString = GetString(str.c_str(), str.length());
    return *this;
}

/**
  \brief Finds the pooled SharedString of a text, adding one to the pool when there is none yet.
  \param str  The text (need not be 0-terminated).
  \param len  Length of the text in bytes.
  \return     The text's SharedString, or NULL for an empty text.
*/
// 0x83748270
PooledString::SharedString *PooledString::GetString(const char *str, unsigned int len)
{
    if (len == 0)
        return NULL;

    EA::Thread::AutoSpinLock autoLock(GetLock());

    const unsigned int hash = GetStringHash(str, len);
    SharedStringMap::const_iterator it = GetStrings().find(hash);
    if (it != GetStrings().end())
        return it->second;

    // One block holds the SharedString followed by a 0-terminated copy of the text.
    typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorHolder;
    char *block = static_cast<char *>(XAllocatorHolder::Instance().GetCoreAllocator(kMemCategory_EASTL)
                                          .Alloc(sizeof(SharedString) + len + 1, "PooledString", 0, 4, 0));
    char *text = block + sizeof(SharedString);
    rw::core::stdc::MemCopy(text, str, len);
    text[len] = '\0';

    SharedString *sharedString = new (block) SharedString(text, len, hash);
    GetStrings().insert(eastl::make_pair(hash, sharedString));
    return sharedString;
}

/**
  \brief Removes a text's SharedString from the pool (its destructor calls this).
  \param hash  String hash of the text.
*/
// 0x83748428
void PooledString::RmvString(unsigned int hash)
{
    EA::Thread::AutoSpinLock autoLock(GetLock());
    GetStrings().erase(hash);
}

} // namespace Util
