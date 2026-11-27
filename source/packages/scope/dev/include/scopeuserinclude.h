// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skate's scope configuration (the game-side scopeuserinclude.h the scope headers include): the memory
/// category the scope package allocates from.
///
/// The header has no code in the binary; the PDB lists it in the include set of every module that includes
/// the scope headers (scope_lib, materialman_lib, receffectresolver, LionREC_lib and 41 game libs), and
/// none of the package modules includes render/renderman.h (no copy of its per-file kbEnablePostFX
/// initializer), so the game's declaration lives here. The member is defined in render/renderman.cpp.

#ifndef SCOPEUSERINCLUDE_H
#define SCOPEUSERINCLUDE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Render {

/// Memory category the scope package (Scope::cScope, parameter blocks, effect and material scopes) allocates from.
struct ScopeUserInit
{
    static xcore::MemCategoryID mMemCategory;
};

} // namespace Render
} // namespace Sk8

#endif // SCOPEUSERINCLUDE_H
