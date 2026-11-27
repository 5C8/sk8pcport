// (c) Electronic Arts. All Rights Reserved.

/// \file
/// UCrc32, a 32-bit identifier made by hashing a name with stringhash32.

#ifndef SCAFFOLD_UTIL_UCRC_H
#define SCAFFOLD_UTIL_UCRC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "stringhash.h"
#include "xcore/impl/memory.h"

namespace EventSys {
struct Hash32;
} // namespace EventSys

namespace Attrib {
class StringKey;
} // namespace Attrib

/// A name stored as its 32-bit stringhash32 value; compared by value. 0 is the null value.
class UCrc32
{
public:
    static const UCrc32 kNull;
private:
    unsigned int mCRC;

public:
    UCrc32(unsigned int);

    UCrc32(const EventSys::Hash32 &rhs);

    UCrc32(const Attrib::StringKey &);

    UCrc32(const void *, unsigned int);

    // 0x837784E8
    UCrc32(const char *name)
    {
        mCRC = stringhash32(name);
    }

    // 0x837330C8
    UCrc32()
    : mCRC(0)
    {
    }

    // 0x83778528
    const UCrc32 &operator=(const char *from)
    {
        mCRC = stringhash32(from);
        return *this;
    }

    bool operator<(const UCrc32 &) const;

    // 0x83778568
    unsigned int GetValue() const
    {
        return mCRC;
    }

    void SetValue(unsigned int);
};

void *operator new(unsigned int size, xcore::MemCategoryID catID, unsigned int flags);

// 0x83778570
inline bool operator==(const UCrc32 &a, const UCrc32 &b)
{
    return a.GetValue() == b.GetValue();
}

// 0x83778588
inline bool operator!=(const UCrc32 &a, const UCrc32 &b)
{
    return a.GetValue() != b.GetValue();
}

// 0x837785A8
inline bool operator!=(const UCrc32 &a, const char *b)
{
    return a.GetValue() != stringhash32(b);
}

#endif // SCAFFOLD_UTIL_UCRC_H
