// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Recipe helper functions: copies of a tInstance whose materials (or everything but the blend
/// targets) a recipe can change without touching the shared source, and their destruction.
#include "recipehelperfunctions.h"

#include "recipes/characterschema.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xvector.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#include "EASTL/hash_map.h"
#include "pegasus/cmodeldata.h"
#include "pegasus/instancedata.h"
#include "pegasus/rmaterialdata.h"
#include "pegasus/rmeshdata.h"
#include "pegasus/rmodeldata.h"
#include "renderengine/indexbuffer.h"
#include "renderengine/meshhelper.h"
#include "renderengine/vertexbuffer.h"
#include "renderengine/vertexdescriptor.h"
#include "rw/collision/volume.h"
#include "rw/core/resource/resourceallocator.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

#include <string.h>
#include <xtl.h>

namespace Schema {

/**
  \brief Copies a tInstance with its own render model, mesh table and materials (channels
         included), so the copy's materials can be rebound; meshes and buffers stay shared.
  \param pInstanceSrc  The tInstance to copy.
  \return              The copy (free it with DestroyCloneTInstanceMaterial).
*/
// 0x82EBFB98
#line 7
pegasus::tInstance *CloneTInstanceMaterial(pegasus::tInstance *pInstanceSrc)
{

    pegasus::tInstance *pInstanceClone = static_cast<pegasus::tInstance *>(operator new(sizeof(pegasus::tInstance), kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM));
    memcpy(pInstanceClone, pInstanceSrc, sizeof(pegasus::tInstance));

    const pegasus::tRModelData *pRModelSrc = pInstanceSrc->m_pRModel;

    pegasus::tRModelData *pRModelClone = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tRModelData;
    memcpy(pRModelClone, pRModelSrc, sizeof(pegasus::tRModelData));

    pInstanceClone->m_pRModel = pRModelClone;

    const unsigned short numMeshes = pRModelSrc->m_iNumMeshes;
    pegasus::tRModelData::tMeshData *pMeshTable = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tRModelData::tMeshData[numMeshes];
    memcpy(pMeshTable, pRModelSrc->m_pMeshTable, sizeof(pegasus::tRModelData::tMeshData) * numMeshes);
    pInstanceClone->m_pRModel->m_pMeshTable = pMeshTable;


    for (unsigned short meshIndex = 0; meshIndex < pRModelSrc->m_iNumMeshes; ++meshIndex)
    {
        const pegasus::tRMaterial *pMaterialSrc = pRModelSrc->m_pMeshTable[meshIndex].m_pMaterial;
        pegasus::tRMaterial *pMaterialClone = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tRMaterial;
        *pMaterialClone = *pMaterialSrc;


        const unsigned int numChannels = pMaterialSrc->m_uiNumChannels;
        pegasus::tRMaterial::tChannel *pChannels = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tRMaterial::tChannel[numChannels];
        memcpy(pChannels, pMaterialSrc->m_pChannels, sizeof(pegasus::tRMaterial::tChannel) * numChannels);

        pMaterialClone->m_pChannels = pChannels;

        pInstanceClone->m_pRModel->m_pMeshTable[meshIndex].m_pMaterial = pMaterialClone;
    }

    return pInstanceClone;
}

/**
  \brief Frees a copy made by CloneTInstanceMaterial.
  \param pInstanceSrc  The copy.
*/
// 0x82EB6790
#line 45
void DestroyCloneTInstanceMaterial(pegasus::tInstance *pInstanceSrc)
{
    pegasus::tRModelData *pRModel = pInstanceSrc->m_pRModel;


    for (unsigned short meshIndex = 0; meshIndex < pRModel->m_iNumMeshes; ++meshIndex)
    {
        pegasus::tRMaterial *pMaterial = pRModel->m_pMeshTable[meshIndex].m_pMaterial;
        // Binary bug, kept: the channel array (and the mesh table below) came from new[] but is freed
        // with scalar delete.
        delete pMaterial->m_pChannels;


        delete pMaterial;
    }


    delete pRModel->m_pMeshTable;


    delete pRModel;


    delete pInstanceSrc;

}

} // namespace Schema

