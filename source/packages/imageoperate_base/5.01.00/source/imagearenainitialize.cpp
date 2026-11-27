// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Registration of the ImageOperate arena callbacks: the image type's fixup callback (reading
/// arenas) and its unfix and refix callbacks (writing arenas).

#include "rw/core/arena/typereg.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/imagearenainitialize.h"

namespace rw {
namespace graphics {
namespace imageoperate {

// The functions sit on their lines of the original source (the PDB's), as the rest of the
// package does.











/**
  \brief Registers the arena callbacks needed to read ImageOperate objects from an arena: the
         fixup callback of the image type (RWGOBJECTTYPE_IMAGE).
  \return Always true.
*/
// 0x8345D230
bool InitializeArenaReadCallbacks()
{
    // Image::RegisterArenaReadCallbacks is defined earlier in the bulk-build unit and inlined
    // here: the binary stores Image::Fixup into the type's fixupCB without a call.
    Image::RegisterArenaReadCallbacks();

    return true;
}




/**
  \brief Registers the arena callbacks needed to write ImageOperate objects to an arena: the
         unfix and refix callbacks of the image type (RWGOBJECTTYPE_IMAGE).
  \return Always true.
*/
// 0x8346FAC8
bool InitializeArenaWriteCallbacks()
{
    // Inlined like the read callbacks: the binary stores Image::Unfix and Image::Refix
    // directly.
    Image::RegisterArenaWriteCallbacks();

    return true;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
