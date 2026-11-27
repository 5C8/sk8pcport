// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Out-of-line members of the living world's shared data types (MemBase, tExecutionTarget).
#include "datatypes.h"

#include "livingworld/entity/ilivingentity.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace LivingWorld {

/**
  \brief Sets up the shared living world allocator the first time a MemBase is constructed.
*/
// 0x82ADFDA8
MemBase::MemBase()
{
    if (MemBase::sAllocator == NULL)
    {
        MemBase::sAllocator = &SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get()
                                   .GetCoreAllocator(kMemCategory_LivingWorld);
    }
}

/**
  \brief Orders execution targets by their distance to the player, nearest first.
  \param rhs  The target to compare with.
  \return     True when this target's entity is nearer the player than rhs's.
*/
// 0x82AD5188
bool tExecutionTarget::operator<(const tExecutionTarget &rhs) const
{
    return pEntity->GetPreCalculatedPlayerDistances().mMagnitude[0] <
           rhs.pEntity->GetPreCalculatedPlayerDistances().mMagnitude[0];
}

} // namespace LivingWorld
} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (livingworld_lib.cpp).
namespace Sk8 {
namespace LivingWorld {

/// The allocator behind every MemBase-derived living world object (its class operators new and
/// delete, Alloc and Free); set by the MemBase constructor (.data 0x84526EA4, zero until then).
EA::Allocator::ICoreAllocator *MemBase::sAllocator;

/// Scratch point and normal lists of 3072 vectors each (.data 0x84532C50 and 0x8453EC50, zero); no
/// code in the binary references them.
rw::math::vpu::Vector3 gPointListScratch[3072];
rw::math::vpu::Vector3 gNormalListScratch[3072];

} // namespace LivingWorld
} // namespace Sk8