/**
  \brief Copies a C string ("tInstanceClone" allocation in the CharCAC memory category).
  \param src  The string (may be NULL).
  \return     The copy, NULL for a NULL string.
*/
// 0x82EB6828
#line 74
void *CloneString(void *src)
{
    void *clone = src;
    if (src != NULL)
    {

        unsigned int length = rw::core::stdc::StringLength(static_cast<const char *>(src));

        char *dst = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) char[length + 1];
        rw::core::stdc::StringCopy(dst, static_cast<const char *>(src));

        clone = dst;
    }
    return clone;
}

/**
  \brief Frees a string copied by CloneString.
  \param src  The copy.
*/
// 0x82EB68B0
#line 90
void DestroyCloneString(void *src)
{
    delete[] static_cast<char *>(src);
}

/**
  \brief Copies a collision volume; an aggregate volume (which owns more data) is refused.
  \param src  The volume (may be NULL).
  \return     The copy, or NULL.
*/
// 0x82EBA870
#line 97
rw::collision::Volume *CloneRWCollisionVolume(rw::collision::Volume *src)
{
    if (src == NULL)
    {
        return NULL;
    }

    if (src->GetType() == rw::collision::VOLUMETYPEAGGREGATE)
    {

        XCORE_SPAM("---- ERROR ----- tInstance collision volume is aggregate");
        return NULL;
    }

    rw::collision::Volume *dst = static_cast<rw::collision::Volume *>(operator new(sizeof(rw::collision::Volume), kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM));
    memcpy(dst, src, sizeof(rw::collision::Volume));
    return dst;
}

/**
  \brief Frees a volume copied by CloneRWCollisionVolume.
  \param src  The copy.
*/
// 0x82EB68B8
#line 117
void DestroyCloneRWCollisionVolume(rw::collision::Volume *src)
{
    delete src;
}

