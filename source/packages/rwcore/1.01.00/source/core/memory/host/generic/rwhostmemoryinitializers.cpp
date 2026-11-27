// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Dynamic memory allocation initializers of the generic host: install (or clear) the platform's
/// debug memory functions as rwMemoryFunctions and rwMemoryAlignedFunctions.

/*************************************************************************************************************
 Includes
 */

/* If you need to include a header for malloc & free then add it into rwdrvmemory.h */

#include "rw/core/memory/memoryfunctions.h"
#include "rw/core/memory/memoryalignedfunctions.h"

#include "rw/core/drvmemory.h"
#include "rw/core/drvmemoryaligned.h"
#include "rw/core/memory/memoryinitializers.h"

/*************************************************************************************************************
 External Functions
 */

namespace rw
{
namespace host
{

/**
  \brief Installs the platform's debug memory functions (RwMallocMemDebug, RwReallocMemDebug,
  RwFreeMemDebug) as rwMemoryFunctions.
*/
// 0x833C0738
#line 115
void
MemoryFunctionsInitialize()
{
    RwMemSetMalloc(RwMallocMemDebug);
    RwMemSetRealloc(RwReallocMemDebug);
    RwMemSetFree(RwFreeMemDebug);
}

/**
  \brief Clears rwMemoryFunctions.
*/
// 0x833C0768
#line 139
void
MemoryFunctionsTerminate()
{
    RwMemSetMalloc(0);
    RwMemSetRealloc(0);
    RwMemSetFree(0);
}

/**
  \brief Installs the platform's debug aligned memory functions (RwMallocAlignedMemDebug,
  RwReallocAlignedMemDebug, RwFreeAlignedMemDebug) as rwMemoryAlignedFunctions.
*/
// 0x833C0788
#line 155
void
MemoryAlignedFunctionsInitialize()
{
    RwMemSetMallocAligned(RwMallocAlignedMemDebug);
    RwMemSetReallocAligned(RwReallocAlignedMemDebug);
    RwMemSetFreeAligned(RwFreeAlignedMemDebug);
}

/**
  \brief Clears rwMemoryAlignedFunctions.
*/
// 0x833C07B8
#line 179
void
MemoryAlignedFunctionsTerminate()
{
    RwMemSetMallocAligned(0);
    RwMemSetReallocAligned(0);
    RwMemSetFreeAligned(0);
}

/**
Returns the initialization status of the memory allocation system
\return true if memory system initialized successfully, false if fallback internal allocators are being used.
*/
// 0x833BAF90
#line 199
bool
MemorySystemInitialized()
{
    return true;
}

} // namespace host

} // namespace rw
