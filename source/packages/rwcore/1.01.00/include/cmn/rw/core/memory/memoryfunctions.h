// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Memory functions interface: the replaceable malloc/realloc/free hooks that RenderWare
/// allocates through.

#ifndef RW_CORE_MEMORY_MEMORYFUNCTIONS_H
#define RW_CORE_MEMORY_MEMORYFUNCTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

/*************************************************************************************************************
 Defines
 */

// Debug build: the allocation functions also take the file and line of the allocation.
#define RwMalloc(S)         rwMemoryFunctions.rwmalloc(S, __FILE__,  __LINE__)
#define RwRealloc(P, S)     rwMemoryFunctions.rwrealloc(P, S, __FILE__, __LINE__)
#define RwFree(P)           rwMemoryFunctions.rwfree(P)

#define RwMemSetMallocMacro(F)  rwMemoryFunctions.rwmalloc = (F)
#define RwMemSetReallocMacro(F) rwMemoryFunctions.rwrealloc = (F)
#define RwMemSetFreeMacro(F)    rwMemoryFunctions.rwfree = (F)

#define RwMemGetMallocMacro()   (rwMemoryFunctions.rwmalloc)
#define RwMemGetReallocMacro()  (rwMemoryFunctions.rwrealloc)
#define RwMemGetFreeMacro()     (rwMemoryFunctions.rwfree)

/**
Per-class overrides of new and delete, including standard and placement versions of each. These are simple
wrappers for RwMalloc and RwFree. The placement delete is required only to satisfy constructors which may
throw exceptions.
*/
#define RWMEMORYFUNCTIONS_NEWANDDELETE()                                \
void *operator new(unsigned int size)                                   \
{                                                                       \
    return RwMalloc(size);                                              \
}                                                                       \
void operator delete(void *memory)                                      \
{                                                                       \
    RwFree(memory);                                                     \
}                                                                       \
void *operator new(unsigned int, void *memory)                          \
{                                                                       \
    return memory;                                                      \
}                                                                       \
void operator delete(void *, void *)                                    \
{                                                                       \
}

/*************************************************************************************************************
 Typedef Structs + Unions
 */
typedef struct RwMemoryFunctions RwMemoryFunctions;

/*************************************************************************************************************
 Typedef Function Pointers
 */
typedef void *(*RwMallocFunc)(unsigned int size,
                              const char *filename, int line);
typedef void *(*RwReallocFunc)(void *mem, unsigned int newSize,
                               const char *filename, int line);
typedef void  (*RwFreeFunc)(void *mem);

/*************************************************************************************************************
 Structs + Unions
 */

/// The memory allocation functions in use, called by the RwMalloc, RwRealloc and RwFree macros.
struct RwMemoryFunctions
{
    RwMallocFunc  rwmalloc;
    RwReallocFunc rwrealloc;
    RwFreeFunc    rwfree;
};

/*************************************************************************************************************
 Global Variables
 */

extern RwMemoryFunctions rwMemoryFunctions;

/*************************************************************************************************************
 External Functions Prototypes
 */
extern void RwMemSetMalloc(RwMallocFunc mallocFunc);
extern void RwMemSetRealloc(RwReallocFunc reallocFunc);
extern void RwMemSetFree(RwFreeFunc freeFunc);

extern RwMallocFunc  RwMemGetMalloc(void);
extern RwReallocFunc RwMemGetRealloc(void);
extern RwFreeFunc    RwMemGetFree(void);

/// Stub for backwards compatibility: constructing one initializes nothing.
class RwMemoryFunctionsAutoInitializer
{
public:

    RwMemoryFunctionsAutoInitializer()
    {
    }
    ~RwMemoryFunctionsAutoInitializer()
    {
    }
};

#endif // RW_CORE_MEMORY_MEMORYFUNCTIONS_H
