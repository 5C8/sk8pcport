// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Global memory initialization: setup and cleanup of the core memory function vectors
/// (plain and aligned allocation) of the host.

#ifndef RW_CORE_MEMORY_MEMORYINITIALIZERS_H
#define RW_CORE_MEMORY_MEMORYINITIALIZERS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace host {

void MemoryFunctionsInitialize();

void MemoryFunctionsTerminate();

void MemoryAlignedFunctionsInitialize();

void MemoryAlignedFunctionsTerminate();

bool MemorySystemInitialized();

} // namespace host
} // namespace rw

#endif // RW_CORE_MEMORY_MEMORYINITIALIZERS_H
