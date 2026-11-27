// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Model copies with their own vertex and index buffers, vertex buffer helpers, vertex format conversion.
#include "renderhelper.h"

#include "renderengine/indexbuffer.h"
#include "renderengine/meshhelper.h"
#include "renderengine/vertexbufferhelper.h"
#include "pegasus/rmeshdata.h"
#include "pegasus/rmodeldata.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

#include <string.h>
#include <xtl.h>

namespace Sk8 {
namespace Render {

/**
  \brief Builds a copy of a model whose meshes have new vertex descriptors, vertex, index and mesh helper
         buffers of the same layout and size as the source's (the buffer contents are not copied; CopyModel
         does that). The bones, bone names and materials stay shared with the source model.
  \param pSrcModel  The model to copy.
  \return           The new model.
*/
// 0x82F14B68
pegasus::tRModelData *CreateModelTemplate(const pegasus::tRModelData *pSrcModel)
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render);

    pegasus::tRModelData::Parameters dstModelParams;
    dstModelParams.SetNumBones(pSrcModel->m_iNumBones);
    dstModelParams.SetNumMeshes(pSrcModel->m_iNumMeshes);
    const unsigned int dstModelSize = pegasus::tRModelData::GetSize(dstModelParams);
    const unsigned int dstModelAlignment = pegasus::tRModelData::GetAlignment(0);
    rw::ResourceDescriptor dstModelResDesc(dstModelSize, dstModelAlignment);
    rw::Resource dstModelResource = allocator.Allocate(dstModelResDesc, NULL);
    pegasus::tRModelData *pDstModel = pegasus::tRModelData::Initialize(dstModelResource, dstModelParams);

    pDstModel->m_BBox = pSrcModel->m_BBox;
    pDstModel->m_iNumBones = pSrcModel->m_iNumBones;
    pDstModel->m_iNumMeshes = pSrcModel->m_iNumMeshes;
    pDstModel->m_iNumTotalBones = pSrcModel->m_iNumTotalBones;
    pDstModel->m_pIBPMatrices = pSrcModel->m_pIBPMatrices;
    pDstModel->m_pBoneNameTable = pSrcModel->m_pBoneNameTable;
    pDstModel->m_pBoneNameList = pSrcModel->m_pBoneNameList;

