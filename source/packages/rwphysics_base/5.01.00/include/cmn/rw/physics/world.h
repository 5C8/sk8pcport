// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics world: the assemblies, parts, joints and drives inserted in a simulation, their
/// bounding boxes in an octree, and the overlap pairs and active set computed from them.
///
/// Written as the reference (rwphysics_world 6.01.09 worldv6.h, worldv6data.cpp, worldv6step.cpp)
/// where this version matches. The #line directives give the asserts the line numbers the binary
/// passes (their places in the original header).

#ifndef RW_PHYSICS_WORLD_H
#define RW_PHYSICS_WORLD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "contactgenerator.h"
#include "part.h"
#include "rw/collision/octree.h"
#include "rw/core/bittable/bitarray.h"

namespace rw {
namespace physics {

class Assembly;
class DrivenPair;
class JointedPair;
class PairSet;
class Part;
class RigidBody;
class Simulation;
class WorldWorkspace;
struct WorldParameters;

/**
The world: holds the assemblies (and their parts, joints and drives) inserted for simulation. It keeps
a bounding box per part and per assembly, an octree of the assembly boxes, the overlap, joint and
drive pair sets, and the bit arrays (allocation, dirty, static, freeze flags) used by its update.
*/
class World
{
public:
    float m_lengthScale;
    unsigned int m_maxDepth;
    unsigned int m_needThaw;
    unsigned int m_active;
    float m_persistencePadding;
    WorldWorkspace *m_worldWorkspace;
    Simulation *m_simulation;
    ContactGenerator *m_contactGenerator;
    unsigned int m_maxPart;
    unsigned int m_maxPair;
    unsigned int m_maxAssembly;
    unsigned int m_maxJoint;
    unsigned int m_maxDrive;
    unsigned int m_assemblyCount;
    unsigned int m_partCount;
    unsigned int m_jointCount;
    unsigned int m_driveCount;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *m_partBBox;
    rw::collision::Octree *m_octree;
    Assembly **m_assembly;
    Part **m_part;
    PairSet *m_overlapPairs;
    PairSet *m_jointPairs;
    PairSet *m_drivePairs;
    unsigned int *m_partToAssemblyIndex;
    unsigned int *m_nextIndex;
    rw::BitArray m_assemblyAlloc;
    rw::BitArray m_assemblyHasBBox;
    rw::BitArray m_assemblyDirty;
    rw::BitArray m_alloc;
    rw::BitArray m_hasBBox;
    rw::BitArray m_isStatic;
    rw::BitArray m_dirty;
    rw::BitArray m_needFreeze;
    rw::BitArray m_done;
    rw::BitArray m_seen;
    rw::BitArray m_assemblyFound;
    const rw::BitTable *m_groupCullingTable;

private:
    World();

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const WorldParameters &wp);

    static World *Initialize(const rw::Resource &resource, const WorldParameters &wp);

    unsigned int Release();

    void SetWorkspace(WorldWorkspace *worldWorkspace);

    WorldWorkspace *GetWorkspace() const;

    void InsertAssembly(Assembly &assembly, BodyState bodyState);

    unsigned int ContainsAssembly(const Assembly &assembly) const;

    void RemoveAssembly(Assembly &assembly);

    void SetAssemblyDirty(const Assembly &assembly, unsigned int dirtyFlag);

    void SetPartDirty(const Part &part, unsigned int dirtyFlag);

    void SetAssemblyStatic(const Assembly &assembly, unsigned int staticFlag);

    void SetPartStatic(const Part &part, unsigned int staticFlag);

    /**
    \brief Set the culling table used to prevent collisions between assemblies by their group ids.
    \param bitTable  A table with one entry per pair of group ids, or NULL to disable culling.
    */
    // 0x82D08DB0
    void SetGroupCullingTable(const rw::BitTable *bitTable)
    {
        m_groupCullingTable = bitTable;
    }

