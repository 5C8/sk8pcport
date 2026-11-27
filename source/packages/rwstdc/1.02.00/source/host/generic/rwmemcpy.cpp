// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::stdc::MemCopy for hosts without a hand-written copy loop.
///
/// PC port: generic twin of source/host/xenon/rwmemcpy.cpp (the tree shipped with the Xenon file
/// only). The Xenon version copies word by word to avoid the console CRT's slow memcpy; a desktop
/// C library's memcpy is already the fastest forward copy, so this version defers to it.

#include <string.h>

#include "eabase/eabase.h"
#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"

namespace rw { namespace core { namespace stdc {

void MemCopy(void *destPtr, const void *sourcePtr, unsigned int count)
{
    // The ranges must not overlap (MemMove handles overlap).
    EA_ASSERT((((uint8_t *) (sourcePtr) + count) <= (uint8_t *) (destPtr)) || (((uint8_t *) (destPtr) + count) <= (uint8_t *) (sourcePtr)));

    memcpy(destPtr, sourcePtr, count);
}

} } } // namespace rw::core::stdc
