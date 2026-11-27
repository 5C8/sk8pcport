// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Dynamic aligned memory allocation functions: the replaceable malloc/realloc/free hooks for
/// aligned memory that RenderWare allocates through.

#ifndef RW_CORE_MEMORY_MEMORYALIGNEDFUNCTIONS_H
#define RW_CORE_MEMORY_MEMORYALIGNEDFUNCTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

/*************************************************************************************************************
 Defines
 */

// Debug build: the allocation functions also take the file and line of the allocation.
#define RwMallocAligned(S, A)       rwMemoryAlignedFunctions.rwMallocAligned(S, A, __FILE__,  __LINE__)
#define RwReallocAligned(P, S, A)   rwMemoryAlignedFunctions.rwReallocAligned(P, S, A, __FILE__, __LINE__)
#define RwFreeAligned(P)            rwMemoryAlignedFunctions.rwFreeAligned(P)

#define RwMemSetMallocAlignedMacro(F)   rwMemoryAlignedFunctions.rwMallocAligned = (F)
#define RwMemSetReallocAlignedMacro(F)  rwMemoryAlignedFunctions.rwReallocAligned = (F)
#define RwMemSetFreeAlignedMacro(F)     rwMemoryAlignedFunctions.rwFreeAligned = (F)

#define RwMemGetMallocAlignedMacro()    (rwMemoryAlignedFunctions.rwMallocAligned)
#define RwMemGetReallocAlignedMacro()   (rwMemoryAlignedFunctions.rwReallocAligned)
#define RwMemGetFreeAlignedMacro()      (rwMemoryAlignedFunctions.rwFreeAligned)

/*************************************************************************************************************
 Typedef Structs + Unions
 */
typedef struct RwMemoryAlignedFunctions RwMemoryAlignedFunctions;

/*************************************************************************************************************
 Typedef Function Pointers
 */
typedef void *(*RwMallocAlignedFunc)(unsigned int size, unsigned int alignment,
                                     const char *filename, int line);
typedef void *(*RwReallocAlignedFunc)(void *mem, unsigned int newSize, unsigned int alignment,
                                      const char *filename, int line);
typedef void  (*RwFreeAlignedFunc)(void *mem);

/*************************************************************************************************************
 Structs + Unions
 */

/// The aligned memory allocation functions in use, called by the RwMallocAligned,
/// RwReallocAligned and RwFreeAligned macros.
struct RwMemoryAlignedFunctions
{
    RwMallocAlignedFunc  rwMallocAligned;
    RwReallocAlignedFunc rwReallocAligned;
    RwFreeAlignedFunc    rwFreeAligned;
};

/*************************************************************************************************************
 Global Variables
 */

extern RwMemoryAlignedFunctions rwMemoryAlignedFunctions;

/*************************************************************************************************************
 External Functions Prototypes
 */
extern void RwMemSetMallocAligned(RwMallocAlignedFunc mallocAlignedFunc);
extern void RwMemSetReallocAligned(RwReallocAlignedFunc reallocAlignedFunc);
extern void RwMemSetFreeAligned(RwFreeAlignedFunc freeAlignedFunc);

extern RwMallocAlignedFunc  RwMemGetMallocAligned(void);
extern RwReallocAlignedFunc RwMemGetReallocAligned(void);
extern RwFreeAlignedFunc    RwMemGetFreeAligned(void);

// The initial free function of rwMemoryAlignedFunctions (rwmemoryalignedfunctions.cpp): it
// installs the default functions, then frees through them.
void RwFreeMemAlignedStub(void *mem);

// The initial free function of rwMemoryFunctions, declared here by the generator (its
// RenderWare home is rw/core/memory/memoryfunctions.h).
void RwFreeMemStub(void *mem);

/// Stub for backwards compatibility: constructing one initializes nothing.
class RwMemoryAlignedFunctionsAutoInitializer
{
public:

    RwMemoryAlignedFunctionsAutoInitializer()
    {
    }
    ~RwMemoryAlignedFunctionsAutoInitializer()
    {
    }
};

#endif // RW_CORE_MEMORY_MEMORYALIGNEDFUNCTIONS_H
