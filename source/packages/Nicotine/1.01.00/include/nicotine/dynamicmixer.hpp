// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Nicotine dynamic mixer: the inline constructor of the mixer's creation parameters.

#ifndef NICOTINE_DYNAMICMIXER_HPP
#define NICOTINE_DYNAMICMIXER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "dmixio.hpp"

namespace Nicotine {

/**
  \brief Default creation parameters: no mix states, no allocator, no debug prints.
*/
// 0x828BB828
inline IDynamicMixer::MAP_CREATE_PARAMS::MAP_CREATE_PARAMS()
{
    // Assigned in the body, in this order (the binary stores +4, +8, then +0).
    NumMixStates = 0;
    MixerAllocator = NULL;
    mPrintSelect = DMX_DBG_PRINT_NONE;
}

} // namespace Nicotine

#endif // NICOTINE_DYNAMICMIXER_HPP