namespace Schema {

/// Source vertex buffer -> its copy (meshes that share a vertex buffer share the copy).
typedef eastl::hash_map<renderengine::VertexBuffer *, renderengine::VertexBuffer *> VertexBufferMap;

/**
  \brief Deep copy of a tInstance without its blend targets: render model, per-mesh vertex
         descriptor, index buffer (filled from the source mesh helper's), vertex buffer (copied
         once per source buffer), mesh helper, draw parameters and remap table, materials with
         their channel names, bone names, collision model and the instance's strings. The render
         resources are allocated in *p_instanceCloneResources, one entry per mesh.
  \param pInstanceSrc              The tInstance to copy.
  \param p_instanceCloneResources  Receives the resources of the copy (must hold NULL).
  \return                          The copy (free it with DestroyCloneTInstanceEverythingButBlendTargets).
*/
// 0x82EC4C20
#line 122
pegasus::tInstance *CloneTInstanceEverythingButBlendTargets(pegasus::tInstance *pInstanceSrc, tInstanceCloneResources **p_instanceCloneResources)
{



    VertexBufferMap dupVertexBufferMap;
    dupVertexBufferMap.clear();




















    rw::IResourceAllocator &resourceAllocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetResourceAllocator(kMemCategory_CharCAC);

    pegasus::tInstance *pInstanceClone = static_cast<pegasus::tInstance *>(operator new(sizeof(pegasus::tInstance), kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM));
    memcpy(pInstanceClone, pInstanceSrc, sizeof(pegasus::tInstance));





    if (pInstanceSrc->m_pRModel != NULL)
    {
        XCORE_ASSERT((*p_instanceCloneResources) == 0);
        *p_instanceCloneResources = new (kMemCategory_CharCAC, "tInstanceCloneResources", EA::Allocator::MEM_PERM) tInstanceCloneResources[pInstanceSrc->m_pRModel->m_iNumMeshes];


        pegasus::tRModelData *pRModelDataSrc = pInstanceSrc->m_pRModel;
        pegasus::tRModelData *pRModelClone = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tRModelData;
        memcpy(pRModelClone, pRModelDataSrc, sizeof(pegasus::tRModelData));
        pInstanceClone->m_pRModel = pRModelClone;




        pRModelClone->m_pIBPMatrices = new rw::math::vpu::Matrix44[pRModelDataSrc->m_iNumBones];
        memcpy(pRModelClone->m_pIBPMatrices, pRModelDataSrc->m_pIBPMatrices, sizeof(rw::math::vpu::Matrix44) * pRModelDataSrc->m_iNumBones);




        const unsigned short numMeshes = pRModelDataSrc->m_iNumMeshes;
        pegasus::tRModelData::tMeshData *pMeshTable = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tRModelData::tMeshData[numMeshes];
        memcpy(pMeshTable, pRModelDataSrc->m_pMeshTable, sizeof(pegasus::tRModelData::tMeshData) * numMeshes);
        pInstanceClone->m_pRModel->m_pMeshTable = pMeshTable;




        for (unsigned short meshIndex = 0; meshIndex < pRModelDataSrc->m_iNumMeshes; ++meshIndex)
        {
            const pegasus::tRMeshData *pMeshSrc = pRModelDataSrc->m_pMeshTable[meshIndex].m_pMesh;
            pegasus::tRMeshData *pMeshClone = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tRMeshData;
            memcpy(pMeshClone, pMeshSrc, sizeof(pegasus::tRMeshData));

            // Vertex descriptor.


            if (pMeshSrc->m_pVertexDescriptor != NULL)
            {
                renderengine::VertexDescriptor::Parameters params;
                pMeshSrc->m_pVertexDescriptor->GetParameters(params);
                rw::ResourceDescriptor resDesc = renderengine::VertexDescriptor::GetResourceDescriptor(params);
                (*p_instanceCloneResources)[meshIndex].vertexDescriptorRes = resourceAllocator.Allocate(resDesc);
                pMeshClone->m_pVertexDescriptor = renderengine::VertexDescriptor::Initialize((*p_instanceCloneResources)[meshIndex].vertexDescriptorRes, params);
            }

            // Index buffer: the copy is filled from the index buffer of the source mesh helper.
            if (pMeshSrc->m_pIndexBuffer != NULL)
            {

                renderengine::IndexBuffer::Parameters params;
                pMeshSrc->m_pIndexBuffer->GetParameters(params);
                rw::ResourceDescriptor resDesc = renderengine::IndexBuffer::GetResourceDescriptor(params);
                (*p_instanceCloneResources)[meshIndex].indexBufferRes = resourceAllocator.Allocate(resDesc);
                pMeshClone->m_pIndexBuffer = renderengine::IndexBuffer::Initialize((*p_instanceCloneResources)[meshIndex].indexBufferRes, params);

                renderengine::MeshHelper::Parameters paramsSrcMesh;

                pMeshSrc->m_pMeshHelper->GetParameters(paramsSrcMesh);







                renderengine::IndexBuffer *ibDstMesh = pMeshClone->m_pIndexBuffer;
                renderengine::IndexBuffer *ibSrcMesh = const_cast<renderengine::IndexBuffer *>(paramsSrcMesh.GetIndexBuffer(0));

                renderengine::Device::UnSetResource(ibSrcMesh);

                renderengine::IndexBuffer::Locked lockIBDstMesh;
                renderengine::IndexBuffer::Locked lockIBSrcMesh;
                bool dstLocked = ibDstMesh->Lock(renderengine::IndexBuffer::LOCK_WRITE, lockIBDstMesh);
                bool srcLocked = ibSrcMesh->Lock(renderengine::IndexBuffer::LOCK_READ, lockIBSrcMesh);
                if (dstLocked && srcLocked)
                {



                    memcpy(lockIBDstMesh.indices, lockIBSrcMesh.indices, ibSrcMesh->GetNumIndices() * sizeof(unsigned short));

                    ibDstMesh->Unlock(lockIBDstMesh);
                    ibSrcMesh->Unlock(lockIBSrcMesh);
                }
                else
                {
                    XCORE_SPAM("---- ERROR ----- Creation of index buffer for recipe failed");
                }
            }

            // Vertex buffer: copied once per source buffer, shared like the source's.
            if (pMeshSrc->m_pVertexBuffer != NULL)
            {
                VertexBufferMap::iterator dupVBFound = dupVertexBufferMap.find(pMeshSrc->m_pVertexBuffer);


                if (dupVBFound == dupVertexBufferMap.end())
                {

                    renderengine::VertexBuffer::Parameters params;
                    pMeshSrc->m_pVertexBuffer->GetParameters(params);
                    rw::ResourceDescriptor resDesc = renderengine::VertexBuffer::GetResourceDescriptor(params);
                    (*p_instanceCloneResources)[meshIndex].vertexBufferRes = resourceAllocator.Allocate(resDesc);
                    pMeshClone->m_pVertexBuffer = renderengine::VertexBuffer::Initialize((*p_instanceCloneResources)[meshIndex].vertexBufferRes, params);

                    dupVertexBufferMap.insert(VertexBufferMap::value_type(pMeshSrc->m_pVertexBuffer, pMeshClone->m_pVertexBuffer));


                    renderengine::MeshHelper::Parameters paramsSrcMesh;

                    pMeshSrc->m_pMeshHelper->GetParameters(paramsSrcMesh);


                    renderengine::VertexBuffer *vbDstMesh = pMeshClone->m_pVertexBuffer;
                    renderengine::VertexBuffer *vbSrcMesh = const_cast<renderengine::VertexBuffer *>(paramsSrcMesh.GetVertexBuffer(0));
                    XCORE_ASSERT(vbSrcMesh != NULL);

                    renderengine::VertexBuffer::BatchIterator srcBatch;
                    renderengine::VertexBuffer::BatchIterator dstBatch;
                    vbSrcMesh->Lock(renderengine::VertexBuffer::LOCK_READWRITE, srcBatch, 0, 0);
                    vbDstMesh->Lock(renderengine::VertexBuffer::LOCK_READWRITE, dstBatch, 0, 0);
                    void *pvbSrcMesh = srcBatch.GetLockedBuffer();
                    void *pvbDstMesh = dstBatch.GetLockedBuffer();

                    XCORE_ASSERT(pvbSrcMesh != NULL && pvbDstMesh != NULL);

                    memcpy(pvbDstMesh, pvbSrcMesh, params.bufferSize);

                    vbDstMesh->Unlock(dstBatch);
                    vbSrcMesh->Unlock(srcBatch);
                }
                else
                {
                    pMeshClone->m_pVertexBuffer = dupVBFound->second;
                }
            }

            // Mesh helper over the copied index and vertex buffers.
            if (pMeshSrc->m_pMeshHelper != NULL)
            {
                renderengine::MeshHelper::Parameters params;





                pMeshSrc->m_pMeshHelper->GetParameters(params);





                for (unsigned int vbIndex = 1; vbIndex < renderengine::Device::MaxNumVertexBuffers; ++vbIndex)
                {
                    XCORE_ASSERT_MSG(params.GetVertexBuffer(vbIndex) == NULL, "More than one vertex buffer in recipe copy");
                }

                params.SetIndexBuffer(pMeshClone->m_pIndexBuffer, 0);
                params.SetVertexBuffer(pMeshClone->m_pVertexBuffer, 0);
                rw::ResourceDescriptor resDesc = renderengine::MeshHelper::GetResourceDescriptor(params);
                (*p_instanceCloneResources)[meshIndex].meshHelperRes = resourceAllocator.Allocate(resDesc);
                pMeshClone->m_pMeshHelper = renderengine::MeshHelper::Initialize((*p_instanceCloneResources)[meshIndex].meshHelperRes, params);
            }

            // Draw parameters.


            if (pMeshClone->m_bIsIndexed)
            {
                pMeshClone->m_DrawParams.m_pDrawIndexedParameters = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) renderengine::DrawIndexedParameters;
                *pMeshClone->m_DrawParams.m_pDrawIndexedParameters = *pMeshSrc->m_DrawParams.m_pDrawIndexedParameters;
            }
            else
            {
                pMeshClone->m_DrawParams.m_pDrawParameters = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) renderengine::DrawParameters;
                *pMeshClone->m_DrawParams.m_pDrawParameters = *pMeshSrc->m_DrawParams.m_pDrawParameters;
            }

            // Remap table.
            if (pMeshSrc->m_pRemapTable != NULL)
            {

                renderengine::IndexBuffer::Parameters params;
                pMeshSrc->m_pRemapTable->GetParameters(params);
                rw::ResourceDescriptor resDesc = renderengine::IndexBuffer::GetResourceDescriptor(params);
                (*p_instanceCloneResources)[meshIndex].remapTableRes = resourceAllocator.Allocate(resDesc);
                pMeshClone->m_pRemapTable = renderengine::IndexBuffer::Initialize((*p_instanceCloneResources)[meshIndex].remapTableRes, params);

                renderengine::IndexBuffer *remapDst = pMeshClone->m_pRemapTable;
                renderengine::IndexBuffer *remapSrc = pMeshSrc->m_pRemapTable;
                renderengine::IndexBuffer::Locked lockIBDstMesh;
                renderengine::IndexBuffer::Locked lockIBSrcMesh;

                if (remapDst->Lock(renderengine::IndexBuffer::LOCK_WRITE, lockIBDstMesh) && remapSrc->Lock(renderengine::IndexBuffer::LOCK_WRITE, lockIBSrcMesh))
                {



                    memcpy(lockIBDstMesh.indices, lockIBSrcMesh.indices, remapSrc->GetNumIndices() * sizeof(unsigned short));

                    remapDst->Unlock(lockIBDstMesh);
                    remapSrc->Unlock(lockIBSrcMesh);
                }
                else
                {
                    XCORE_SPAM("---- ERROR ----- Creation of remap table index buffer for recipe failed");
                }
            }

            // The blend shapes stay the source's.





            pMeshClone->m_uiNumBlendShapes = pMeshSrc->m_uiNumBlendShapes;
            pMeshClone->m_pBlendShapeTable = pMeshSrc->m_pBlendShapeTable;
            pMeshClone->m_szBlendShapeNames = pMeshSrc->m_szBlendShapeNames;


            pInstanceClone->m_pRModel->m_pMeshTable[meshIndex].m_pMesh = pMeshClone;
        }

