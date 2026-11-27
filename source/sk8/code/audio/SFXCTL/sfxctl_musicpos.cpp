// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL_MusicPos: run-time type info and factory of the music 3D position controller.

#include "sfxctl_musicpos.hpp"

#include <new>

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Audio {

SndBase::TypeInfo SFXCTL_MusicPos::s_TypeInfo = { 0, "SFXCTL_MusicPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_MusicPos::CreateObject };

// 0x8290DC18
SndBase::TypeInfo *SFXCTL_MusicPos::GetTypeInfo() const
{
    return &SFXCTL_MusicPos::s_TypeInfo;
}

// 0x8290DC28
const char *SFXCTL_MusicPos::GetTypeName() const
{
    return SFXCTL_MusicPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a music 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x82924920
SndBase *SFXCTL_MusicPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_MusicPos *controller = new (kMemCategory_Audio, "SFXCTL_MusicPos", EA::Allocator::MEM_PERM) SFXCTL_MusicPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_MusicPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_MusicPos;
    }

    return NULL;
}

} // namespace Audio
} // namespace Sk8
