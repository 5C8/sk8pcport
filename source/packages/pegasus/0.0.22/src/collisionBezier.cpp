// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tCollisionBezier: construction, sizes and arena callbacks of a collision Bezier patch (it holds
/// no pointers, so unfixing and fixing up only check the arena).

#include "pegasus/collisionbezier.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs a patch (the data is left as it is).
*/
// 0x83762CF0
#line 24
tCollisionBezier::tCollisionBezier() {}

/**
  \brief Constructs a tCollisionBezier in a resource.
  \param resource  Memory of GetSize(Params) bytes.
  \return          The tCollisionBezier.
*/
// 0x83762CF8
#line 30
tCollisionBezier *tCollisionBezier::Initialize(const rw::Resource &resource, const tCollisionBezier::Parameters &Params)
{
    tCollisionBezier *pCollisionBezier = new (resource.GetMemoryResource()) tCollisionBezier;
    return pCollisionBezier;
}

/**
  \brief Releases nothing: the patch owns no memory.
*/
// 0x8375E7D8
#line 42
void tCollisionBezier::Release() {}

/**
  \brief Releases nothing: the patch owns no memory.
*/
// 0x8375E7E0
#line 50
void tCollisionBezier::Release(tCollisionBezier *pCollisionBezier) {}

/**
  \brief Returns the arena object type of tCollisionBezier.
*/
// 0x8375E7E8
#line 55
RwObjectType tCollisionBezier::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_COLLISIONBEZIERDATA);
}

/**
  \brief Memory of a tCollisionBezier: its size rounded up to the alignment.
*/
// 0x83767010
#line 61
rw::ResourceDescriptor tCollisionBezier::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tCollisionBezier.
*/
// 0x8375E7F8
#line 70
unsigned int tCollisionBezier::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of a tCollisionBezier.
*/
// 0x8375E800
#line 78
unsigned int tCollisionBezier::GetSize(unsigned int numValues)
{
    return sizeof(tCollisionBezier);
}

/**
  \brief Size of a tCollisionBezier (Params has nothing to size).
*/
// 0x8375E808
#line 86
unsigned int tCollisionBezier::GetSize(const tCollisionBezier::Parameters &Params)
{
    return sizeof(tCollisionBezier);
}

/**
  \brief Not supported without Parameters.
  \return NULL.
*/
// 0x8375E810
#line 94
tCollisionBezier *tCollisionBezier::Initialize(const rw::Resource &resource)
{
    return NULL;
}

/**
  \brief Prepares a patch for saving: nothing to convert.
  \return offset.
*/
// 0x83762D00
#line 100
rw::core::arena::SizeAndAlignment *tCollisionBezier::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    // The patch holds no pointers: only the arena is checked.

    rwASSERT(offset->iterator->GetArena());

    return offset;
}

/**
  \brief Restores a patch after saving (as Fixup).
*/
// 0x83767048
#line 121
void tCollisionBezier::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded patch: nothing to convert.
  \return 1 (success).
*/
// 0x83762D78
#line 128
unsigned int tCollisionBezier::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    // The patch holds no pointers: only the arena is checked.


    rwASSERT(iterator->GetArena());

    // (Lines 134-149 of the original produced no code; the assert below passes __LINE__ 150.)
#line 150
    rwASSERT(iterator->GetArena());

    return 1;
}

/**
  \brief Registers the callback that fixes up tCollisionBezier objects when an arena is read (no destructor).
*/
// 0x83762E40
#line 158
void tCollisionBezier::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tCollisionBezier objects when an arena is written.
*/
// 0x83767050
#line 167
void tCollisionBezier::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
