// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tLionData: arena callbacks of the (empty) Lion particle data placeholder.

#include "pegasus/liondata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {
/**
  \brief Registers the callbacks that unfix and refix tLionData objects when an arena is written.
*/
// 0x83769690
#line 8
void tLionData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *pTypeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    pTypeReg->refixCB = Refix;
    pTypeReg->unfixCB = Unfix;
}

/**
  \brief Registers the callback that fixes up tLionData objects when an arena is read (no destructor).
*/
// 0x83765918
#line 17
void tLionData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *pTypeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    pTypeReg->fixupCB = Fixup;
    pTypeReg->destructCB = NULL;
}

/**
  \brief Returns the arena object type of tLionData.
*/
// 0x8375F3B0
#line 27
RwObjectType tLionData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_LIONDATA);
}

/**
  \brief Nothing to unfix.
  \return pOffset.
*/
// 0x8375F3C0
#line 33
rw::core::arena::SizeAndAlignment *tLionData::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    return pOffset;
}

/**
  \brief Nothing to refix.
*/
// 0x83765958
#line 48
void tLionData::Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator) {}

/**
  \brief Nothing to fix up.
  \return 1 (success).
*/
// 0x8375F3C8
#line 57
unsigned int tLionData::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    return 1;
}

} // namespace pegasus
