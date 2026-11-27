// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Inventory type information of the physics resources (collision volumes and aggregates, assembly
/// definitions, bit tables) and the GetResourceTypeInfo specializations that select them.

#ifndef PHYSICS_PHYSICSINVENTORY_H
#define PHYSICS_PHYSICSINVENTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/collision/volume.h"
#include "scaffold/util/FastString.h"
#include "util/Inventory.h"

namespace rw {
struct BitTable;

namespace physics {
class AssemblyDefinition;
} // namespace physics
} // namespace rw

namespace Sk8 {
namespace Physics {

/// Type information of the inventory's rw::collision::Aggregate resources (the four classes below:
/// one per resource type; the instances are gAggregateTypeInfo etc., returned by Get...TypeInfo).
class AggregateTypeInfo : public Sk8::IResourceTypeInfo
{
public:
    virtual void *LoadResource(const Util::FastString<60> &key);

    virtual void UnloadResource(void *resource, const Util::FastString<60> &key);

    virtual void *ReloadResource(void *current, const Util::FastString<60> &key);
};

/// Type information of the inventory's rw::physics::AssemblyDefinition resources.
class AssemblyDefinitionTypeInfo : public Sk8::IResourceTypeInfo
{
public:
    virtual void *LoadResource(const Util::FastString<60> &key);

    virtual void UnloadResource(void *resource, const Util::FastString<60> &key);

    virtual void *ReloadResource(void *current, const Util::FastString<60> &key);
};

/// Type information of the inventory's rw::BitTable resources.
class BitTableTypeInfo : public Sk8::IResourceTypeInfo
{
public:
    virtual void *LoadResource(const Util::FastString<60> &key);

    virtual void UnloadResource(void *resource, const Util::FastString<60> &key);

    virtual void *ReloadResource(void *current, const Util::FastString<60> &key);
};

/// Type information of the inventory's rw::collision::Volume resources.
class VolumeTypeInfo : public Sk8::IResourceTypeInfo
{
public:
    virtual void *LoadResource(const Util::FastString<60> &key);

    virtual void UnloadResource(void *resource, const Util::FastString<60> &key);

    virtual void *ReloadResource(void *current, const Util::FastString<60> &key);
};

Sk8::IResourceTypeInfo *GetVolumeTypeInfo();

Sk8::IResourceTypeInfo *GetAggregateTypeInfo();

Sk8::IResourceTypeInfo *GetAssemblyDefinitionTypeInfo();

Sk8::IResourceTypeInfo *GetBitTableTypeInfo();

extern VolumeTypeInfo gVolumeTypeInfo;
extern AggregateTypeInfo gAggregateTypeInfo;
extern AssemblyDefinitionTypeInfo gAssemblyDefinitionTypeInfo;
extern BitTableTypeInfo gBitTableTypeInfo;

} // namespace Physics

// 0x829E6F18
template <>
inline IResourceTypeInfo *GetResourceTypeInfo<rw::collision::Volume>(const rw::collision::Volume *)
{
    return Physics::GetVolumeTypeInfo();
}

// 0x829E6F20
template <>
inline IResourceTypeInfo *GetResourceTypeInfo<rw::collision::Aggregate>(const rw::collision::Aggregate *)
{
    return Physics::GetAggregateTypeInfo();
}

// 0x82A5F0E8
template <>
inline IResourceTypeInfo *GetResourceTypeInfo<rw::physics::AssemblyDefinition>(const rw::physics::AssemblyDefinition *)
{
    return Physics::GetAssemblyDefinitionTypeInfo();
}

// 0x82A5F0F0
template <>
inline IResourceTypeInfo *GetResourceTypeInfo<rw::BitTable>(const rw::BitTable *)
{
    return Physics::GetBitTableTypeInfo();
}

} // namespace Sk8

#endif // PHYSICS_PHYSICSINVENTORY_H
