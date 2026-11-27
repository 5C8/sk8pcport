// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::xdeque, an eastl::deque that allocates from an xcore memory category.

#ifndef XCORE_CONTAINERS_XDEQUE_H
#define XCORE_CONTAINERS_XDEQUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcontainer_common.h"
#include "EASTL/deque.h"

namespace xcore {

/// eastl::deque (default subarray size) whose memory comes from xcore memory category categoryID
/// through eastl_allocator<categoryID, variant>.
template <typename T, int categoryID, int variant>
class xdeque : public eastl::deque<T,eastl_allocator<categoryID,variant> >
{
    typedef eastl::deque<T,eastl_allocator<categoryID,variant> > tBaseType;

public:
    /**
      \brief Constructs a deque of n default-constructed elements.

      The default argument's value is not in the binary (callers pass n explicitly), but it exists:
      the PDB lists a compiler-generated default constructor closure for the class.
    */
    // 0x82A337F0: xdeque<eastl::pair<float,float>,18,0>
    // 0x82C756C8: xdeque<Sk8::Net::Ptr<Sk8::Flow::StateMessage>,46,0>
    xdeque(int n = 0)
        : tBaseType(n)
    {
    }
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XDEQUE_H
