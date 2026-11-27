// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::Cache: the parsed transferable behaviours by file name hash.

#include "transferablebehaviourcache.h"

#include "behaviourparser.h"
#include "rw/core/stdc/string.h"
#include "util/hashname.h"
#include "xcore/impl/fileloader.h"

namespace BehaviourGraph {

/**
  \brief An empty cache.
*/
// 0x83074E78
Cache::Cache()
{
}

/**
  \brief Releases the cached behaviours.
*/
// 0x82FF9598
Cache::~Cache()
{
}

/**
  \brief Releases all cached behaviours.
*/
// 0x82FF6C18
void Cache::Flush()
{
    mBehaviourMap.clear();
}

/**
  \brief The behaviour of a file: the cached one, or (when not cached yet or flushCache is set) the
         file parsed again, from under data\, processed and cached.
  \param szFileName  The behaviour file name.
  \param flushCache  Parse the file even when it is cached.
  \return            The file's behaviour.
*/
// 0x82FF6C68
eastl::intrusive_ptr<TransferableBehaviour> Cache::Load(const char *szFileName, bool flushCache)
{
    const unsigned int key = GetHashValue32(szFileName);
    BehaviourMap::iterator iter = mBehaviourMap.find(key);
    if (iter == mBehaviourMap.end() || flushCache)
    {
        char pathBuffer[256];
        rw::core::stdc::Sprintf(pathBuffer, "%s%s", "data\\", szFileName);
        char szFullPath[256];
        xcore::ConvertSlashes(pathBuffer, szFullPath);

        BehaviourParser parser(NULL);
        eastl::intrusive_ptr<TransferableBehaviour> behaviourPtr = parser.Parse(szFullPath);
        if (behaviourPtr.get() != NULL)
            behaviourPtr->Process();
        mBehaviourMap[key] = behaviourPtr.get();
        return behaviourPtr;
    }
    return iter->second;
}

} // namespace BehaviourGraph