    const rw::BitTable *GetGroupCullingTable() const;

    void InsertJoint(JointedPair &joint);

    void RemoveJoint(JointedPair &joint);

    void InsertDrive(DrivenPair &drive);

    void RemoveDrive(DrivenPair &drive);

    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *GetAssemblyBBox(const Assembly &assembly) const;

    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *GetPartBBox(const Part &part) const;

    Assembly *NextAssembly(const Assembly *assembly) const;

    /// Get the octree of the assembly bounding boxes.
    // 0x82D08D48
    rw::collision::Octree &Octree()
    {
        return *m_octree;
    }

    /// Get a temporary bit array with one bit per assembly (used by RecomputeOverlapsForDirty).
    // 0x82D08D58
    rw::BitArray &AssemblyFoundBitArray()
    {
        return m_assemblyFound;
    }

    /**
    \brief Get an assembly by its world index (also its index in the octree).
    \param index  The world index of the assembly.
    \return       The assembly.
    */
    // 0x82D08D68
    Assembly *GetAssembly(unsigned int index) const
    {
        return m_assembly[index];
    }

    // 0x82D08D80
    unsigned int GetAssemblyCount() const
    {
        return m_assemblyCount;
    }

    unsigned int GetMaxAssemblies() const;

    unsigned int GetPartCount() const;

    // 0x82D08BF8
    unsigned int GetMaxPairs() const
    {
        return m_maxPair;
    }

    // 0x82D08D90
    unsigned int GetMaxParts() const
    {
        return m_maxPart;
    }

    unsigned int GetJointCount() const;

    unsigned int GetMaxJoints() const;

    unsigned int GetDriveCount() const;

    unsigned int GetMaxDrives() const;

    unsigned int GetRigidBodyCount() const;

    unsigned int GetMaxRigidBodies() const;

    /**
    \brief Get the assembly that contains a part (the part must belong to an assembly in this world).
    \param part  The part.
    \return      The assembly.
    */
    // 0x82D08DC0
    Assembly *GetAssemblyFromPart(const Part *part) const
    {
#line 940
        rwASSERT(part);
        unsigned int pIndex = part->GetWorldIndex();
        rwASSERTM(pIndex < m_maxPart, ("Part not managed by this world"));
        unsigned int aIndex = m_partToAssemblyIndex[pIndex];
        return m_assembly[aIndex];
    }

    /**
    \brief Get the assembly that contains a rigid body (the body must belong to a part of an assembly
           in this world). The body's tag is the world index of its part.
    \param body  The rigid body.
    \return      The assembly.
    */
    // 0x82D08EE0
    Assembly *GetAssemblyFromBody(const RigidBody *body) const
    {
#line 970
        rwASSERT(body);
        unsigned int pIndex = body->GetTag();
        rwASSERTM(pIndex < m_maxPart, ("Part not managed by this world"));
        unsigned int aIndex = m_partToAssemblyIndex[pIndex];
        return m_assembly[aIndex];
    }

    /**
    \brief Get the part that contains a rigid body (the body must belong to a part of an assembly in
           this world). The body's tag is the world index of its part.
    \param body  The rigid body.
    \return      The part.
    */
    // 0x82D09000
    Part *GetPartFromBody(const RigidBody *body) const
    {
#line 998
        rwASSERT(body);
        unsigned int pIndex = body->GetTag();
        rwASSERTM(pIndex < m_maxPart, ("Part not managed by this world"));
        return m_part[pIndex];
    }

    void SetMaxDepth(unsigned int);

    // 0x82D08DA0
    unsigned int GetMaxDepth() const
    {
        return m_maxDepth;
    }

    void SetPersistencePadding(float);

    float GetPersistencePadding() const;

    void SetLengthScale(float);

    float GetLengthScale() const;

    Simulation &Simulation() const;

    ContactGenerator &ContactGenerator() const;

    void QuerySimulationToSetFlags();

