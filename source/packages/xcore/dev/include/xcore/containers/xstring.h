// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::xstring, an eastl::basic_string<char> that allocates from an xcore memory category, and
/// xcore::hash, the string hash functor of the xcore hash containers.

#ifndef XCORE_CONTAINERS_XSTRING_H
#define XCORE_CONTAINERS_XSTRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "xcontainer_common.h"

namespace xcore {

/// Hash functor for string types (any T with c_str()): the 32-bit FNV-1 hash of the characters, as
/// eastl::string_hash computes it. The game uses it for Util::PooledString keys.
template <typename T>
struct hash
{
    // 0x82B56180: hash<Util::PooledString>
    unsigned int operator()(const T &x) const
    {
        const unsigned char *p = (const unsigned char *)x.c_str();
        unsigned int c, result = 2166136261U; // FNV-1 offset basis

        while ((c = *p++) != 0)
            result = (result * 16777619) ^ c; // FNV-1 prime

        return result;
    }
};

/// eastl::basic_string<char> whose memory comes from xcore memory category categoryID through
/// eastl_allocator<categoryID, variant>.
template <int categoryID, int variant>
class xstring : public eastl::basic_string<char,eastl_allocator<categoryID,variant> >
{
    typedef eastl::basic_string<char,eastl_allocator<categoryID,variant> > tBaseType;

public:
    // Not emitted in the binary.
    xstring(const char *p, unsigned int n);

    // 0x82A34E08: xstring<18,0>
    xstring(const char *p)
        : tBaseType(p)
    {
    }

    // 0x82F20AC8: xstring<37,0>
    xstring()
    {
    }
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XSTRING_H
