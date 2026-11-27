// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::xfixed_string, an eastl::fixed_string whose overflow memory comes from an xcore memory
/// category.

#ifndef XCORE_CONTAINERS_XFIXED_STRING_H
#define XCORE_CONTAINERS_XFIXED_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcontainer_common.h"
#include "EASTL/fixed_string.h"

namespace xcore {

/// eastl::fixed_string with room for nodeCount characters inside the object; when bEnableOverflow is
/// nonzero it grows past them with memory from xcore memory category categoryID (eastl_allocator).
template <typename T, int nodeCount, int categoryID, int variant, int bEnableOverflow>
class xfixed_string : public eastl::fixed_string<T,nodeCount,bEnableOverflow,eastl_allocator<categoryID,variant> >
{
    typedef eastl::fixed_string<T,nodeCount,bEnableOverflow,eastl_allocator<categoryID,variant> > tBaseType;

public:
    // 0x82A34E58: xfixed_string<char,64,18,0,0>
    // 0x8383CAE8: xfixed_string<char,64,9,0,0>
    // 0x8383CCA8: xfixed_string<char,64,9,1,0>
    // 0x8383CD30: xfixed_string<char,100,9,1,0>
    // 0x8383D1C0: xfixed_string<char,128,9,0,0>
    // 0x8383D228: xfixed_string<char,32,9,0,0>
    xfixed_string(const char *p)
        : tBaseType(p)
    {
    }

    // 0x82ABD958: xfixed_string<char,128,9,0,0>
    // 0x82C09670: xfixed_string<char,64,9,1,0>
    // 0x82C096D8: xfixed_string<char,100,9,1,0>
    // 0x8383D1F8: xfixed_string<char,32,9,0,0>
    // 0x838F2D90: xfixed_string<char,64,9,0,0>
    // 0x838F32E0: xfixed_string<char,32,20,1,0>
    xfixed_string()
    {
    }
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XFIXED_STRING_H
