// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The memory hooks of the online code: OnlineInit installs the game's allocation and free
/// functions, OnlineAlloc and OnlineFree forward to them.

#include "netmemory.h"

#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Net {

void *(*gAllocFn)(unsigned int, const char *);
void (*gFreeFn)(void *);

/**
  \brief Installs the functions the online code allocates and frees memory with.
  \param allocFn  Allocates size bytes, tagged with a debug name.
  \param freeFn   Frees memory allocFn returned.
*/
// 0x833B2638
// (#line: body on lines 25-30 as in the original file; the asserts report lines 26 and 27.)
void OnlineInit(void *(*allocFn)(unsigned int, const char *), void (*freeFn)(void *))
#line 25
{
    XCORE_ASSERT(allocFn != NULL);
    XCORE_ASSERT(freeFn != NULL);
    gAllocFn = allocFn;
    gFreeFn = freeFn;
}

/**
  \brief Allocates memory for the online code (OnlineInit must have run).
  \param size       The number of bytes.
  \param debugName  The allocation's debug name.
  \return           The memory, from the installed allocation function.
*/
// 0x833B26A8
// (#line: body on lines 35-38 as in the original file; the assert reports line 36.)
void *OnlineAlloc(unsigned int size, const char *debugName)
#line 35
{
    XCORE_ASSERT(gAllocFn != NULL);
    return gAllocFn(size, debugName);
}

/**
  \brief Frees memory OnlineAlloc returned (OnlineInit must have run).
  \param ptr  The memory.
*/
// 0x833B2700
// (#line: body on lines 43-46 as in the original file; the assert reports line 44.)
void OnlineFree(void *ptr)
#line 43
{
    XCORE_ASSERT(gFreeFn != NULL);
    gFreeFn(ptr);
}

} // namespace Net
} // namespace Sk8
