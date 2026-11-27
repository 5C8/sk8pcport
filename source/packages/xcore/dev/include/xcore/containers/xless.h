// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::string_no_case_less, a case-insensitive less-than for C strings (ordered container keys).

#ifndef XCORE_CONTAINERS_XLESS_H
#define XCORE_CONTAINERS_XLESS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/stdc/string.h"    // rw::core::stdc::StringNoCaseCompare

namespace xcore {

/// Comparison functor that orders C strings case-insensitively (rw::core::stdc::StringNoCaseCompare).
struct string_no_case_less
{
    // 0x829673D8
    bool operator()(const char *a, const char *b) const
    {
        return rw::core::stdc::StringNoCaseCompare(a, b) < 0;
    }
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XLESS_H
