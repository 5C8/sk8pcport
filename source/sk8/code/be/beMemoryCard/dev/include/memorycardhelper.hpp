// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Memory card helpers: synchronous file loads into back-end memory and the game's memory card
/// allocation hooks.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_MEMORYCARDHELPER_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_MEMORYCARDHELPER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "coreallocator/icoreallocator_interface.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"

/// Delete, delete[] or Sk8::UserMemcardFree a pointer when set, then clear it (the memory card code
/// does each on one line; the macro names are reconstructions).
#define MEMCARD_SAFE_DELETE(p) if ((p) != NULL) delete (p); (p) = NULL
#define MEMCARD_SAFE_DELETE_ARRAY(p) if ((p) != NULL) delete[] (p); (p) = NULL
#define MEMCARD_SAFE_FREE(p) if ((p) != NULL) Sk8::UserMemcardFree(p); (p) = NULL

namespace xcore {

class Allocator;

} // namespace xcore

namespace EA {
namespace Memcard {

/// Loads whole files (memory card icons and the like) synchronously into back-end memory.
class MemcardFileIO
{
public:
    /**
      \brief Loads a file synchronously into a 16-byte aligned buffer from the back-end allocator.
      \param filename  File to load.
      \param size      Size to load; the loader updates the local copy with the size it read.
      \return          The loaded data.
    */
    // 0x838F1368
    static void *FileLoad(const char *filename, unsigned int size)
    {
        return SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad(
            filename, &size, EA::Allocator::MEM_PERM, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE));
    }
};

/// ICoreAllocator the memory card library allocates through: forwards to the default allocator of the
/// "Memcard" memory category (mpDefaultAllocator, taken from xcore::XAllocator when constructed).
class MemcardAllocator : public EA::Allocator::ICoreAllocator
{
    xcore::Allocator *mpDefaultAllocator;

public:
    virtual void *Alloc(unsigned int size, const char *debug_name, unsigned int flags);

    virtual void *Alloc(unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset);

    virtual void Free(void *block, unsigned int size);

    virtual unsigned int GetBlockSize(void *ptr);

    MemcardAllocator();

    virtual ~MemcardAllocator();
};

} // namespace Memcard
} // namespace EA

namespace Sk8 {

void *UserMemcardAlloc(unsigned int size, const char *debug_name);

void UserMemcardFree(void *ptr);

} // namespace Sk8

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_MEMORYCARDHELPER_HPP
