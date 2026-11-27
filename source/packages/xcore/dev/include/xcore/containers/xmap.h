// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xmap header of xcore (dev\include\xcore\containers).
///
/// Recreated (files1): the PDB names it in the file lists of 50 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef XCORE_CONTAINERS_XMAP_H
#define XCORE_CONTAINERS_XMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_vector.h"
#include "EASTL/map.h"
#include "xcore/containers/xcontainer_common.h"

namespace xcore {

/// eastl::map that allocates from xcore memory category categoryID (eastl_allocator).
template <typename Key, typename T, int categoryID, int variant, typename Compare>
class xmap : public eastl::map<Key,T,Compare,eastl_allocator<categoryID,variant> >
{
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XMAP_H
