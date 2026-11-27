// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL_3DCrowdPos: run-time type info and factory of the crowd 3D position controller.

#include "sfxctl_crowd.hpp"

#include <new>

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Audio {

SndBase::TypeInfo SFXCTL_3DCrowdPos::s_TypeInfo = { 458752, "SFXCTL_3DCrowdPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_3DCrowdPos::CreateObject };

// 0x8290DC68
SndBase::TypeInfo *SFXCTL_3DCrowdPos::GetTypeInfo() const
{
    return &SFXCTL_3DCrowdPos::s_TypeInfo;
}

// 0x8290DC78
const char *SFXCTL_3DCrowdPos::GetTypeName() const
{
    return SFXCTL_3DCrowdPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a crowd 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x82924CA0
SndBase *SFXCTL_3DCrowdPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_3DCrowdPos *controller = new (kMemCategory_Audio, "SFXCTL_3DCrowdPos", EA::Allocator::MEM_PERM) SFXCTL_3DCrowdPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_3DCrowdPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_3DCrowdPos;
    }

    return NULL;
}

} // namespace Audio
} // namespace Sk8
