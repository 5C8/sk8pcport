// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Memory of the data tracking system (DataSystem): the core allocator and the resource allocator it takes its blocks from.

#ifndef DATAMAN_DATATRACKING_UTIL_DATATRACKING_MEMORY_H
#define DATAMAN_DATATRACKING_UTIL_DATATRACKING_MEMORY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace rw {

class IResourceAllocator;

} // namespace rw

namespace DataSystem {

enum eMemoryAllocationType : int;   // dataman/datatracking/databuffer.h

// Sets the core allocator DataSys_Alloc and DataSys_Free use (asserts it is not NULL). Until then it is
// EA::Allocator::ICoreAllocator::GetDefaultAllocator().
void DataSys_SetCoreAllocator(EA::Allocator::ICoreAllocator *core_allocator);

// Sets the resource allocator of the data tracking system (asserts it is not NULL). Until then it is
// rw::ResourceAllocatorRegistry::GetDefaultAllocator().
void DataSys_SetIResourceAllocator(rw::IResourceAllocator *resource_allocator);

// The resource allocator set above; asserts it is not NULL.
rw::IResourceAllocator *DataSys_GetIResourceAllocator();

// Allocates size bytes named name from the core allocator: MEM_TEMP for kMemoryAllocation_Temp, MEM_PERM otherwise.
void *DataSys_Alloc(unsigned int size, const char *name, eMemoryAllocationType allocationType);

// Frees a block DataSys_Alloc returned.
void DataSys_Free(void *block);

} // namespace DataSystem

#endif // DATAMAN_DATATRACKING_UTIL_DATATRACKING_MEMORY_H
