// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL_3DColPos: run-time type info and factory of the collision 3D position controller.

#include "sfxctl_collision.hpp"

#include <new>

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Audio {

SndBase::TypeInfo SFXCTL_3DColPos::s_TypeInfo = { 196608, "SFXCTL_3DColPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_3DColPos::CreateObject };

// 0x8290DBF0
SndBase::TypeInfo *SFXCTL_3DColPos::GetTypeInfo() const
{
    return &SFXCTL_3DColPos::s_TypeInfo;
}

// 0x8290DC00
const char *SFXCTL_3DColPos::GetTypeName() const
{
    return SFXCTL_3DColPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a collision 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x829246B8
SndBase *SFXCTL_3DColPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_3DColPos *controller = new (kMemCategory_Audio, "SFXCTL_3DColPos", EA::Allocator::MEM_PERM) SFXCTL_3DColPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_3DColPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_3DColPos;
    }

    return NULL;
}

} // namespace Audio
} // namespace Sk8
