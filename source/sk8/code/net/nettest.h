// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net online tests of the debug front end: RegisterTests makes them (the test classes are
/// NetTest.cpp's own: their members are inline, net_lib COMDATs on NetTest.cpp lines).

#ifndef NET_NETTEST_H
#define NET_NETTEST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netinterfaces.h"
#include "EASTL/vector.h"

namespace Sk8 {
namespace Net {

void RegisterTests(eastl::vector<Ptr<IOnlineTest>,eastl::allocator> &tests);

extern const char *kProgressionLevelIds[2][4];

} // namespace Net
} // namespace Sk8

#endif // NET_NETTEST_H
