// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL_3DEmitterPos: run-time type info and factory of the emitter 3D position controller.

#include "sfxctl_emitter.hpp"

#include <new>

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Audio {

SndBase::TypeInfo SFXCTL_3DEmitterPos::s_TypeInfo = { 393216, "SFXCTL_3DEmitterPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_3DEmitterPos::CreateObject };

// 0x8290DC40
SndBase::TypeInfo *SFXCTL_3DEmitterPos::GetTypeInfo() const
{
    return &SFXCTL_3DEmitterPos::s_TypeInfo;
}

// 0x8290DC50
const char *SFXCTL_3DEmitterPos::GetTypeName() const
{
    return SFXCTL_3DEmitterPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a emitter 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x82924B88
SndBase *SFXCTL_3DEmitterPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_3DEmitterPos *controller = new (kMemCategory_Audio, "SFXCTL_3DEmitterPos", EA::Allocator::MEM_PERM) SFXCTL_3DEmitterPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_3DEmitterPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_3DEmitterPos;
    }

    return NULL;
}

} // namespace Audio
} // namespace Sk8
