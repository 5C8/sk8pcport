// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The xcore umbrella header: includes the whole xcore runtime interface (asserts, memory and the
/// xcore allocator, file loading, threads, printing and the small utility types).
///
/// Recreated from the PDB module file lists (the generator did not write it): every module built
/// without the game's precompiled header that lists this header also lists exactly these xcore/impl
/// headers (26 modules: the Localizer units, xcore_lib, asset_lib, the ICE units, scaffold_lib,
/// receffects ...).

#ifndef XCORE_XCORE_H
#define XCORE_XCORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"
#include "xcore/impl/bigfile.h"
#include "xcore/impl/cacheharddrive.h"
#include "xcore/impl/colour.h"
#include "xcore/impl/common.h"
#include "xcore/impl/compress.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/imemlog.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"
#include "xcore/impl/rect.h"
#include "xcore/impl/thread.h"
#include "xcore/impl/util.h"
#include "xcore/impl/xallocator.h"
#include "xcore/impl/xvectorallocator.h"

#endif // XCORE_XCORE_H
