// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skate's receffects configuration (the game-side receffectsuserinclude.h the receffects headers include):
/// the memory category and resource allocator the render effects package is set up with.
///
/// The header has no code in the binary; the PDB lists it in the include set of every module that includes
/// the receffects state headers (receffects_lib, materialman_lib, receffectresolver, LionREC_lib and 51 game
/// libs), and none of the package modules includes render/renderman.h (no copy of its per-file
/// kbEnablePostFX initializer), so the game's declaration lives here. The members are defined in
/// render/renderman.cpp.

#ifndef RECEFFECTSUSERINCLUDE_H
#define RECEFFECTSUSERINCLUDE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/memory.h"

namespace rw {

class IResourceAllocator;

} // namespace rw

namespace Sk8 {
namespace Render {

/// Memory category and resource allocator the render effects (receffects) package is set up with.
struct RecEffectsUserInit
{
    static xcore::MemCategoryID mMemCategory;
private:
    static rw::IResourceAllocator *mAllocator;

public:
    static rw::IResourceAllocator &GetAllocator();
};

} // namespace Render
} // namespace Sk8

#endif // RECEFFECTSUSERINCLUDE_H
