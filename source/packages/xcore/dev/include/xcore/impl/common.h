// (c) Electronic Arts. All Rights Reserved.

/// \file
/// What every xcore header builds on: EABase and the RenderWare math library.
///
/// Recreated from the PDB module file lists (the generator did not write it; no type or function of
/// the PDB is placed in it): it is listed by exactly the modules that list xcore/xcore.h, and all of
/// them, and only they among the xcore users, also list rw/math/math.h and EABase/eabase.h, which no
/// other xcore header in the tree includes. Any declarations of its own are unknown.

#ifndef XCORE_IMPL_COMMON_H
#define XCORE_IMPL_COMMON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"
#include "rw/math/math.h"

#endif // XCORE_IMPL_COMMON_H
