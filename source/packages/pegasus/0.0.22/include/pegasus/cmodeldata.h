// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tCModelData: the collision model of the pegasus asset (bounding volume and collision meshes per bone).

#ifndef PEGASUS_CMODELDATA_H
#define PEGASUS_CMODELDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/raindata.h"
#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace collision {

class Volume;

} // namespace collision
} // namespace rw

namespace pegasus {

struct tSimpleTriMeshData;

/// Pegasus arena object (type 15400970): the collision model of a world object, a bounding volume and a table of collision
/// meshes (m_pMeshTable, m_iNumMeshes), each with the name of the bone it follows.
struct tCModelData
{
    /// The size of a tCModelData to allocate: the number of meshes.
    struct Parameters
    {
        unsigned int m_iNumMeshes;

        Parameters();

        void SetNumMeshes(const unsigned int);

        unsigned int GetNumMeshes() const;
    };

    /// A collision mesh: a collision volume or a simple triangle mesh.
    union tCollisionMesh
    {
        rw::collision::Volume *m_pVolume;
        tSimpleTriMeshData *m_pSimpleTriMesh;
    };

    /// An entry of the mesh table: the mesh and the name of its bone.
    struct tMeshData
    {
        tCModelData::tCollisionMesh m_Mesh;
        tStringPtr m_BoneName;
    };

    tCModelData::tCollisionMesh m_BoundingVolume;
    unsigned int m_iNumMeshes;
    tCModelData::tMeshData *m_pMeshTable;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tCModelData();

    static tCModelData *Initialize(const rw::Resource &resource, const tCModelData::Parameters &Params);

    static tCModelData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tCModelData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

namespace pegasus {

// 0x8375E678
inline unsigned int tCModelData::Parameters::GetNumMeshes() const
{
    return m_iNumMeshes;
}

} // namespace pegasus

#endif // PEGASUS_CMODELDATA_H
