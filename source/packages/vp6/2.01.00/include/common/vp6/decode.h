// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Public header of the VP6 decoder for its users (rwmovie, the game): the decoder interface and the allocator the
/// vp6 libraries allocate from.
/// The vp6 libraries shipped without debug info, so this header was rebuilt. Only users include it (no vp6 source
/// does, in Skate 2's file lists either), and both of the game's VP6 allocator owners (MoviePlayerAllocator,
/// MovieEncoderAllocator) call vp6::SetAllocator, so this is where its public declaration is placed (UNPROVEN: it may
/// have been in another header of decode.h's chain); the library's own declarations are in source\decode\cmn\allocator.h.

#ifndef VP6_DECODE_H
#define VP6_DECODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/vfw_pb_interface.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace vp6 {

/// Sets the allocator the vp6 libraries allocate from (NULL: malloc and free).
void SetAllocator(EA::Allocator::ICoreAllocator *allocator);

/// The allocator set by SetAllocator.
EA::Allocator::ICoreAllocator *GetAllocator();

} // namespace vp6

#endif // VP6_DECODE_H
