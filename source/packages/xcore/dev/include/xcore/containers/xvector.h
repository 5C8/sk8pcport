// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xvector header of xcore (dev\include\xcore\containers).
///
/// Recreated (files1): the PDB names it in the file lists of 51 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef XCORE_CONTAINERS_XVECTOR_H
#define XCORE_CONTAINERS_XVECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/vector.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xmap.h"

namespace xcore {

/// eastl::vector that allocates from xcore memory category categoryID (eastl_allocator). Every member of
/// every instance is compiler-generated (moved here from the generator's input_lib.h, game328).
template <typename T, int categoryID, int variant>
class xvector : public eastl::vector<T,eastl_allocator<categoryID,variant> >
{
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XVECTOR_H