        // Materials, with copies of their channel names.
        for (unsigned short meshIndex = 0; meshIndex < pRModelDataSrc->m_iNumMeshes; ++meshIndex)
        {
            const pegasus::tRMaterial *pMaterialSrc = pRModelDataSrc->m_pMeshTable[meshIndex].m_pMaterial;
            pegasus::tRMaterial *pMaterialClone = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tRMaterial;
            *pMaterialClone = *pMaterialSrc;


            const unsigned int numChannels = pMaterialSrc->m_uiNumChannels;
            pegasus::tRMaterial::tChannel *pChannels = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tRMaterial::tChannel[numChannels];
            memcpy(pChannels, pMaterialSrc->m_pChannels, sizeof(pegasus::tRMaterial::tChannel) * numChannels);
            pMaterialClone->m_pChannels = pChannels;


            for (unsigned short channelIndex = 0; channelIndex < pMaterialSrc->m_uiNumChannels; ++channelIndex)
            {

                pMaterialClone->m_pChannels[channelIndex].m_ShaderInput.Pointer = static_cast<unsigned char *>(CloneString(pMaterialSrc->m_pChannels[channelIndex].m_ShaderInput.Pointer));


                pMaterialClone->m_pChannels[channelIndex].m_StreamName.Pointer = CloneString(pMaterialSrc->m_pChannels[channelIndex].m_StreamName.Pointer);
            }

            pInstanceClone->m_pRModel->m_pMeshTable[meshIndex].m_pMaterial = pMaterialClone;
        }