    for (int meshIndex = 0; meshIndex < pSrcModel->m_iNumMeshes; ++meshIndex)
    {
        // Vertex descriptor: the source's elements (stream, offset, format, type).
        renderengine::VertexDescriptor::Parameters dstVertexDescParams;
        renderengine::VertexDescriptor::Parameters srcVertexDescParams;
        const renderengine::VertexDescriptor *srcVertexDesc = pSrcModel->m_pMeshTable[meshIndex].m_pMesh->m_pVertexDescriptor;
        srcVertexDesc->GetParameters(srcVertexDescParams);
        const int numElements = srcVertexDesc->GetNumElements();

        for (int elementIndex = 0; elementIndex < numElements; ++elementIndex)
        {
            dstVertexDescParams.SetElementStream(elementIndex, srcVertexDescParams.GetElementStream(elementIndex));
            dstVertexDescParams.SetElementOffset(elementIndex, srcVertexDescParams.GetElementOffset(elementIndex));
            dstVertexDescParams.SetElementFormat(elementIndex, srcVertexDescParams.GetElementFormat(elementIndex));
            dstVertexDescParams.SetElementType(elementIndex, srcVertexDescParams.GetElementType(elementIndex));
        }

        rw::ResourceDescriptor dstVertexDescResDesc = renderengine::VertexDescriptor::GetResourceDescriptor(dstVertexDescParams);
        rw::Resource dstVertexDescRes = allocator.Allocate(dstVertexDescResDesc, NULL);
        renderengine::VertexDescriptor *dstVertexDesc = renderengine::VertexDescriptor::Initialize(dstVertexDescRes, dstVertexDescParams);

        // Vertex buffer: as many vertices as the source's, with the same element formats.
        renderengine::MeshHelper::Parameters srcMeshHelperParams;
        pSrcModel->m_pMeshTable[meshIndex].m_pMesh->m_pMeshHelper->GetParameters(srcMeshHelperParams);
        renderengine::VertexBuffer::Parameters vertexBufferParams;
        srcMeshHelperParams.GetVertexBuffer(0)->GetParameters(vertexBufferParams);

        // Binary bug, kept: the vertex count uses the stride of the first mesh, not of this one.
        const unsigned int numVertices =
            vertexBufferParams.GetBufferSize() / pSrcModel->m_pMeshTable[0].m_pMesh->m_pVertexDescriptor->GetStride();
        renderengine::VertexBufferHelper::Parameters dstVBParams;
        dstVBParams.SetNumVertices(numVertices);
        for (int elementIndex = 0; elementIndex < numElements; ++elementIndex)
        {
            dstVBParams.SetElementFormat(elementIndex, dstVertexDescParams.GetElementFormat(elementIndex));
        }

        rw::ResourceDescriptor dstVBResDesc = renderengine::VertexBufferHelper::GetResourceDescriptor(dstVBParams);
        renderengine::VertexBuffer *dstVB =
            renderengine::VertexBufferHelper::Initialize(allocator.Allocate(dstVBResDesc, NULL), dstVBParams);

        // Index buffer: same index count and depth as the source's.
        const renderengine::IndexBuffer *srcIB = srcMeshHelperParams.GetIndexBuffer(0);
        const unsigned int numIndices = srcIB->GetNumIndices();
        renderengine::IndexBuffer::Parameters srcIBParams;
        srcIB->GetParameters(srcIBParams);
        renderengine::IndexBuffer::Parameters dstIBParams;
        dstIBParams.SetDepth(srcIBParams.GetDepth());
        dstIBParams.SetNumIndices(numIndices);

        rw::ResourceDescriptor dstIBResDesc = renderengine::IndexBuffer::GetResourceDescriptor(dstIBParams);
        rw::Resource dstIBResource = allocator.Allocate(dstIBResDesc, NULL);
        renderengine::IndexBuffer *dstIB = renderengine::IndexBuffer::Initialize(dstIBResource, dstIBParams);

        // Mesh helper binding the two buffers.
        renderengine::MeshHelper::Parameters dstMeshHelperParams;
        dstMeshHelperParams.SetVertexBuffer(dstVB, 0);
        dstMeshHelperParams.SetIndexBuffer(dstIB, 0);
        rw::ResourceDescriptor dstMeshHelperResDesc = renderengine::MeshHelper::GetResourceDescriptor(dstMeshHelperParams);
        rw::Resource dstMeshHelperResource = allocator.Allocate(dstMeshHelperResDesc, NULL);
        renderengine::MeshHelper *dstMeshHelper = renderengine::MeshHelper::Initialize(dstMeshHelperResource, dstMeshHelperParams);

        // One indexed triangle list over every index.
        renderengine::DrawIndexedParameters *drawParams = new renderengine::DrawIndexedParameters;
        drawParams->SetPrimitiveType(renderengine::PRIMITIVETYPE_TRIANGLES);
        drawParams->SetBaseVertexIndex(0);
        drawParams->SetStartIndex(0);
        drawParams->SetIndexCount(numIndices);

        // The mesh data itself.
        pegasus::tRMeshData::Parameters dstMeshDataParams;
        dstMeshDataParams.m_bIndexed = 1;
        const unsigned int dstMeshSize = pegasus::tRMeshData::GetSize(dstMeshDataParams);
        const unsigned int dstMeshAlignment = pegasus::tRMeshData::GetAlignment(0);
        rw::ResourceDescriptor dstMeshResDesc(dstMeshSize, dstMeshAlignment);
        rw::Resource dstMeshResource = allocator.Allocate(dstMeshResDesc, NULL);

        pDstModel->m_pMeshTable[meshIndex].m_pMesh = pegasus::tRMeshData::Initialize(dstMeshResource, dstMeshDataParams);
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_pMeshHelper = dstMeshHelper;
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_BBox.m_Min = pSrcModel->m_pMeshTable[meshIndex].m_pMesh->m_BBox.m_Min;
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_BBox.m_Max = pSrcModel->m_pMeshTable[meshIndex].m_pMesh->m_BBox.m_Max;
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_pVertexDescriptor = dstVertexDesc;
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_pVertexBuffer = dstVB;
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_pIndexBuffer = dstIB;
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_DrawParams.m_pDrawIndexedParameters = drawParams;
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_uiNumBoneMats = pSrcModel->m_pMeshTable[meshIndex].m_pMesh->m_uiNumBoneMats;
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_bIsIndexed = 1;
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_pRemapTable = pSrcModel->m_pMeshTable[meshIndex].m_pMesh->m_pRemapTable;
        pDstModel->m_pMeshTable[meshIndex].m_pMaterial = pSrcModel->m_pMeshTable[meshIndex].m_pMaterial;

#line 152
        XCORE_PRINT("Render", "Blendshape element types\n");
    }

    return pDstModel;
}

