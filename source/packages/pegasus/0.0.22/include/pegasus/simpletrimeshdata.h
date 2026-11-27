// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tSimpleTriMeshData: a simple triangle mesh of the pegasus asset.

#ifndef PEGASUS_SIMPLETRIMESHDATA_H
#define PEGASUS_SIMPLETRIMESHDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/fpu/vector3.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

/// Pegasus arena object (type 15400963): a simple triangle mesh as a table of vertex positions, a table of vertex normals
/// and a table of vertex indices.
struct tSimpleTriMeshData
{
    unsigned int m_uiNumVertexPositions;
    unsigned int m_uiNumVertexNormals;
    unsigned int m_uiNumVertexIndices;
    rw::math::fpu::Vector3Template<float> *m_pVertexPositions;
    rw::math::fpu::Vector3Template<float> *m_pVertexNormals;
    unsigned int *m_pVertexIndices;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tSimpleTriMeshData();

    static tSimpleTriMeshData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(unsigned int numVertexPositions, unsigned int numVertexNormals, unsigned int numVertexIndices);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/rollerdescdata.h"

#endif // PEGASUS_SIMPLETRIMESHDATA_H
