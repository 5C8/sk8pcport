// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xfixed hash map header of xcore (dev\include\xcore\containers).
///
/// Recreated (files1): the PDB names it in the file lists of 52 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef XCORE_CONTAINERS_XFIXED_HASH_MAP_H
#define XCORE_CONTAINERS_XFIXED_HASH_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assman.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"

namespace xcore {

/// eastl::fixed_hash_map with nodeCount nodes and bucketCount buckets inside the object; when
/// bEnableOverflow is nonzero it grows past them with memory from xcore memory category categoryID
/// (eastl_allocator).
template <typename Key, typename T, int categoryID, int variant, int nodeCount, int bucketCount, int bEnableOverflow,
          typename Hash, typename Predicate, int bCacheHashCode>
class xfixed_hash_map : public eastl::fixed_hash_map<Key,T,nodeCount,bucketCount,bEnableOverflow,Hash,Predicate,bCacheHashCode,eastl_allocator<categoryID,variant> >
{
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XFIXED_HASH_MAP_H
