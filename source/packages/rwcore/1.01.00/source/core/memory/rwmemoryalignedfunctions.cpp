// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Dynamic aligned memory allocation functions: the replaceable hooks behind the RwMallocAligned,
/// RwReallocAligned and RwFreeAligned macros, and the functions that set and get them.

/*************************************************************************************************************
 Includes
 */
#include "rw/core/memory/memoryalignedfunctions.h"
#include "rw/core/memory/memoryinitializers.h"

/*************************************************************************************************************
 Defines
 */

/*************************************************************************************************************
 Enums
 */

/*************************************************************************************************************
 Typedef Enums
 */

/*************************************************************************************************************
 Typedef Structs + Unions
 */

/*************************************************************************************************************
 Typedef Function Pointers
 */

/*************************************************************************************************************
 Structs + Unions
 */

/*************************************************************************************************************
 Global Variables
 */

/**
  \brief Initial functions of rwMemoryAlignedFunctions: the first aligned allocation, reallocation
         or free installs the default functions (rw::host::MemoryAlignedFunctionsInitialize) and is
         then passed on to them. The parameters are those of RwMallocAlignedFunc,
         RwReallocAlignedFunc and RwFreeAlignedFunc.
*/
// 0x833C2820
void *RwMallocMemAlignedStub(unsigned int size, unsigned int alignment, const char *filename, int line)
{
    rw::host::MemoryAlignedFunctionsInitialize();
    return rwMemoryAlignedFunctions.rwMallocAligned(size, alignment, filename, line);
}
// 0x833C2858
void *RwReallocMemAlignedStub(void *mem, unsigned int newSize, unsigned int alignment, const char *filename, int line)
{
    rw::host::MemoryAlignedFunctionsInitialize();
    return rwMemoryAlignedFunctions.rwReallocAligned(mem, newSize, alignment, filename, line);
}
// 0x833C2890
void RwFreeMemAlignedStub(void *mem)
{
    rw::host::MemoryAlignedFunctionsInitialize();
    rwMemoryAlignedFunctions.rwFreeAligned(mem);
}


/**
  \brief The aligned memory functions RenderWare allocates through.

  They start out as the stubs above (a constant initializer, valid before any constructor runs),
  so the first call installs the defaults: in this build the debug allocators
  RwMallocAlignedMemDebug, RwReallocAlignedMemDebug and RwFreeAlignedMemDebug. An application
  replaces them with RwMemSetMallocAligned, RwMemSetReallocAligned and RwMemSetFreeAligned (the
  game's xcore::XAllocator does so when it becomes the default allocator);
  rw::host::MemoryAlignedFunctionsTerminate sets them to NULL.
*/
RwMemoryAlignedFunctions rwMemoryAlignedFunctions = {RwMallocMemAlignedStub, RwReallocMemAlignedStub,
                                                     RwFreeMemAlignedStub};

/*************************************************************************************************************
 Function Prototypes
 */

/*************************************************************************************************************
 Static Functions
 */

/*************************************************************************************************************
 Internal Functions
 */

/*************************************************************************************************************
 External Functions
 */

// The set functions each replace one entry of rwMemoryAlignedFunctions and the get functions read
// one back. The set functions are used together (xcore::XAllocator's SetAsDefaultAllocator and
// UnsetAsDefaultAllocator set all three), since a block must be reallocated and freed by the
// allocator that allocated it.

/**
  \brief Sets the function RwMallocAligned allocates aligned memory with.
  \param mallocAlignedFunc  The new aligned allocation function.
*/
// 0x833BC6F8
void RwMemSetMallocAligned(RwMallocAlignedFunc mallocAlignedFunc)
{
    RwMemSetMallocAlignedMacro(mallocAlignedFunc);
}

/**
  \brief Sets the function RwReallocAligned reallocates aligned memory with.
  \param reallocAlignedFunc  The new aligned reallocation function.
*/
// 0x833BC708
void RwMemSetReallocAligned(RwReallocAlignedFunc reallocAlignedFunc)
{
    RwMemSetReallocAlignedMacro(reallocAlignedFunc);
}

/**
  \brief Sets the function RwFreeAligned frees aligned memory with.
  \param freeAlignedFunc  The new aligned free function.
*/
// 0x833BC718
void RwMemSetFreeAligned(RwFreeAlignedFunc freeAlignedFunc)
{
    RwMemSetFreeAlignedMacro(freeAlignedFunc);
}

/**
  \brief Gets the function RwMallocAligned allocates aligned memory with.
  \return The current aligned allocation function.
*/
// 0x833BC728
RwMallocAlignedFunc RwMemGetMallocAligned(void)
{
    return RwMemGetMallocAlignedMacro();
}

/** \brief Gets the function RwReallocAligned reallocates aligned memory with.
    \return The current aligned reallocation function. */
// 0x833BC738
RwReallocAlignedFunc RwMemGetReallocAligned(void)
{
    return RwMemGetReallocAlignedMacro();
}

/** \brief Gets the function RwFreeAligned frees aligned memory with.
    \return The current aligned free function. */
// 0x833BC748
RwFreeAlignedFunc RwMemGetFreeAligned(void)
{
    return RwMemGetFreeAlignedMacro();
}
