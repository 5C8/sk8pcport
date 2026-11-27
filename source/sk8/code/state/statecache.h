// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Cache: cache of the state graphs parsed from data files.

#ifndef STATE_STATECACHE_H
#define STATE_STATECACHE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_map.h"
#include "EASTL/intrusive_ptr.h"

namespace StateGraph {

class State;

/// Cache of parsed state graphs (828 bytes: a 32-node fixed_map from the hash of the file name to the State). Load
/// returns the cached State of a file, or parses the file (under data\, with StateGraph::Parser) when it is not cached
/// yet or flushCache is set; Flush empties the map.
class Cache
{
    typedef eastl::fixed_map<unsigned int,eastl::intrusive_ptr<State>,32,0,eastl::less<unsigned int>,eastl::allocator> StateMap;
    eastl::fixed_map<unsigned int,eastl::intrusive_ptr<State>,32,0,eastl::less<unsigned int>,eastl::allocator> mStateMap;

public:
    Cache();

    ~Cache();

    void Flush();

    eastl::intrusive_ptr<State> Load(const char *filename, bool flushCache);
};

} // namespace StateGraph

#endif // STATE_STATECACHE_H
