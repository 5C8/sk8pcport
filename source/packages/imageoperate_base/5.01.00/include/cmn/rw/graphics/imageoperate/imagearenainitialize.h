// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Registration of the ImageOperate arena callbacks (call before reading or writing arenas that
/// hold images).

#ifndef RW_GRAPHICS_IMAGEOPERATE_IMAGEARENAINITIALIZE_H
#define RW_GRAPHICS_IMAGEOPERATE_IMAGEARENAINITIALIZE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace graphics {
namespace imageoperate {

bool InitializeArenaReadCallbacks();

bool InitializeArenaWriteCallbacks();

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_IMAGEARENAINITIALIZE_H
