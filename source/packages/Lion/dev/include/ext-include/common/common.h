// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lion common helpers: prefetch.
/// The Lion library shipped without debug information: this header was rebuilt from the binary. The
/// game modules' PDB file lists name ext-include/common/common.h (followed by qwctypes.h and align.h,
/// which the tree lacks and whose contents are unknown); prefetch is placed here as the only Lion inline
/// with no other known home (UNPROVEN).

#ifndef EXT_INCLUDE_COMMON_COMMON_H
#define EXT_INCLUDE_COMMON_COMMON_H

#if defined _MSC_VER
    #pragma once
#endif

/**
  \brief Touches the first byte of a block so the cache line is fetched before it is written.
  \param apData  The block.
*/
// 0x831F2FA0 (emitted in ParticleLocator.obj; map: inline)
inline void prefetch(const void *apData)
{
    volatile char touch;
    touch = *static_cast<const char *>(apData);
    touch;
}

#include "ext-include/common/qwctypes.h"
#include "ext-include/common/align.h"
#include "ext-include/common/endian.h"
#include "ext-include/common/eautils.h"

#endif // EXT_INCLUDE_COMMON_COMMON_H