        // Bone names: one block of zero-terminated names, and the table of pointers into dupVBFound.

        if (pRModelDataSrc->m_iNumBones != 0)
        {




            unsigned int numChars = 0;
            unsigned short numNames = 0;



            do
            {
                if (pRModelDataSrc->m_pBoneNameList[numChars++] == '\0')
                {
                    ++numNames;
                }
            }
            while (numNames < pRModelDataSrc->m_iNumBones);

            pInstanceClone->m_pRModel->m_pBoneNameList = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) unsigned char[numChars];
            memcpy(pInstanceClone->m_pRModel->m_pBoneNameList, pRModelDataSrc->m_pBoneNameList, numChars);


            pInstanceClone->m_pRModel->m_pBoneNameTable = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) unsigned char *[pRModelDataSrc->m_iNumBones];



            pInstanceClone->m_pRModel->m_pBoneNameTable[0] = pInstanceClone->m_pRModel->m_pBoneNameList;
            unsigned int charIndex = 0;
            for (unsigned short nameIndex = 1; nameIndex < pRModelDataSrc->m_iNumBones; )
            {
                if (pRModelDataSrc->m_pBoneNameList[charIndex++] == '\0')
                {
                    pInstanceClone->m_pRModel->m_pBoneNameTable[nameIndex++] = &pInstanceClone->m_pRModel->m_pBoneNameList[charIndex];
                }
            }
        }
    }

    // Collision model: its volumes and bone names are copied.




    pegasus::tCModelData *pCModelSrc = pInstanceSrc->m_pCModel;
    if (pCModelSrc != NULL)
    {
        pegasus::tCModelData *pCModelClone = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tCModelData;

        *pCModelClone = *pCModelSrc;
        pInstanceClone->m_pCModel = pCModelClone;


        pCModelClone->m_BoundingVolume.m_pVolume = CloneRWCollisionVolume(pCModelSrc->m_BoundingVolume.m_pVolume);




        const unsigned int numCMeshes = pCModelSrc->m_iNumMeshes;
        pegasus::tCModelData::tMeshData *pCMeshTable = new (kMemCategory_CharCAC, "tInstanceClone", EA::Allocator::MEM_PERM) pegasus::tCModelData::tMeshData[numCMeshes];
        memcpy(pCMeshTable, pCModelSrc->m_pMeshTable, sizeof(pegasus::tCModelData::tMeshData) * numCMeshes);
        pInstanceClone->m_pCModel->m_pMeshTable = pCMeshTable;


        for (unsigned short meshIndex = 0; meshIndex < pCModelSrc->m_iNumMeshes; ++meshIndex)
        {

            pCModelClone->m_pMeshTable[meshIndex].m_Mesh.m_pVolume = CloneRWCollisionVolume(pCModelSrc->m_pMeshTable[meshIndex].m_Mesh.m_pVolume);


            pCMeshTable[meshIndex].m_BoneName.Pointer = static_cast<unsigned char *>(CloneString(pCModelSrc->m_pMeshTable[meshIndex].m_BoneName.Pointer));
        }
    }






    pInstanceClone->m_Name.Pointer = static_cast<unsigned char *>(CloneString(pInstanceSrc->m_Name.Pointer));
    pInstanceClone->m_Description.Pointer = static_cast<unsigned char *>(CloneString(pInstanceSrc->m_Description.Pointer));
    pInstanceClone->m_Component.Pointer = static_cast<unsigned char *>(CloneString(pInstanceSrc->m_Component.Pointer));
    pInstanceClone->m_Category.Pointer = static_cast<unsigned char *>(CloneString(pInstanceSrc->m_Category.Pointer));


    dupVertexBufferMap.clear();

    return pInstanceClone;
}

