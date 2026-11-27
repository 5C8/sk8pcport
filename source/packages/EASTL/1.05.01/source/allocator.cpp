// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL's default allocator instance, and the functions that return and replace it.

#include "EASTL/allocator.h"

///////////////////////////////////////////////////////////////////////////////
// ReadMe
//
// This file implements the default application allocator.
// You can replace this allocator.cpp file with a different one,
// you can define EASTL_USER_DEFINED_ALLOCATOR to ignore this file,
// or you can modify the EASTL config.h file to redefine how allocators work.
///////////////////////////////////////////////////////////////////////////////

#ifndef EASTL_USER_DEFINED_ALLOCATOR // If the user hasn't declared that he has defined an allocator implementation elsewhere...

namespace eastl {

/// gDefaultAllocator
/// Default global allocator instance, named EASTL_ALLOCATOR_DEFAULT_NAME ("EASTL"; the compiler
/// initializes it statically, .data 0x8449EE80).
allocator gDefaultAllocator;

/// gpDefaultAllocator
/// The allocator GetDefaultAllocator returns (.data 0x8449EE70).
allocator *gpDefaultAllocator = &gDefaultAllocator;


/**
  \brief Returns the default allocator.
  \return  The allocator last set by SetDefaultAllocator, by default gDefaultAllocator.
*/
// 0x8371C870
allocator *GetDefaultAllocator()
{
    return gpDefaultAllocator;
}


/**
  \brief Replaces the default allocator.
  \param pAllocator  The new default allocator.
  \return            The previous default allocator.
*/
// 0x8371C880
allocator *SetDefaultAllocator(allocator *pAllocator)
{
    allocator *const pPrevAllocator = gpDefaultAllocator;
    gpDefaultAllocator = pAllocator;
    return pPrevAllocator;
}

} // namespace eastl

#endif // EASTL_USER_DEFINED_ALLOCATOR
