// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xfixed vector header of xcore (dev\include\xcore\containers).
///
/// Recreated (files1): the PDB names it in the file lists of 52 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef XCORE_CONTAINERS_XFIXED_VECTOR_H
#define XCORE_CONTAINERS_XFIXED_VECTOR_H

#if defined _MSC_VER
    #pragma once
#endif
#include "EASTL/fixed_vector.h"
#include "xcore/containers/xcontainer_common.h"

namespace xcore {

/// eastl::fixed_vector with room for nodeCount elements inside the object; when bEnableOverflow is
/// nonzero it grows past them with memory from xcore memory category categoryID (eastl_allocator).
template <typename T, int nodeCount, int categoryID, int variant, int bEnableOverflow>
class xfixed_vector : public eastl::fixed_vector<T,nodeCount,bEnableOverflow,eastl_allocator<categoryID,variant> >
{
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XFIXED_VECTOR_H
