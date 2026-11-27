// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Dynamic memory allocation functions: the replaceable malloc/realloc/free hooks (rwMemoryFunctions)
/// and their accessors.

/*************************************************************************************************************
 Includes
 */
#include "rw/core/memory/memoryfunctions.h"
#include "rw/core/memory/memoryinitializers.h"

/*************************************************************************************************************
 Global Variables
 */

/**
  \brief The initial allocation function: installs the platform's memory functions, then allocates
  through them.
*/
// 0x833C28C8
#line 47
void *  RwMallocMemStub(unsigned int size, const char *filename, int line)
{
    rw::host::MemoryFunctionsInitialize();
    return rwMemoryFunctions.rwmalloc(size, filename, line);
}

/**
  \brief The initial reallocation function: installs the platform's memory functions, then
  reallocates through them.
*/
// 0x833C2900
#line 53
void *  RwReallocMemStub(void *mem, unsigned int newSize, const char *filename, int line)
{
    rw::host::MemoryFunctionsInitialize();
    return rwMemoryFunctions.rwrealloc(mem, newSize, filename, line);
}

/**
  \brief The initial free function: installs the platform's memory functions, then frees through
  them.
*/
// 0x833C2938
#line 59
void    RwFreeMemStub(void *mem)
{
    rw::host::MemoryFunctionsInitialize();
    rwMemoryFunctions.rwfree(mem);
}

// Starts with the stubs above, so the first allocation, reallocation or free installs the platform's
// memory functions when nothing has set them yet.
RwMemoryFunctions rwMemoryFunctions = {RwMallocMemStub, RwReallocMemStub, RwFreeMemStub};

/*************************************************************************************************************
 External Functions
 */

/**
  \brief Sets the function RwMalloc allocates with.
  \param mallocFunc  The new allocation function.
*/
// 0x833BC758
#line 103
void
RwMemSetMalloc(RwMallocFunc mallocFunc)
{
    RwMemSetMallocMacro(mallocFunc);
}

/**
  \brief Sets the function RwRealloc reallocates with.
  \param reallocFunc  The new reallocation function.
*/
// 0x833BC768
#line 113
void
RwMemSetRealloc(RwReallocFunc reallocFunc)
{
    RwMemSetReallocMacro(reallocFunc);
}

/**
  \brief Sets the function RwFree frees with.
  \param freeFunc  The new free function.
*/
// 0x833BC778
#line 123
void
RwMemSetFree(RwFreeFunc freeFunc)
{
    RwMemSetFreeMacro(freeFunc);
}

/**
  \brief Gets the function RwMalloc allocates with.
  \return The allocation function.
*/
// 0x833BC788
#line 133
RwMallocFunc
RwMemGetMalloc(void)
{
    return RwMemGetMallocMacro();
}

/**
  \brief Gets the function RwRealloc reallocates with.
  \return The reallocation function.
*/
// 0x833BC798
#line 141
RwReallocFunc
RwMemGetRealloc(void)
{
    return RwMemGetReallocMacro();
}

/**
  \brief Gets the function RwFree frees with.
  \return The free function.
*/
// 0x833BC7A8
#line 149
RwFreeFunc
RwMemGetFree(void)
{
    return RwMemGetFreeMacro();
}