/**
  \brief Copies a model: a CreateModelTemplate copy with the vertex and index data of the source copied in.
  \param pSrcModel  The model to copy.
  \return           The copy.
*/
// 0x82F156D0
pegasus::tRModelData *CopyModel(pegasus::tRModelData *pSrcModel)
{
    renderengine::MeshHelper::Parameters paramsDstMesh;
    renderengine::MeshHelper::Parameters paramsSrcMesh;

    pegasus::tRModelData *pDstModel = CreateModelTemplate(pSrcModel);

    for (int meshIndex = 0; meshIndex < pSrcModel->m_iNumMeshes; ++meshIndex)
    {
        pDstModel->m_pMeshTable[meshIndex].m_pMesh->m_pMeshHelper->GetParameters(paramsDstMesh);
        pSrcModel->m_pMeshTable[meshIndex].m_pMesh->m_pMeshHelper->GetParameters(paramsSrcMesh);

        // Vertex data.
        renderengine::VertexBuffer *vbDstMesh = const_cast<renderengine::VertexBuffer *>(paramsDstMesh.GetVertexBuffer(0));
        renderengine::VertexBuffer *vbSrcMesh = const_cast<renderengine::VertexBuffer *>(paramsSrcMesh.GetVertexBuffer(0));
#line 178
        XCORE_ASSERT(vbSrcMesh != NULL);

        renderengine::VertexBuffer::Parameters vertexBufferParams;
        vbSrcMesh->GetParameters(vertexBufferParams);

        renderengine::VertexBuffer::BatchIterator dstBatchIterator;
        vbDstMesh->Lock(renderengine::VertexBuffer::LOCK_WRITE, dstBatchIterator, 0, 0);
        void *pvbDstMesh = dstBatchIterator.GetLockedBuffer();

        renderengine::VertexBuffer::BatchIterator srcBatchIterator;
        vbSrcMesh->Lock(renderengine::VertexBuffer::LOCK_READWRITE, srcBatchIterator, 0, 0);
        void *pvbSrcMesh = srcBatchIterator.GetLockedBuffer();

        XCORE_ASSERT(pvbSrcMesh != NULL && pvbDstMesh != NULL);
        memcpy(pvbDstMesh, pvbSrcMesh, vertexBufferParams.GetBufferSize());
        vbDstMesh->Unlock(dstBatchIterator);
        vbSrcMesh->Unlock(srcBatchIterator);

        // Index data (16-bit indices).
        renderengine::IndexBuffer *ibDstMesh = const_cast<renderengine::IndexBuffer *>(paramsDstMesh.GetIndexBuffer(0));
        renderengine::IndexBuffer *ibSrcMesh = const_cast<renderengine::IndexBuffer *>(paramsSrcMesh.GetIndexBuffer(0));
        renderengine::IndexBuffer::Locked lockIBDstMesh;
        renderengine::IndexBuffer::Locked lockIBSrcMesh;

        if (ibDstMesh->Lock(renderengine::IndexBuffer::LOCK_WRITE, lockIBDstMesh)
            && ibSrcMesh->Lock(renderengine::IndexBuffer::LOCK_WRITE, lockIBSrcMesh))
        {
            memcpy(lockIBDstMesh.indices, lockIBSrcMesh.indices, ibSrcMesh->GetNumIndices() * sizeof(unsigned short));
            ibDstMesh->Unlock(lockIBDstMesh);
            ibSrcMesh->Unlock(lockIBSrcMesh);
        }
    }

    return pDstModel;
}

/**
  \brief Creates a static vertex buffer.
  \param uiBufferSize  Its size in bytes.
  \param resource      Receives the resource allocated for it (pass it to DestroyVB).
  \return              The vertex buffer.
*/
// 0x82F15A08
renderengine::VertexBuffer *CreateVB(unsigned int uiBufferSize, rw::Resource &resource)
{
    renderengine::VertexBuffer::Parameters vbParams;
    vbParams.SetType(renderengine::VertexBuffer::TYPE_STATIC);
    vbParams.SetBufferSize(uiBufferSize);

    rw::ResourceDescriptor vbResDesc = renderengine::VertexBuffer::GetResourceDescriptor(vbParams);
    resource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Allocate(vbResDesc, NULL);
    return renderengine::VertexBuffer::Initialize(resource, vbParams);
}

/**
  \brief Releases a vertex buffer CreateVB made and frees its resource.
  \param buffer    The vertex buffer (set to NULL).
  \param resource  Its resource.
*/
// 0x82F05870
void DestroyVB(renderengine::VertexBuffer **buffer, rw::Resource &resource)
{
    (*buffer)->Release();
    *buffer = NULL;
    TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Free(resource);
}

/**
  \brief Converts a renderengine vertex format to the render module's VFormat.
  \param vFormat  The renderengine format.
  \return         The VFormat, VF_UNKNOWN for formats the render module does not use.
*/
// 0x82EE2468
VFormat GetVFormatfromREVormat(renderengine::VertexFormat vFormat)
{
    VFormat format = VF_UNKNOWN;

    switch (vFormat)
    {
    case renderengine::VERTEXFORMAT_FLOAT4:
        format = VF_FLOAT4;
        break;
    case renderengine::VERTEXFORMAT_FLOAT3:
        format = VF_FLOAT3;
        break;
    case renderengine::VERTEXFORMAT_FLOAT16_4:
        format = VF_FLOAT16_4;
        break;
    case renderengine::VERTEXFORMAT_HEND3N:
#if !defined(EA_PLATFORM_XENON)
    // PC: shipped HEND3N data is converted to DEC3N and its descriptor reports VERTEXFORMAT_DEC3N;
    // VF_11_11_10 means "the packed normal format", DEC3N on PC (render/dec3n_pc.h).
    case renderengine::VERTEXFORMAT_DEC3N:
#endif
        format = VF_11_11_10;
        break;
    case renderengine::VERTEXFORMAT_SHORT2:
        format = VF_SHORT2;
        break;
    case renderengine::VERTEXFORMAT_SHORT4N:
        format = VF_SHORT4N;
        break;
    case renderengine::VERTEXFORMAT_UBYTE4:
        format = VF_UBYTE4;
        break;
    }

    return format;
}

} // namespace Render
} // namespace Sk8
