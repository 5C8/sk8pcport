// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::Cache: the cache of the loaded transferable behaviours.

#ifndef STATE_TRANSFERABLE_TRANSFERABLEBEHAVIOURCACHE_H
#define STATE_TRANSFERABLE_TRANSFERABLEBEHAVIOURCACHE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "transferablebehaviour.h"
#include "EASTL/hash_map.h"

namespace BehaviourGraph {

/// Cache of the parsed transferable behaviours by the hash of their file name. Load(szFileName, flushCache) returns the
/// cached behaviour, or, when there is none or flushCache is set, parses "data\" + szFileName with a BehaviourParser and
/// caches the result; Flush empties the cache.
class Cache
{
    typedef eastl::hash_map<unsigned int,eastl::intrusive_ptr<TransferableBehaviour>,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> BehaviourMap;
    eastl::hash_map<unsigned int,eastl::intrusive_ptr<TransferableBehaviour>,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> mBehaviourMap;

public:
    Cache();

    ~Cache();

    void Flush();

    eastl::intrusive_ptr<TransferableBehaviour> Load(const char *szFileName, bool flushCache);
};

} // namespace BehaviourGraph

#endif // STATE_TRANSFERABLE_TRANSFERABLEBEHAVIOURCACHE_H
