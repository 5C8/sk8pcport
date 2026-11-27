// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL_3DTrafficCarPos: run-time type info and factory of the traffic car 3D position controller.

#include "sfxctl_3dtrafficcarpos.hpp"

#include <new>

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Audio {

SndBase::TypeInfo SFXCTL_3DTrafficCarPos::s_TypeInfo = { 262160, "SFXCTL_3DTrafficCarPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_3DTrafficCarPos::CreateObject };

// 0x8290DBC8
SndBase::TypeInfo *SFXCTL_3DTrafficCarPos::GetTypeInfo() const
{
    return &SFXCTL_3DTrafficCarPos::s_TypeInfo;
}

// 0x8290DBD8
const char *SFXCTL_3DTrafficCarPos::GetTypeName() const
{
    return SFXCTL_3DTrafficCarPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a traffic car 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x82924450
SndBase *SFXCTL_3DTrafficCarPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_3DTrafficCarPos *controller = new (kMemCategory_Audio, "SFXCTL_3DTrafficCarPos", EA::Allocator::MEM_PERM) SFXCTL_3DTrafficCarPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_3DTrafficCarPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_3DTrafficCarPos;
    }

    return NULL;
}

} // namespace Audio
} // namespace Sk8
