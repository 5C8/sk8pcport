// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Inventory type information of the physics resources (volumes, aggregates, assembly definitions, bit tables).

#include "physicsinventory.h"

#include "coreallocator/icoreallocator.h"
#include "util/Inventory.h"

namespace Sk8 {
namespace Physics {

// Each type below takes 32 lines: the asserts sit on the lines the binary passes.

/**
  \brief Volumes are never loaded by name; reaching this asserts.
  \param key  The resource name.
  \return     NULL.
*/
// 0x82D14B98
void *VolumeTypeInfo::LoadResource(const Util::FastString<60> &key)
{
    XCORE_ASSERT(0);
    return NULL;
}

// 0x82D14BE8
void VolumeTypeInfo::UnloadResource(void *resource, const Util::FastString<60> &key)
{
    // The volume's type releases what it owns before the block goes back to the default allocator.
    static_cast<rw::collision::Volume *>(resource)->Release();
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(resource, 0);
}

// 0x82D14C58
void *VolumeTypeInfo::ReloadResource(void *current, const Util::FastString<60> &key)
{
    return current;
}

VolumeTypeInfo gVolumeTypeInfo;

// 0x82D0B7B0
Sk8::IResourceTypeInfo *GetVolumeTypeInfo()
{
    return &gVolumeTypeInfo;
}

/**
  \brief Aggregates are never loaded by name; reaching this asserts.
*/
// 0x82D0B7D8
void *AggregateTypeInfo::LoadResource(const Util::FastString<60> &key)
{
    XCORE_ASSERT(0);
    return NULL;
}

// 0x82D0B828
void AggregateTypeInfo::UnloadResource(void *resource, const Util::FastString<60> &key)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(resource, 0);
}

// 0x82D0B880
void *AggregateTypeInfo::ReloadResource(void *current, const Util::FastString<60> &key)
{
    return current;
}

AggregateTypeInfo gAggregateTypeInfo;

// 0x82D0B908
Sk8::IResourceTypeInfo *GetAggregateTypeInfo()
{
    return &gAggregateTypeInfo;
}

/**
  \brief Assembly definitions are never loaded by name; reaching this asserts.
  \param key  The resource name.
  \return     NULL.
*/
// 0x82D0B930
void *AssemblyDefinitionTypeInfo::LoadResource(const Util::FastString<60> &key)
{
    XCORE_ASSERT(0);
    return NULL;
}

// 0x82D0B980
void AssemblyDefinitionTypeInfo::UnloadResource(void *resource, const Util::FastString<60> &key)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(resource, 0);
}

// 0x82D0B9D8
void *AssemblyDefinitionTypeInfo::ReloadResource(void *current, const Util::FastString<60> &key)
{
    return current;
}

AssemblyDefinitionTypeInfo gAssemblyDefinitionTypeInfo;

// 0x82D0BA60
Sk8::IResourceTypeInfo *GetAssemblyDefinitionTypeInfo()
{
    return &gAssemblyDefinitionTypeInfo;
}

/**
  \brief Bit tables are never loaded by name; reaching this asserts.
  \param key  The resource name.
  \return     NULL.
*/
// 0x82D0BA90
void *BitTableTypeInfo::LoadResource(const Util::FastString<60> &key)
{
    XCORE_ASSERT(0);
    return NULL;
}

// 0x82D0BAE0
void BitTableTypeInfo::UnloadResource(void *resource, const Util::FastString<60> &key)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(resource, 0);
}

// 0x82D0BB38
void *BitTableTypeInfo::ReloadResource(void *current, const Util::FastString<60> &key)
{
    return current;
}

BitTableTypeInfo gBitTableTypeInfo;

// 0x82D0BBC0
Sk8::IResourceTypeInfo *GetBitTableTypeInfo()
{
    return &gBitTableTypeInfo;
}

} // namespace Physics
} // namespace Sk8
