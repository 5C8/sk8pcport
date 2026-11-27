// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Arena callback registration for the renderengine helper object types (the MeshHelper).

#include "renderengine/meshhelper.h"
#include "rw/core/arena/typereg.h"

namespace renderengine {

/**
  \brief Registers the arena callbacks used when reading helper objects: MeshHelper fixup and
  destruct.
*/
// 0x8340AD70
void RegisterHelperArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_MESHHELPER);

    typeReg->fixupCB = &MeshHelper::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&MeshHelper::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing helper objects: MeshHelper unfix and refix.
*/
// 0x8340BBA0
void RegisterHelperArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_MESHHELPER);

    typeReg->unfixCB = &MeshHelper::Unfix;
    typeReg->refixCB = &MeshHelper::Refix;
}

} // namespace renderengine
