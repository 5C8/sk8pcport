// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LWModel: the shared model data (dimensions, collision assemblies, culling table) of a living world entity.

#ifndef LIVINGWORLD_MODEL_LWMODEL_H
#define LIVINGWORLD_MODEL_LWMODEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/datatypes.h"
#include "util/Inventory.h"
#include "assman/assetid.h"
#include "EASTL/fixed_vector.h"
#include "rw/math/vpu/vector3.h"

namespace rw {
struct BitTable;

namespace physics {
class AssemblyDefinition;
} // namespace physics
} // namespace rw

namespace Sk8 {
namespace LivingWorld {

/// The model of a living world entity, shared by every entity made from one asset (reference counted, kept by the
/// model manager per cAssetID): its dimensions, the low/high LOD world collision and skater collision assembly
/// definitions (built in code or taken from the asset pipeline), per-part collision shifts and a collision culling table.
class LWModel : public Sk8::RefCounter, public MemBase
{
    typedef eastl::fixed_vector<rw::math::vpu::Vector3,4,0,eastl::allocator> tCollisionPartsShiftVector;
public:
    static const Util::FastString<60> kLWModelCullingTable;
protected:
    assman::cAssetID mAssetID;
    rw::math::vpu::Vector3 mDimensions;
    rw::physics::AssemblyDefinition *mpWorldCollisionModelLowLOD;
    rw::physics::AssemblyDefinition *mpWorldCollisionModelHiLOD;
    rw::physics::AssemblyDefinition *mpSkaterCollisionModel;
    eastl::fixed_vector<rw::math::vpu::Vector3,4,0,eastl::allocator> mCollisionPartShiftValues;
    Sk8::Inventory::Ref<rw::BitTable> mCollisionCullingTable;
    bool mIsWorldCollisionModelLowLODFromPipe;
    bool mIsWorldCollisionModelHiLODFromPipe;
    bool mIsSkaterCollisionModelFromPipe;

public:
    LWModel();

    virtual ~LWModel();

    virtual bool Create(assman::cAssetID assetID, unsigned __int64 recipeKey);

    virtual bool Destroy();

    virtual assman::cAssetID GetAssetId() const
    {
        return mAssetID;
    }

    virtual const rw::math::vpu::Vector3 &GetDimensions() const
    {
        return mDimensions;
    }

    virtual const float GetRadius() const;

    virtual bool CreateCollisionCullingTable(const Util::FastString<60> &cullingTableKey, unsigned int numParts);

    virtual bool DestroyCollisionCullingTable();

    virtual rw::BitTable *GetCollisionCullingTable()
    {
        return mCollisionCullingTable.Get();
    }

    virtual rw::physics::AssemblyDefinition *GetWorldCollisionModelLowLOD() const
    {
        return mpWorldCollisionModelLowLOD;
    }

    virtual bool IsWorldCollisionModelLowLODFromPipe() const
    {
        return mIsWorldCollisionModelLowLODFromPipe;
    }

    virtual rw::physics::AssemblyDefinition *GetWorldCollisionModelHiLOD() const
    {
        return mpWorldCollisionModelHiLOD;
    }

    virtual bool IsWorldCollisionModelHiLODFromPipe() const
    {
        return mIsWorldCollisionModelHiLODFromPipe;
    }

    virtual rw::physics::AssemblyDefinition *GetSkaterCollisionModel() const
    {
        return mpSkaterCollisionModel;
    }

    virtual bool IsSkaterCollisionModelFromPipe() const
    {
        return mIsSkaterCollisionModelFromPipe;
    }

    virtual int GetCollisionUpdatePoseBufferIndex(unsigned int partID) const
    {
        return -1;
    }

    virtual void CreateWorldCollisionDefinition();

    virtual void CreateSkaterCollisionDefinition();

    virtual void DestroyWorldCollisionDefinition();

    virtual void DestroySkaterCollisionDefinition();

protected:
    virtual void SetDimensions(const rw::math::vpu::Vector3 &newDimensions)
    {
        mDimensions = newDimensions;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_MODEL_LWMODEL_H
