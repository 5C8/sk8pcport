// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AIPathAlias: the list of AI paths known under one alias.

#include "aipathalias.h"

#include "aipath.h"

namespace Sk8 {
namespace AIPath {

// 0x828271F8
AIPathAlias::AIPathAlias()
{
}

// 0x82827218
AIPathAlias::~AIPathAlias()
{
}

/**
    \brief Adds a path to the alias.
    \param path  The path to add.
*/
// 0x828331C8
void AIPathAlias::AddAIPath(Path *path)
{
    mPaths.push_back(path);
}

/**
    \brief Removes a path from the alias; asserts when the alias does not hold it.
    \param path  The path to remove.
    \return      True when the alias holds no path any more.
*/
// 0x8282EB08
#line 22
bool AIPathAlias::RemoveAIPath(Path *path)
{
    for (eastl::vector<Path *,xcore::eastl_alloc<1> >::iterator it = mPaths.begin(); it < mPaths.end(); ++it)
    {
        if (*it == path)
        {
            mPaths.erase(it);
            return mPaths.size() == 0;
        }
    }

    // The path was not in the alias.
    XCORE_ASSERT_MSG(false, "Could not remove AIPath from alias", path);
    return mPaths.size() == 0;
}

/**
    \brief Tells whether the alias holds a path.
    \param path  The path to look for.
    \return      True when the path is one of the alias's paths.
*/
// 0x82802AF8
bool AIPathAlias::HasAIPath(const Path *path)
{
    for (eastl::vector<Path *,xcore::eastl_alloc<1> >::iterator it = mPaths.begin(); it < mPaths.end(); ++it)
    {
        if (*it == path)
            return true;
    }

    return false;
}

} // namespace AIPath
} // namespace Sk8
