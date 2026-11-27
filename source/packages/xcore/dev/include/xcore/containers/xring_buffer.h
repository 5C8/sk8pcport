// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::xring_buffer, an eastl::ring_buffer stored in an xcore::xvector.

#ifndef XCORE_CONTAINERS_XRING_BUFFER_H
#define XCORE_CONTAINERS_XRING_BUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcontainer_common.h"
#include "EASTL/bonus/ring_buffer.h"
#include "xcore/containers/xvector.h"  // xcore::xvector

namespace xcore {

/// eastl::ring_buffer whose storage is an xvector<T, categoryID, variant>, i.e. memory from xcore
/// memory category categoryID.
template <typename T, int categoryID, int variant>
class xring_buffer : public eastl::ring_buffer<T,xvector<T,categoryID,variant> >
{
    typedef eastl::ring_buffer<T,xvector<T,categoryID,variant> > tBaseType;

public:
    /**
      \brief Constructs an empty ring buffer with room for cap elements.

      The default argument's value is not in the binary (callers pass cap explicitly), but it exists:
      the PDB lists a compiler-generated default constructor closure for the class.
    */
    // 0x82A57530: xring_buffer<Sk8::Skater::BreadCrumbManager::tBreadCrumb,42,1>
    // 0x82A88D90: xring_buffer<rw::math::vpu::Vector2,46,1>
    xring_buffer(int cap = 0)
        : tBaseType(cap)
    {
    }
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XRING_BUFFER_H
