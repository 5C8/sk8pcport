// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AIPathAlias: one name standing for a list of AI paths.

#ifndef AI_AIPATHS_AIPATHALIAS_H
#define AI_AIPATHS_AIPATHALIAS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/functional.h"
#include "EASTL/vector.h"
#include "scaffold/core/memory/eastl_allocator.h"

namespace Sk8 {
namespace AIPath {

class Path;

/// A set of AI paths known under one alias; GetAIPath gives the first of them.
class AIPathAlias
{
    eastl::vector<Path *,xcore::eastl_alloc<1> > mPaths;

public:
    AIPathAlias();

    ~AIPathAlias();

    const Path *GetAIPath() const;

    Path *GetAIPath()
    {
        XCORE_ASSERT(mPaths.size() > 0);
        return mPaths[0];
    }

    eastl::vector<Path *,xcore::eastl_alloc<1> > *GetAIPaths();

    unsigned int GetNumAIPaths() const
    {
        return mPaths.size();
    }

    void AddAIPath(Path *path);

    bool RemoveAIPath(Path *path);

    bool HasAIPath(const Path *path);
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHALIAS_H
