// (c) Electronic Arts. All Rights Reserved.
/// \file
/// PartDefinition: initialization of a part definition in its resource, and the arena callbacks
/// that unfix, refix and fix up its volume pointer.
///
/// The #line directives put the assertions on the lines of the original source (they pass
/// __LINE__).

#include "rw/collision/volume.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/physics/contactgenerator.h"
#include "rw/physics/partdefinition.h"

namespace rw {
namespace physics {

/**
  \brief Initializes a part definition in the given memory: the volume, a default inertia and
         material, no inverse body transform, not static.
  \param resource  Memory of the size and alignment GetResourceDescriptor gives.
  \param volume    The collision volume of the part.
  \return          The part definition.
*/
// 0x8343C3A0
PartDefinition *PartDefinition::Initialize(const rw::Resource &resource, rw::collision::Volume *volume)
{
    PartDefinition *partDef = static_cast<PartDefinition *>(resource.GetMemoryResource());
    partDef->m_volume = volume;
    partDef->m_hasInverseBodyLTM = 0;
    partDef->m_inertia = rw::physics::Inertia();
    partDef->m_material = rw::physics::Material();
    partDef->m_isStaticBody = 0;
    return partDef;
}

/**
  \brief Arena unfix callback: replaces the volume pointer of a part definition with the volume's
         arena id.
  \param ptr     The part definition.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x8343F348
rw::core::arena::SizeAndAlignment *PartDefinition::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 54
    rwASSERT((ptr != NULL) && (offset != NULL));
    PartDefinition *partDef = static_cast<PartDefinition *>(ptr);
    offset->iterator->m_arena->ReplaceObjectWithId(partDef->m_volume);
    return offset;
}

/**
  \brief Arena refix callback: replaces the volume id of an unfixed part definition with the
         volume's address again.
  \param ptr       The part definition.
  \param offset    The refix offset.
  \param iterator  The arena iterator.
*/
// 0x8343F3E8
void PartDefinition::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
#line 77
    rwASSERT((ptr != NULL) && (offset != NULL));
    PartDefinition *partDef = static_cast<PartDefinition *>(ptr);
    iterator->m_arena->ReplaceIdWithObject(partDef->m_volume);
}

/**
  \brief Arena fixup callback: replaces the volume id of a loaded part definition with the
         volume's address.
  \param ptr       The part definition.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x8343F478
unsigned int PartDefinition::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 99
    rwASSERT((ptr != NULL));
    PartDefinition *partDef = static_cast<PartDefinition *>(ptr);
    iterator->m_arena->ReplaceIdWithObject(partDef->m_volume);
    return 1;
}

/**
  \brief Registers the arena callback that fixes up a loaded part definition.
*/
// 0x8343F508
void PartDefinition::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(OBJECTTYPE_PARTDEFINITION)->fixupCB = PartDefinition::Fixup;
}

/**
  \brief Registers the arena callbacks that unfix and refix a part definition written to an
         arena.
*/
// 0x8343F540
void PartDefinition::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(OBJECTTYPE_PARTDEFINITION);
    typeReg->unfixCB = PartDefinition::Unfix;
    typeReg->refixCB = PartDefinition::Refix;
}

} // namespace physics
} // namespace rw