    void RecomputeBBoxesForDirtyParts();

    void RecomputeBBoxesForDirtyAssemblies();

    void RecomputeOverlapsForDirty();

    /**
    \brief Change the octree bounding box: reinitializes the octree and reinserts all the assemblies
           (this can take a long time).
    \param bounds  The new bounding box of the octree.
    */
    // 0x82D13158
    void RecomputeOctree(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bounds)
    {
        // Rebuild the octree (in its own memory)
        m_octree->Release();
        m_octree = rw::collision::Octree::Initialize(rw::Resource(m_octree), m_maxAssembly, bounds);

        // Put all the assemblies into the octree again
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
        rw::BitArray::Iterator it;
        for (it = m_assemblyAlloc.Begin(); it.FindOne(m_assemblyAlloc.End()); ++it)
        {
            unsigned int index = m_assemblyAlloc.GetIndex(it);
            if (ComputeBBoxForAssembly(index, bbox))
            {
                m_octree->Insert(index, bbox);
            }
        }
    }

    void ActiveSetClosure(unsigned int depthLimit, unsigned int pairCountLimit, unsigned int bodyCountLimit);

    void ActivateAndFreezeAsNeeded();

    void WorldUpdate();

    void Step();

    unsigned int BuildPartOverlaps(unsigned int assemblyIndex0, unsigned int assemblyIndex1);

    unsigned int BuildAssemblyOverlaps(unsigned int assemblyIndex, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox);

    unsigned int ComputeBBoxForPart(const Part &part, unsigned int partIndex);

    unsigned int ComputeBBoxForAssembly(unsigned int assemblyIndex, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &assemblyBBox);

    void ComputeBBoxForAssemblyAndUpdateInOctree(unsigned int assemblyIndex);

    void RemoveAssemblyOverlapsAndJoints(unsigned int assemblyIndex);

    void ChangePartStatic(unsigned int partIndex, unsigned int staticFlag);

    /**
    \brief Prepend a part to a list linked through m_nextIndex (a part can be on one such list).
    \param list       The first part index of the list.
    \param partIndex  The part to add.
    */
    // 0x82D08C08
    void AddToList(unsigned int &list, unsigned int partIndex)
    {
        m_nextIndex[partIndex] = list;
        list = partIndex;
    }

    /**
    \brief Get the world index of a part, checking that it belongs to this world.
    \param part  A part in this world.
    \return      The index of the part in the world.
    */
    // 0x82D08C28
    unsigned int GetPartIndex(const Part &part) const
    {
        unsigned int partIndex = part.GetWorldIndex();
#line 504
        rwASSERTM(partIndex < m_maxPart, ("part world index is not valid."));
        rwASSERTM(m_alloc[partIndex], ("part is not in world."));
        return partIndex;
    }
};

/// Creation parameters of a World: its extent and length scale, the maximum numbers of assemblies,
/// parts, pairs, rigid bodies, joints, contacts and drives, the collision query stack and result
/// sizes, and the contact caching mode. World::GetResourceDescriptor and World::Initialize size the
/// world's memory from them.
///
/// The PDB lists a default constructor closure for this struct, so the original constructor
/// declaration gave all six parameters default arguments; their values are not in the binary
/// (the game passes every argument).
struct WorldParameters
{
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> extent;
    float lengthScale;
    unsigned int maxAssembly;
    unsigned int maxPart;
    unsigned int maxPair;
    unsigned int maxRigidBody;
    unsigned int maxJoint;
    unsigned int maxContact;
    unsigned int maxDrive;
    unsigned int maxQueryStackDepth;
    unsigned int maxQueryResults;
    ContactGenerator::CachingMode contactCachingMode;

    WorldParameters(unsigned int max_assembly, unsigned int max_part, unsigned int max_pair, unsigned int max_contact, unsigned int max_joint, float len_scale);
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_WORLD_H
