// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine library entry points: library version and the registration of the arena read (fixup, destruct)
/// and write (unfix, refix) callbacks of the renderengine arena types.

#ifndef RW_GRAPHICS_CORE_TYPES_H
#define RW_GRAPHICS_CORE_TYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace renderengine {

unsigned int GetLibraryVersion();

void RegisterArenaReadCallbacks();

void RegisterArenaWriteCallbacks();

} // namespace renderengine

#endif // RW_GRAPHICS_CORE_TYPES_H
