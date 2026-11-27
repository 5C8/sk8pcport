// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::MeshHelper: creation from its Parameters (the used index and vertex buffer slots),
/// the parameters to copy one with, and the arena callbacks that turn its buffer pointers into
/// arena object ids and back. Also defines ShadowDevice::m_shadow.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/device.h"
#include "renderengine/meshhelper.h"
#include "renderengine/vertexbuffer.h"
#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"

namespace renderengine {

ShadowDevice::StateBlockShadow ShadowDevice::m_shadow;

/**
  \brief Count the vertex buffers: the used slots before the first NULL one.
  \return  The number of vertex buffers; there must be at least one (asserted).
*/
// 0x83409540
unsigned int MeshHelper::Parameters::CountVertexBuffers() const
{
    unsigned int numVBs = 0;

    while (vertexBuffers[numVBs] != NULL && numVBs < Device::MaxNumVertexBuffers)
    {
        ++numVBs;
    }

#line 57
    rwASSERTM(numVBs > 0, ("No vertex buffers specified."));
    return numVBs;
}

/**
  \brief Count the index buffers: the used slots before the first NULL one.
  \return  The number of index buffers (0 or 1).
*/
// 0x834095F0
unsigned int MeshHelper::Parameters::CountIndexBuffers() const
{
    unsigned int numIBs = 0;

    while (indexBuffers[numIBs] != NULL && numIBs < Device::MaxNumIndexBuffers)
    {
        ++numIBs;
    }

    return numIBs;
}

/**
  \brief Describe the memory a mesh helper needs: the two counts and one pointer per buffer.
  \param params  The creation parameters.
  \return        The resource descriptor to allocate the mesh helper's resource with.
*/
// 0x8340ADB0
rw::ResourceDescriptor MeshHelper::GetResourceDescriptor(const MeshHelper::Parameters &params)
{
    const unsigned int numBuffers = params.CountIndexBuffers() + params.CountVertexBuffers();

    // The two counts, then one pointer per buffer.
    return rw::ResourceDescriptor((numBuffers + 2) * sizeof(void *), 4);
}

/**
  \brief Make a mesh helper in its resource: the index buffers, then the vertex buffers.
  \param resource  The memory of the mesh helper (see GetResourceDescriptor).
  \param params    The creation parameters.
  \return          The mesh helper (at the start of the resource's main memory).
*/
// 0x8340A928
MeshHelper *MeshHelper::Initialize(const rw::Resource &resource, const MeshHelper::Parameters &params)
{
    MeshHelper *mesh = static_cast<MeshHelper *>(resource.GetMemoryResource());
    unsigned int bufferIndex = 0;

    mesh->m_numIndexBuffers = params.CountIndexBuffers();
    mesh->m_numVertexBuffers = params.CountVertexBuffers();

    for (unsigned int i = 0; i < mesh->m_numIndexBuffers; ++i)
    {
        mesh->m_buffers[bufferIndex++] = params.indexBuffers[i];
    }

    for (unsigned int i = 0; i < mesh->m_numVertexBuffers; ++i)
    {
        mesh->m_buffers[bufferIndex++] = params.vertexBuffers[i];
    }

    return mesh;
}

/**
  \brief Release the mesh helper; nothing to do, it does not own its buffers.
*/
// 0x83409628
void MeshHelper::Release()
{
}

/**
  \brief Arena destruct callback; nothing to do, a mesh helper does not own its buffers.
  \param mesh  The mesh helper.
*/
// 0x83409630
void MeshHelper::Destruct(MeshHelper * /*mesh*/)
{
}

/**
  \brief Read back the parameters the mesh helper could be created with.
  \param params  Receives the index and vertex buffers (the other slots are left as they are).
*/
// 0x83409638
void MeshHelper::GetParameters(MeshHelper::Parameters &params) const
{
    unsigned int bufferIndex = 0;

    for (unsigned int i = 0; i < m_numIndexBuffers; ++i)
    {
        params.SetIndexBuffer(static_cast<IndexBuffer *>(m_buffers[bufferIndex++]), i);
    }

    for (unsigned int i = 0; i < m_numVertexBuffers; ++i)
    {
        params.SetVertexBuffer(static_cast<VertexBuffer *>(m_buffers[bufferIndex++]), i);
    }
}

/**
  \brief Endian-swaps the mesh helper before it is written out; nothing to do on Xbox 360.
*/
// 0x8340AA08
void MeshHelper::EndianSwapUnfix()
{
}

/**
  \brief Endian-swaps the mesh helper after it is read in; nothing to do on Xbox 360.
*/
// 0x8340AA10
void MeshHelper::EndianSwapFixup()
{
}

/**
  \brief Arena unfix callback: replaces the buffer pointers with their arena object ids.
  \param ptr     The mesh helper.
  \param offset  The arena unfix context.
  \return        offset.
*/
// 0x8340AE38
rw::core::arena::SizeAndAlignment *MeshHelper::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    MeshHelper *mesh = static_cast<MeshHelper *>(ptr);
    const unsigned int numBuffers = mesh->m_numVertexBuffers + mesh->m_numIndexBuffers;

    for (unsigned int i = 0; i < numBuffers; ++i)
    {
        offset->iterator->GetArena()->ReplaceObjectWithId(mesh->m_buffers[i]);
    }

    return offset;
}

/**
  \brief Arena refix callback: puts the buffer pointers back in place of their arena object ids.
  \param ptr       The mesh helper.
  \param formal    Unused.
  \param iterator  The arena iterator.
*/
// 0x8340AA18
void MeshHelper::Refix(void *ptr, void * /*formal*/, rw::core::arena::ArenaIterator *iterator)
{
    MeshHelper *mesh = static_cast<MeshHelper *>(ptr);
    const unsigned int numBuffers = mesh->m_numVertexBuffers + mesh->m_numIndexBuffers;

    for (unsigned int i = 0; i < numBuffers; ++i)
    {
        iterator->GetArena()->ReplaceIdWithObject(mesh->m_buffers[i]);
    }
}

/**
  \brief Arena fixup callback: the same as Refix.
  \param ptr       The mesh helper.
  \param iterator  The arena iterator.
  \return          TRUE.
*/
// 0x8340AA68
unsigned int MeshHelper::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    Refix(ptr, iterator->offset, iterator);
    return TRUE;
}

/**
  \brief Registers the arena callbacks used when reading mesh helpers: fixup and destruct.
*/
// 0x8340AA98
void MeshHelper::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_MESHHELPER);

    typeReg->fixupCB = &MeshHelper::Fixup;
    typeReg->destructCB = reinterpret_cast<void (*)(void *)>(&MeshHelper::Destruct);
}

/**
  \brief Registers the arena callbacks used when writing mesh helpers: unfix and refix.
*/
// 0x8340AE90
void MeshHelper::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWGOBJECTTYPE_MESHHELPER);

    typeReg->unfixCB = &MeshHelper::Unfix;
    typeReg->refixCB = &MeshHelper::Refix;
}

} // namespace renderengine
