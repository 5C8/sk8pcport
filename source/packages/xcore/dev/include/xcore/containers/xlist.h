// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xlist header of xcore (dev\include\xcore\containers).
///
/// Recreated (files1): the PDB names it in the file lists of 16 modules (ai_lib.obj, camera_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef XCORE_CONTAINERS_XLIST_H
#define XCORE_CONTAINERS_XLIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commandtypes.h"
#include "util/menu/menuitem/vector.h"
#include "EASTL/list.h"
#include "xcore/containers/xcontainer_common.h"

namespace xcore {

/// eastl::list that allocates from xcore memory category categoryID (eastl_allocator).
template <typename T, int categoryID, int variant>
class xlist : public eastl::list<T,eastl_allocator<categoryID,variant> >
{
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XLIST_H
