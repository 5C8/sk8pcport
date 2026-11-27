// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRModelData: a render model of the pegasus asset.

#ifndef PEGASUS_RMODELDATA_H
#define PEGASUS_RMODELDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/pegasus.h"
#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix44.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

struct tRMaterial;
struct tRMeshData;

/// Pegasus arena object (type 15400961): a render model, its bounding box, a table of meshes with their materials
/// (m_pMeshTable) and the bones (inverse bind pose matrices m_pIBPMatrices and the bone name table).
struct tRModelData
{
    /// The sizes of a tRModelData to allocate: the number of meshes and bones and the size of the bone name list.
    struct Parameters
    {
        unsigned int m_iNumMeshes;
        unsigned int m_iNumBones;
        unsigned int m_iBoneNameSize;

        Parameters();

        void SetNumMeshes(const unsigned int numMeshes);

        void SetNumBones(const unsigned int numBones);

        void SetBoneNameSize(const unsigned int boneNameSize);

        unsigned int GetNumMeshes() const;

        unsigned int GetNumBones() const;

        unsigned int GetBoneNameSize() const;
    };

    /// An entry of the mesh table: a mesh and its material.
    struct tMeshData
    {
        tRMeshData *m_pMesh;
        tRMaterial *m_pMaterial;
    };

    tAABB m_BBox;
    rw::math::vpu::Matrix44 *m_pIBPMatrices;
    tRModelData::tMeshData *m_pMeshTable;
    unsigned char **m_pBoneNameTable;
    unsigned char *m_pBoneNameList;
    unsigned short m_iNumTotalBones;
    unsigned short m_iNumMeshes;
    unsigned short m_iNumBones;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRModelData();

    static tRModelData *Initialize(const rw::Resource &resource, const tRModelData::Parameters &Params);

    static tRModelData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tRModelData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

namespace pegasus {

// The PDB puts these inline members on lines 16 and 23-28 of the original header (defined in the class body);
// they pass no __LINE__, so the definitions stay out of the class here.

// 0x82EF2960
inline tRModelData::Parameters::Parameters()
    : m_iNumMeshes(0),
      m_iNumBones(0),
      m_iBoneNameSize(0)
{
}

// 0x82EDE1C8
inline void tRModelData::Parameters::SetNumMeshes(const unsigned int numMeshes)
{
    m_iNumMeshes = numMeshes;
}

// 0x82EDE1D8
inline void tRModelData::Parameters::SetNumBones(const unsigned int numBones)
{
    m_iNumBones = numBones;
}

// 0x82EDE1E8
inline void tRModelData::Parameters::SetBoneNameSize(const unsigned int boneNameSize)
{
    m_iBoneNameSize = boneNameSize;
}

// 0x8375E690
inline unsigned int tRModelData::Parameters::GetNumMeshes() const
{
    return m_iNumMeshes;
}

// 0x8375E698
inline unsigned int tRModelData::Parameters::GetNumBones() const
{
    return m_iNumBones;
}

// 0x8375E6A0
inline unsigned int tRModelData::Parameters::GetBoneNameSize() const
{
    return m_iBoneNameSize;
}

} // namespace pegasus

#endif // PEGASUS_RMODELDATA_H
