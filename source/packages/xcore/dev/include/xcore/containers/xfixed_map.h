// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xfixed map header of xcore (dev\include\xcore\containers).
///
/// Recreated (files1): the PDB names it in the file lists of 45 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef XCORE_CONTAINERS_XFIXED_MAP_H
#define XCORE_CONTAINERS_XFIXED_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_hash_map.h"
#include "EASTL/fixed_map.h"
#include "xcore/containers/xcontainer_common.h"

namespace xcore {

/// eastl::fixed_map with room for nodeCount nodes inside the object; when bEnableOverflow is nonzero
/// it grows past them with memory from xcore memory category categoryID (eastl_allocator).
template <typename Key, typename T, int categoryID, int variant, int nodeCount, int bEnableOverflow, typename Compare>
class xfixed_map : public eastl::fixed_map<Key,T,nodeCount,bEnableOverflow,Compare,eastl_allocator<categoryID,variant> >
{
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XFIXED_MAP_H