/**
  \brief Frees a copy made by CloneTInstanceEverythingButBlendTargets and its render resources
         (a vertex buffer shared by several meshes once).
  \param pInstanceSrc              The copy.
  \param p_instanceCloneResources  The resources of the copy.
*/
// 0x82EC6130
#line 501
void DestroyCloneTInstanceEverythingButBlendTargets(pegasus::tInstance *pInstanceSrc, tInstanceCloneResources **p_instanceCloneResources)
{
    XCORE_ASSERT(pInstanceSrc);




    VertexBufferMap dupVertexBufferMap;
    dupVertexBufferMap.clear();
    rw::IResourceAllocator &resourceAllocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetResourceAllocator(kMemCategory_CharCAC);





    if (pInstanceSrc->m_pRModel != NULL)
    {



        delete[] pInstanceSrc->m_pRModel->m_pIBPMatrices;






        for (unsigned short meshIndex = 0; meshIndex < pInstanceSrc->m_pRModel->m_iNumMeshes; ++meshIndex)
        {



            if (pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pVertexDescriptor != NULL)
            {
                renderengine::VertexDescriptor::Destruct(pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pVertexDescriptor);
                resourceAllocator.Free((*p_instanceCloneResources)[meshIndex].vertexDescriptorRes);
            }


            if (pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pIndexBuffer != NULL)
            {
                renderengine::IndexBuffer::Destruct(pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pIndexBuffer);
                resourceAllocator.Free((*p_instanceCloneResources)[meshIndex].indexBufferRes);
            }

            // A vertex buffer shared by several meshes is destroyed once.
            renderengine::VertexBuffer *vertexBuffer = pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pVertexBuffer;
            if (vertexBuffer != NULL)
            {
                VertexBufferMap::iterator dupVBFound = dupVertexBufferMap.find(pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pVertexBuffer);

                if (dupVBFound == dupVertexBufferMap.end())
                {
                    renderengine::VertexBuffer::Destruct(vertexBuffer);
                    resourceAllocator.Free((*p_instanceCloneResources)[meshIndex].vertexBufferRes);

                    dupVertexBufferMap.insert(VertexBufferMap::value_type(pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pVertexBuffer, pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pVertexBuffer));
                }
            }


            if (pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pMeshHelper != NULL)
            {
                renderengine::MeshHelper::Destruct(pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pMeshHelper);
                resourceAllocator.Free((*p_instanceCloneResources)[meshIndex].meshHelperRes);
            }










            delete pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_DrawParams.m_pDrawParameters;



            if (pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pRemapTable != NULL)
            {
                renderengine::IndexBuffer::Destruct(pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh->m_pRemapTable);
                resourceAllocator.Free((*p_instanceCloneResources)[meshIndex].remapTableRes);
            }









            delete pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMesh;
        }


        for (unsigned short meshIndex = 0; meshIndex < pInstanceSrc->m_pRModel->m_iNumMeshes; ++meshIndex)
        {

            for (unsigned short channelIndex = 0; channelIndex < pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMaterial->m_uiNumChannels; ++channelIndex)
            {

                DestroyCloneString(pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMaterial->m_pChannels[channelIndex].m_ShaderInput.Pointer);


                DestroyCloneString(pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMaterial->m_pChannels[channelIndex].m_StreamName.Pointer);
            }





            delete[] pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMaterial->m_pChannels;

            delete pInstanceSrc->m_pRModel->m_pMeshTable[meshIndex].m_pMaterial;
        }


        delete[] pInstanceSrc->m_pRModel->m_pMeshTable;





        delete[] pInstanceSrc->m_pRModel->m_pBoneNameList;
        delete[] pInstanceSrc->m_pRModel->m_pBoneNameTable;






        XCORE_ASSERT((*p_instanceCloneResources));
        delete[] *p_instanceCloneResources;

        delete pInstanceSrc->m_pRModel;
    }


    if (pInstanceSrc->m_pCModel != NULL)
    {


        DestroyCloneRWCollisionVolume(pInstanceSrc->m_pCModel->m_BoundingVolume.m_pVolume);





        for (unsigned short meshIndex = 0; meshIndex < pInstanceSrc->m_pCModel->m_iNumMeshes; ++meshIndex)
        {

            DestroyCloneRWCollisionVolume(pInstanceSrc->m_pCModel->m_pMeshTable[meshIndex].m_Mesh.m_pVolume);


            DestroyCloneString(pInstanceSrc->m_pCModel->m_pMeshTable[meshIndex].m_BoneName.Pointer);
        }

        delete[] pInstanceSrc->m_pCModel->m_pMeshTable;

        delete pInstanceSrc->m_pCModel;
    }






    DestroyCloneString(pInstanceSrc->m_Name.Pointer);
    DestroyCloneString(pInstanceSrc->m_Description.Pointer);
    DestroyCloneString(pInstanceSrc->m_Component.Pointer);
    DestroyCloneString(pInstanceSrc->m_Category.Pointer);

    delete pInstanceSrc;

}

} // namespace Schema
