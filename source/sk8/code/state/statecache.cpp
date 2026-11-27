// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Cache: the parsed state graphs by file name hash.

#include "statecache.h"

#include "stateparser.h"
#include "rw/core/stdc/string.h"
#include "util/hashname.h"
#include "xcore/impl/fileloader.h"

#include <string.h>

namespace StateGraph {

/**
  \brief An empty cache.
*/
// 0x82FFA0F8
Cache::Cache()
{
}

/**
  \brief Releases the cached states.
*/
// 0x82FF8AA0
Cache::~Cache()
{
}

/**
  \brief Releases all cached states.
*/
// 0x82FF61A8
void Cache::Flush()
{
    mStateMap.clear();
}

/**
  \brief The state graph of a file: the cached one, or (when not cached yet or flushCache is set) the file
         parsed again, from under data\, and cached.
  \param filename    The state file name.
  \param flushCache  Parse the file even when it is cached.
  \return            The file's root state.
*/
// 0x83079658
eastl::intrusive_ptr<State> Cache::Load(const char *filename, bool flushCache)
{
    const unsigned int key = GetHashValue32(filename);
    StateMap::iterator iter = mStateMap.find(key);
    if (iter == mStateMap.end() || flushCache)
    {
        // State files live under data\: prefix the name unless it has the directory already.
        const char *prefix = "";
        if (strstr(filename, "data\\") == NULL)
            prefix = "data\\";

        char pathBuffer[256];
        rw::core::stdc::Sprintf(pathBuffer, "%s%s", prefix, filename);
        char szFullPath[256];
        xcore::ConvertSlashes(pathBuffer, szFullPath);

        Parser parser(NULL, NULL);
        eastl::intrusive_ptr<State> state = parser.Parse(szFullPath, NULL);
        mStateMap[key] = state.get();
        return state;
    }
    return iter->second;
}

} // namespace StateGraph
